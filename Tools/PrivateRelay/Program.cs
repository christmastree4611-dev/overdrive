using System.Buffers.Binary;
using Microsoft.AspNetCore.RateLimiting;
using System.Net;
using System.Net.WebSockets;
using System.Security.Cryptography;
using System.Text;
using System.Threading.Channels;

// A room exists only while its host is online. The host runs the simulation.
// A guest can address only the host. A host can address only current guests.
var builder = WebApplication.CreateSlimBuilder(new WebApplicationOptions { Args = [] });
builder.Logging.ClearProviders();
builder.WebHost.UseKestrelHttpsConfiguration();
string? announced = Environment.GetEnvironmentVariable("OD_RELAY_PUBLIC");
string? certificate = Environment.GetEnvironmentVariable("OD_RELAY_PFX");
string? password = Environment.GetEnvironmentVariable("OD_RELAY_PFX_PASSWORD");
bool proxy = Environment.GetEnvironmentVariable("OD_RELAY_PROXY")=="1";
string? portSetting = Environment.GetEnvironmentVariable("OD_RELAY_PORT") ??
                     (proxy ? Environment.GetEnvironmentVariable("PORT") : null);
int port = int.TryParse(portSetting,out var configured) ? configured : (proxy?10000:35801);
if(port is <1024 or >65535)throw new InvalidOperationException("Choose an unprivileged OD_RELAY_PORT.");
bool remote = !string.IsNullOrWhiteSpace(announced);
if(remote && (!Uri.TryCreate(announced,UriKind.Absolute,out var address) || address.Scheme!="wss" ||
    address.UserInfo.Length!=0 || address.Query.Length!=0 || address.Fragment.Length!=0 || address.AbsolutePath!="/overdrive"))
    throw new InvalidOperationException("OD_RELAY_PUBLIC must be a wss:// endpoint ending in /overdrive.");
if(!remote && !string.IsNullOrEmpty(certificate))
    throw new InvalidOperationException("Set OD_RELAY_PUBLIC when using a certificate.");
builder.WebHost.ConfigureKestrel(k => {
    k.AddServerHeader=false;
    k.Limits.MaxConcurrentConnections=64;
    k.Limits.MaxConcurrentUpgradedConnections=256;
    k.Limits.RequestHeadersTimeout=TimeSpan.FromSeconds(6);
    k.Limits.MaxRequestBodySize=1024;
    if(remote && !string.IsNullOrEmpty(certificate))
        k.Listen(IPAddress.Any,port,end => end.UseHttps(certificate,password));
    else k.Listen(proxy ? IPAddress.Any : IPAddress.Loopback,port);
});
// Bound aggregate handshake work even behind a proxy that masks client IPs.
builder.Services.AddRateLimiter(limits => {
    limits.RejectionStatusCode = StatusCodes.Status429TooManyRequests;
    limits.AddTokenBucketLimiter("handshakes",options => {
        options.TokenLimit=96;
        options.TokensPerPeriod=12;
        options.ReplenishmentPeriod=TimeSpan.FromSeconds(1);
        options.QueueLimit=0;
    });
});
var app=builder.Build();
var rooms=new RoomDirectory();
const string protocol="aurora-drive-v1";
app.UseRouting();
app.UseRateLimiter();
app.UseWebSockets(new WebSocketOptions{KeepAliveInterval=TimeSpan.FromSeconds(15)});
app.MapGet("/healthz",()=>Results.Text("Overdrive rooms ready"));
app.MapGet("/overdrive",async context => {
    var auth=context.Request.Headers.Authorization.ToString();
    bool host=auth=="Bearer CREATE";
    const string join="Bearer JOIN-";
    if(!context.WebSockets.IsWebSocketRequest ||
        !context.WebSockets.WebSocketRequestedProtocols.Contains(protocol) ||
        (!host&&!auth.StartsWith(join,StringComparison.Ordinal))) {
        context.Response.StatusCode=404;
        return;
    }
    var rider=context.Request.Headers["X-Aurora-Driver"].ToString();
    if(!host&&!Guid.TryParseExact(rider,"N",out _)){context.Response.StatusCode=400;return;}
    string code=host?"":auth[join.Length..];
    Room? room=host?rooms.Create(out code):rooms.Find(code);
    var peer=room?.Reserve(host,rider);
    if(room==null||peer==null) {
        // Error frames let games distinguish an expired code from a full session.
        byte reason=!host&&room==null?(byte)3:(byte)4;
        using var brief=CancellationTokenSource.CreateLinkedTokenSource(context.RequestAborted);
        brief.CancelAfter(TimeSpan.FromSeconds(2));
        try {
            using var denied=await context.WebSockets.AcceptWebSocketAsync(protocol);
            await denied.SendAsync(new byte[]{0,0,0x7B,reason}.AsMemory(),WebSocketMessageType.Binary,true,brief.Token);
            await denied.CloseAsync(WebSocketCloseStatus.NormalClosure,"",brief.Token);
        } catch(Exception e) when(e is OperationCanceledException or WebSocketException or IOException) {}
        return;
    }
    try {
        using var socket=await context.WebSockets.AcceptWebSocketAsync(protocol);
        using var io=CancellationTokenSource.CreateLinkedTokenSource(context.RequestAborted);
        // A proxy can keep the TCP stream open after a player vanishes.
        // Ordinary input, snapshots or a small lobby pulse renew this lease.
        using var quiet=new CancellationTokenSource(TimeSpan.FromSeconds(20));
        using var stop=CancellationTokenSource.CreateLinkedTokenSource(app.Lifetime.ApplicationStopping,peer.Stop.Token,quiet.Token);
        // Write the ack before draining any queued traffic. Rejoining drivers
        // can already be receiving snapshots from the previous connection.
        byte[] ack=[0,0,0x7B,(byte)(host?1:2)];
        if(host)ack=[..ack,..Encoding.ASCII.GetBytes(code)];
        await socket.SendAsync(ack.AsMemory(),WebSocketMessageType.Binary,true,io.Token);
        var write=peer.Send(socket,io.Token,stop.Token);
        var read=peer.Consume(socket,room,io.Token,quiet);
        await Task.WhenAny(read,write,Task.Delay(Timeout.Infinite,stop.Token));
        // Cancelling a pending WebSocket receive aborts the stream. Stop only
        // the writer queue, finish its pending frame, then send a real close
        // through the proxy. Bound the wait for the other side's close reply.
        stop.Cancel();
        io.CancelAfter(TimeSpan.FromSeconds(2));
        await write;
        // Some reverse proxies don't forward server-initiated close frames
        // promptly. Tell the game to close its own socket as well. Game
        // datagrams are at least 10 bytes, so no other driver can send this.
        if(socket.State == WebSocketState.Open)
            await socket.SendAsync(new byte[]{0,0,0x7B,5}.AsMemory(),WebSocketMessageType.Binary,true,io.Token);
        if(socket.State is WebSocketState.Open or WebSocketState.CloseReceived)
            await socket.CloseOutputAsync(WebSocketCloseStatus.NormalClosure,"",io.Token);
        await read;
    } catch(Exception e) when(e is OperationCanceledException or WebSocketException or IOException) {
        // An unplugged client leaves the same way as a clean close.
    } finally {
        if(host)rooms.Forget(code);
        room.Remove(peer);
        peer.Stop.Dispose();
    }
}).RequireRateLimiting("handshakes");
app.Lifetime.ApplicationStarted.Register(() => {
    Console.WriteLine($"Overdrive rooms ready on port {port}.");
});
await app.RunAsync();

sealed class RoomDirectory {
    const string Alphabet="ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    private readonly Dictionary<string,Room> live=new(StringComparer.Ordinal);
    public Room? Create(out string code) {
        lock(live) {
            code="";
            if(live.Count>=64)return null;
            do code=RandomNumberGenerator.GetString(Alphabet,8);
            while(live.ContainsKey(code));
            return live[code]=new Room();
        }
    }
    public Room? Find(string code) {
        if(code.Length!=8)return null;
        lock(live)return live.GetValueOrDefault(code);
    }
    public void Forget(string code) {
        lock(live)live.Remove(code);
    }
}

sealed class Room {
    private readonly object gate=new();
    private readonly Dictionary<ushort,Peer> peers=new();
    private ushort next=1;
    // A code identifies a room. A separate opaque, memory-only
    // seat ticket allows a brief network interruption without replacing a car.
    private readonly Dictionary<string,(ushort Id,long Expires)> parked=new();
    public Peer? Reserve(bool host,string ticket) {
        lock(gate) {
            if(host ? peers.Count!=0 : !peers.ContainsKey(0))return null;
            ushort id=0;
            if(!host) {
                long now=Environment.TickCount64;
                foreach(var expired in parked.Where(e=>e.Value.Expires<now).ToArray())parked.Remove(expired.Key);
                var active=peers.Values.FirstOrDefault(p=>p.Id>0&&p.Ticket==ticket);
                if(active!=null) {
                    id=active.Id;
                    peers.Remove(id);
                    active.Stop.Cancel();
                } else if(parked.Remove(ticket,out var seat)) {
                    id=seat.Id;
                } else {
                    if(peers.Count+parked.Count>=16)return null;
                    while(next==0||peers.ContainsKey(next)||parked.Any(kv=>kv.Value.Id==next))next++;
                    id=next++;
                }
            }
            var p=new Peer(id,ticket);
            peers.Add(id,p);
            if(host) {
                // Allow a host time to invite friends without retaining an
                // unoccupied room indefinitely after a lost connection.
                p.Stop.CancelAfter(TimeSpan.FromMinutes(30));
            }else if(peers.Count==2)peers[0].Stop.CancelAfter(Timeout.Infinite);
            return p;
        }
    }
    public void Remove(Peer p) {
        Peer[] kick=[];
        lock(gate){
            if(peers.GetValueOrDefault(p.Id)!=p)return;
            peers.Remove(p.Id);
            if(p.Id==0){
                kick=peers.Values.ToArray();peers.Clear();parked.Clear();
            } else {
                parked[p.Ticket]=(p.Id,Environment.TickCount64+7000);
                if(peers.Count==1)peers[0].Stop.CancelAfter(TimeSpan.FromMinutes(30));
            }
            // Signal before releasing the lock so a disconnected guest
            // cannot dispose its cancellation source ahead of this loop.
            foreach(var guest in kick)guest.Stop.Cancel();
        }
    }
    public bool Route(Peer from,byte[] packet) {
        ushort to=BinaryPrimitives.ReadUInt16LittleEndian(packet);
        if((from.Id==0)==(to==0))return false;
        lock(gate){
            if(peers.GetValueOrDefault(from.Id)!=from)return false;
            if(peers.TryGetValue(to,out var other)) {
                BinaryPrimitives.WriteUInt16LittleEndian(packet,from.Id);
                other.Post(packet);
            }
        }
        return true;
    }
}
sealed class Peer(ushort id,string ticket) {
    public readonly string Ticket=ticket;
    public readonly ushort Id=id;
    public readonly CancellationTokenSource Stop=new();
    private readonly Channel<byte[]> outgoing=Channel.CreateBounded<byte[]>(new BoundedChannelOptions(id==0?256:96){
        FullMode=BoundedChannelFullMode.DropOldest,SingleReader=true
    });
    public void Post(byte[] data) => outgoing.Writer.TryWrite(data);
    public async Task Send(WebSocket socket,CancellationToken io,CancellationToken stop) {
        try {
            await foreach(var packet in outgoing.Reader.ReadAllAsync(stop)) {
                if(stop.IsCancellationRequested)return;
                await socket.SendAsync(packet.AsMemory(),WebSocketMessageType.Binary,true,io);
            }
        } catch(OperationCanceledException) when(stop.IsCancellationRequested) {}
    }
    public async Task Consume(WebSocket socket,Room room,CancellationToken ct,CancellationTokenSource quiet) {
        var buffer=new byte[1402];
        var epoch=Environment.TickCount64;
        int limit=0;
        while(socket.State==WebSocketState.Open) {
            int n=0;
            ValueWebSocketReceiveResult frame;
            do {
                if(n==buffer.Length)return;
                frame=await socket.ReceiveAsync(buffer.AsMemory(n),ct);
                if(frame.MessageType!=WebSocketMessageType.Binary || frame.Count==0)return;
                n+=frame.Count;
            }while(!frame.EndOfMessage);
            long now=Environment.TickCount64;
            if(now-epoch>=1000){epoch=now;limit=0;}
            if(++limit>(Id==0?4800:160))return;
            quiet.CancelAfter(TimeSpan.FromSeconds(20));
            if(n==4&&buffer[0]==0&&buffer[1]==0&&buffer[2]==0x7B){
                if(buffer[3]==7)continue; // Idle lobby pulse.
                if(buffer[3]==6)return;   // Explicit departure.
            }
            if(n<10||!room.Route(this,buffer.AsSpan(0,n).ToArray()))return;
        }
    }
}
