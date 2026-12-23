"""Run against a local relay, or pass the WSS endpoint of your test service.

Requires Python 3.10+ and the websockets package (15 or 16).
"""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
import re
import socket
import struct
import subprocess
from urllib.request import urlopen
import uuid

from websockets.exceptions import ConnectionClosedOK
from websockets.sync.client import connect


def test(url):
    if not url.startswith(("ws://127.0.0.1:", "wss://")):
        raise ValueError("Use loopback for local tests or a wss:// endpoint.")
    with ExitStack() as stack:
        def open_socket(action, seat=None):
            headers = {"Authorization": "Bearer " + action}
            if seat:
                headers["X-Aurora-Driver"] = seat
            socket = stack.enter_context(connect(
                url, subprotocols=["aurora-drive-v1"], additional_headers=headers,
                compression=None, open_timeout=75, close_timeout=1, proxy=None))
            return socket, socket.recv(timeout=5)

        def host():
            sock, ack = open_socket("CREATE")
            assert ack[:4] == bytes((0, 0, 123, 1))
            code = ack[4:].decode("ascii")
            assert re.fullmatch("[A-HJ-NP-Z2-9]{8}", code)
            return sock, code

        def closed(sock, *, denied=False):
            if not denied:
                assert sock.recv(timeout=5) == bytes((0, 0, 123, 5))
            # Match the game, which closes its end on a terminal message.
            # Proxies can hold a server-initiated close after forwarding data.
            if url.startswith("wss:"):
                sock.close()
                return
            try:
                sock.recv(timeout=5)
            except ConnectionClosedOK:
                return
            raise AssertionError("expected a clean WebSocket close frame")

        def join(code, seat=None, result=2):
            sock, ack = open_socket("JOIN-" + code, seat or uuid.uuid4().hex)
            assert ack == bytes((0, 0, 123, result))
            if result != 2:
                closed(sock, denied=True)
            return sock

        def route(sender, recipient, to, source, value):
            sender.send(struct.pack("<HQ", to, value))
            assert recipient.recv(timeout=4) == struct.pack("<HQ", source, value)

        first, code1 = host()
        second, code2 = host()
        assert code1 != code2
        for sock in (first, second):
            sock.send(bytes((0, 0, 123, 7)))
        ticket = uuid.uuid4().hex
        guest1 = join(code1, ticket)
        guest2 = join(code2, ticket)
        route(guest1, first, 0, 1, 0x11)
        route(guest2, second, 0, 1, 0x22)
        route(first, guest1, 1, 0, 0x33)
        route(second, guest2, 1, 0, 0x44)
        print("PASS independent rooms with identical seat tickets and bidirectional data")

        guest1.close()
        guest1 = join(code1, ticket)
        route(guest1, first, 0, 1, 0x55)
        for _ in range(14):
            join(code1)
        join(code1, result=4)
        replacement = join(code1, ticket)
        closed(guest1)
        route(first, replacement, 1, 0, 0x66)
        print("PASS reconnect, full room rejection and replacement at capacity")

        first.send(bytes((0, 0, 123, 6)))
        closed(first)
        closed(replacement)
        join(code1, result=3)
        join("00000000", result=3)
        route(guest2, second, 0, 1, 0x77)
        print("PASS host cleanup, invalid and expired codes, surviving second room")

        intruder = join(code2)
        intruder.send(struct.pack("<HQ", 1, 81))
        closed(intruder)
        route(second, guest2, 1, 0, 0x88)
        print("PASS guest isolation")


def local_test(dotnet):
    app = Path(__file__).resolve().parents[2] / "BuildLogs/PrivateRelay/app/AuroraRooms.dll"
    with socket.socket() as probe:
        probe.bind(("127.0.0.1", 0))
        port = probe.getsockname()[1]
    env = {k: v for k, v in os.environ.items() if not k.startswith("OD_RELAY_")}
    env["OD_RELAY_PORT"] = str(port)
    with subprocess.Popen([dotnet, app], env=env, stdout=subprocess.PIPE, text=True,
                          creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0)) as relay:
        try:
            assert relay.stdout.readline().strip() == f"Overdrive rooms ready on port {port}."
            with urlopen(f"http://127.0.0.1:{port}/healthz", timeout=5) as response:
                assert response.status == 200
            test(f"ws://127.0.0.1:{port}/overdrive")
        finally:
            relay.terminate()
            relay.wait(timeout=5)
        assert not relay.stdout.read(), "Unexpected logs from relay"


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dotnet", help="Start the built relay on a private loopback port with this .NET 8 host")
    parser.add_argument("url", nargs="?")
    args = parser.parse_args()
    if args.dotnet:
        local_test(args.dotnet)
    else:
        test(args.url or "ws://127.0.0.1:35801/overdrive")
