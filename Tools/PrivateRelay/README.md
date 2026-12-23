# Overdrive room service

Players use **Multiplayer → Host** or **Multiplayer → Join** in matching builds.
The host shares the eight-character code privately. Anyone who knows the code can
request a seat. A room supports the host plus 15 guests. The host game runs the
race and the relay forwards game packets over WebSockets.

## Operating a service

Run one instance with a stable HTTPS hostname. Rooms live in memory, so a restart
ends all races. Each room closes when its host disconnects or after 30 minutes
alone. Returning guests have seven seconds to reclaim their previous relay seat.

The Docker build context is `Tools/PrivateRelay`. The image runs as the non-root
`app` user and expects TLS termination by a trusted reverse proxy. Use the service
port from `PORT` (default 10000). Keep that plain HTTP port private. Forward
WebSocket upgrades on `/overdrive` and preserve `Authorization`,
`X-Aurora-Driver` and `Sec-WebSocket-Protocol`. The health check is `GET /healthz`.
Configure all game clients to use the same `wss://your-host/overdrive` endpoint.

For native .NET 8 hosting, publish the server with
`dotnet publish Tools/PrivateRelay/PrivateRelay.csproj -c Release -o Builds/PrivateRelay`
and run `dotnet AuroraRooms.dll` in that directory. The server defaults to
loopback. Choose the applicable settings on the server.

| Environment variable | Use |
|---|---|
| `OD_RELAY_PORT` | Optional port override, 35801 for local use by default. |
| `OD_RELAY_PROXY=1` | Listen on all IPv4 interfaces behind a managed TLS proxy. Already set in the Docker image. |
| `OD_RELAY_PUBLIC` | External WSS URL ending in `/overdrive` when providing a certificate directly. |
| `OD_RELAY_PFX`, `OD_RELAY_PFX_PASSWORD` | Certificate file and password for direct TLS. Keep these outside the repository. |

There are no player accounts. The relay generates codes and accepts requests
within its connection, traffic and handshake limits. Monitor bandwidth and costs.
The server supports up to 64 simultaneous rooms and 256 upgraded connections.
Keep request headers, seat tickets and room codes out of proxy logs.

## Local testing

Run `Tools\PrivateRelay\Start.ps1` for a loopback server at
`ws://127.0.0.1:35801/overdrive`. From the project root, run
`python Tools/PrivateRelay/TestProtocol.py` against it. The script requires
Python 3.10+ and the `websockets` package (15 or 16). Alternatively run
`Tools\PrivateRelay\Build.ps1` then pass `--dotnet PATH_TO_DOTNET_8` to the
script to run and stop its own temporary relay. The integration tests check
room isolation, host and guest messaging, seat recovery, capacity, invalid
codes and host exit. They can also target a test WSS endpoint as an argument.
