// GT5Link.exe: GT5 Recomp online parties. It carries the game's LAN play between the PCs of one party of the
// lobby (https://gt5-lobby.lack-age-im.workers.dev), peer to peer, without a VPN. Design: lobby\PLAN.md.
//
// Slot N of a party plays as 127.77.0.N: the launcher starts the game with PS3_NET_BIND_IP=127.77.0.N and
// PS3_NET_PEERS=127.77.0.1..16. On each PC this program stands in for the other members: it binds their addresses
// at the ports their games listen on (each link announces its own game's ports to the others) and carries what the
// game sends them through one UDP socket to their link, which hands it to their game from this player's address.
// TCP connections travel as reliable streams over the same socket. Frames are signed and encrypted with the
// party's key, which the lobby gives to members only.
//
// Disconnects: every peer is pinged 4 times a second. When a path goes quiet the link punches again on both known
// addresses, asks STUN for its own public address again (posted to the lobby at once when it changes) and meanwhile
// sends through another member that still reaches both. The game's addresses never change, so its sockets only see
// some loss; TCP data waits in the stream buffers (up to 30 s) and carries on where it stopped. The party (code,
// token, slot) is kept in a session file: --resume after a crash or restart gets the same slot back.
//
//   GT5Link.exe --host "Party name" --name Jess --game "EU 2.11 + MM" [--slots 8] [--password x] [--note text]
//   GT5Link.exe --join CODE --name Jess [--game ...] [--password x]
//   GT5Link.exe --resume
//   common: [--lobby URL] [--session file] [--status file] [--subnet 127.77.0] [--bind 0.0.0.0] [--port 0]
//           [--no-stun] [--local-ip a.b.c.d] [--drop-file file] [--quit-file file] [--log file]
//   GT5Link.exe --selftest
// Lines for the launcher start with "@" (@code, @slot, @address, @peers, @gone). "quit" on its input, or the quit
// file appearing (default: the session file's name with .quit), leaves the party and stops it. The status file's
// "state" is starting, running, stopped, gone, or refused / unreachable / error with a plain "error" sentence.
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;

namespace GT5Link
{
    static class Util
    {
        static readonly System.Diagnostics.Stopwatch Clock = System.Diagnostics.Stopwatch.StartNew();
        // Output goes through a queue: a launcher that reads our output slowly must never hold up the link.
        static readonly System.Collections.Concurrent.BlockingCollection<string> Lines = new System.Collections.Concurrent.BlockingCollection<string>();
        static StreamWriter logFile;
        static string logPath;
        static Util()
        {
            new Thread(() =>
            {
                foreach (string s in Lines.GetConsumingEnumerable())
                {
                    try { Console.WriteLine(s); } catch { }
                    if (logFile != null) try { logFile.WriteLine(s); logFile.Flush(); if (logFile.BaseStream.Length > 4 << 20) OpenLog(true); } catch { }
                }
            }) { IsBackground = true, Name = "output" }.Start();
        }
        // --log: the same lines in a file the launcher can read while we write (a big one is set aside as .old).
        public static void OpenLog(string path) { logPath = path; OpenLog(false); }
        static void OpenLog(bool roll)
        {
            if (logFile != null) { try { logFile.Dispose(); } catch { } logFile = null; }
            try
            {
                if (roll || (File.Exists(logPath) && new FileInfo(logPath).Length > 4 << 20))
                {
                    if (File.Exists(logPath + ".old")) File.Delete(logPath + ".old");
                    File.Move(logPath, logPath + ".old");
                }
                var fs = new FileStream(logPath, FileMode.Append, FileAccess.Write, FileShare.ReadWrite | FileShare.Delete);
                logFile = new StreamWriter(fs, new UTF8Encoding(false));
            }
            catch { }
        }
        public static long Ms { get { return Clock.ElapsedMilliseconds; } }
        public static void Log(string fmt, params object[] a)
        {
            Lines.Add(DateTime.Now.ToString("HH:mm:ss.fff") + " " + (a.Length > 0 ? string.Format(fmt, a) : fmt));
        }
        public static void Out(string s) { Lines.Add(s); }
        public static void Flush() { for (int i = 0; i < 100 && Lines.Count > 0; i++) Thread.Sleep(10); Thread.Sleep(20); }
        // Windows reports an ICMP "port unreachable" as a reset on the next UDP receive: not wanted here.
        public static void NoConnReset(Socket s) { try { s.IOControl(-1744830452, new byte[] { 0, 0, 0, 0 }, null); } catch { } }
        public static IPEndPoint ParseEp(object o)
        {
            string s = o as string;
            if (string.IsNullOrEmpty(s)) return null;
            int c = s.LastIndexOf(':');
            IPAddress a; int port;
            if (c <= 0 || !IPAddress.TryParse(s.Substring(0, c), out a) || !int.TryParse(s.Substring(c + 1), out port)) return null;
            return new IPEndPoint(a, port);
        }
        public static string Str(IPEndPoint e) { return e == null ? "" : e.Address + ":" + e.Port; }
        public static void U16(List<byte> b, int v) { b.Add((byte)(v >> 8)); b.Add((byte)v); }
        public static void U32(List<byte> b, uint v) { for (int i = 3; i >= 0; i--) b.Add((byte)(v >> (8 * i))); }
        public static void U64(List<byte> b, ulong v) { for (int i = 7; i >= 0; i--) b.Add((byte)(v >> (8 * i))); }
        public static int R16(byte[] b, int o) { return (b[o] << 8) | b[o + 1]; }
        public static uint R32(byte[] b, int o) { return ((uint)b[o] << 24) | ((uint)b[o + 1] << 16) | ((uint)b[o + 2] << 8) | b[o + 3]; }
        public static ulong R64(byte[] b, int o) { return ((ulong)R32(b, o) << 32) | R32(b, o + 4); }
        public static byte[] Hex(string h)
        {
            if (h == null || h.Length % 2 != 0) return null;
            var b = new byte[h.Length / 2];
            for (int i = 0; i < b.Length; i++) b[i] = Convert.ToByte(h.Substring(2 * i, 2), 16);
            return b;
        }
    }

    // Frame: "G5L1", type, src slot, dst slot, hop, seq (8), payload (AES-CTR), tag (16, HMAC-SHA256 over all but
    // the tag, with the hop byte as 0: a relay sets hop to 1 when it passes a frame on, so the receiver doesn't take
    // the relay's address for the sender's).
    sealed class Crypt
    {
        readonly ICryptoTransform ecb;
        readonly HMACSHA256 mac;
        public Crypt(byte[] partyKey)
        {
            byte[] ek, mk;
            using (var h = SHA256.Create())
            {
                ek = h.ComputeHash(Cat(Encoding.ASCII.GetBytes("gt5link enc "), partyKey));
                mk = h.ComputeHash(Cat(Encoding.ASCII.GetBytes("gt5link mac "), partyKey));
            }
            var aes = new AesManaged { Key = ek, Mode = CipherMode.ECB, Padding = PaddingMode.None };
            ecb = aes.CreateEncryptor();
            mac = new HMACSHA256(mk);
        }
        static byte[] Cat(byte[] a, byte[] b) { var r = new byte[a.Length + b.Length]; Buffer.BlockCopy(a, 0, r, 0, a.Length); Buffer.BlockCopy(b, 0, r, a.Length, b.Length); return r; }
        void Ctr(byte[] buf, int off, int len, byte src, ulong seq)
        {
            byte[] ctr = new byte[16], ks = new byte[16];
            ctr[0] = src;
            for (int i = 0; i < 8; i++) ctr[1 + i] = (byte)(seq >> (8 * i));
            for (int block = 0, pos = 0; pos < len; block++, pos += 16)
            {
                ctr[12] = (byte)block; ctr[13] = (byte)(block >> 8); ctr[14] = (byte)(block >> 16); ctr[15] = (byte)(block >> 24);
                ecb.TransformBlock(ctr, 0, 16, ks, 0);
                int n = Math.Min(16, len - pos);
                for (int i = 0; i < n; i++) buf[off + pos + i] ^= ks[i];
            }
        }
        byte[] Tag(byte[] f, int len) { byte hop = f[7]; f[7] = 0; byte[] t = mac.ComputeHash(f, 0, len); f[7] = hop; return t; }
        public byte[] Make(byte type, int src, int dst, ulong seq, byte[] payload)
        {
            int plen = payload == null ? 0 : payload.Length;
            var f = new byte[32 + plen];
            f[0] = (byte)'G'; f[1] = (byte)'5'; f[2] = (byte)'L'; f[3] = (byte)'1';
            f[4] = type; f[5] = (byte)src; f[6] = (byte)dst; f[7] = 0;
            for (int i = 0; i < 8; i++) f[8 + i] = (byte)(seq >> (56 - 8 * i));
            if (plen > 0) Buffer.BlockCopy(payload, 0, f, 16, plen);
            Ctr(f, 16, plen, (byte)src, seq);
            Buffer.BlockCopy(Tag(f, 16 + plen), 0, f, 16 + plen, 16);
            return f;
        }
        public static bool Looks(byte[] f, int len) { return len >= 32 && f[0] == 'G' && f[1] == '5' && f[2] == 'L' && f[3] == '1'; }
        public bool Verify(byte[] f, int len)
        {
            if (!Looks(f, len)) return false;
            byte[] t = Tag(f, len - 16);
            int d = 0;
            for (int i = 0; i < 16; i++) d |= t[i] ^ f[len - 16 + i];
            return d == 0;
        }
        public byte[] Open(byte[] f, int len)
        {
            var p = new byte[len - 32];
            Buffer.BlockCopy(f, 16, p, 0, p.Length);
            Ctr(p, 0, p.Length, f[5], Util.R64(f, 8));
            return p;
        }
    }

    sealed class Peer
    {
        public int Slot; public string Name = "";
        public IPEndPoint Pub, Loc, Active;
        public long LastRecv = -100000, LastRelayRecv = -100000, LastPunch, LastPing, LastRelayPing, LastPortsSent = -100000;
        public double Rtt = -1;   // the median of the last pings: one slow answer doesn't move it
        readonly List<double> samples = new List<double>();
        public int Samples { get { return samples.Count; } }
        public void AddSample(double ms)
        {
            samples.Add(ms);
            if (samples.Count > 20) samples.RemoveAt(0);
            var s = new List<double>(samples);
            s.Sort();
            Rtt = s[s.Count / 2];
        }
        public uint Bitmap;   // the slots this peer reaches directly (from its pings)
        public ulong MaxSeq, Window; public bool AnySeq;
        public string State = "connecting"; public bool Ever; public int Via;
        public int SmartVia;   // a direct peer reached faster through another member
        public bool Direct(long now) { return Active != null && now - LastRecv < 1500; }
        public bool Accept(ulong seq)
        {
            if (!AnySeq) { AnySeq = true; MaxSeq = seq; Window = 1; return true; }
            if (seq > MaxSeq) { ulong d = seq - MaxSeq; Window = d >= 64 ? 1UL : (Window << (int)d) | 1UL; MaxSeq = seq; return true; }
            ulong back = MaxSeq - seq;
            if (back >= 64) return false;
            ulong bit = 1UL << (int)back;
            if ((Window & bit) != 0) return false;
            Window |= bit;
            return true;
        }
    }

    sealed class Seg { public uint Off; public byte[] Data; public bool Fin; public long SentAt; public int Tries; public uint End { get { return Off + (uint)Data.Length + (Fin ? 1u : 0u); } } }

    sealed class Stream
    {
        public uint Sid; public int Peer; public Socket Sock; public int SrcPort, DstPort;
        public uint SendNext; public readonly List<Seg> Unacked = new List<Seg>(); public int InFlight;
        public uint RecvNext; public readonly SortedDictionary<uint, Seg> Ooo = new SortedDictionary<uint, Seg>(); public int OooBytes;
        public bool FinSent, FinRecv, Closed; public long LastProgress;
        // To this PC's game: written by the stream's own writer thread, never under the link's lock.
        public readonly Queue<byte[]> ToGame = new Queue<byte[]>(); public int ToGameBytes; public bool ShutdownAfter;
    }

    sealed class Link
    {
        const byte T_PING = 1, T_PONG = 2, T_UDP = 3, T_PORTS = 4, T_DATA = 5, T_ACK = 6, T_RST = 7;
        const int SEG = 1100, WINDOW = 256 * 1024, STREAM_GIVE_UP_MS = 30000, MAX_SLOT = 16;
        static readonly string[] StunServers = { "stun.cloudflare.com:3478", "stun.l.google.com:19302" };

        readonly Options o;
        readonly object L = new object();
        readonly Dictionary<int, Peer> peers = new Dictionary<int, Peer>();
        readonly Dictionary<long, Socket> udpIn = new Dictionary<long, Socket>();
        readonly Dictionary<long, TcpListener> tcpIn = new Dictionary<long, TcpListener>();
        readonly Dictionary<long, long> bindFailed = new Dictionary<long, long>();
        readonly Dictionary<uint, Stream> streams = new Dictionary<uint, Stream>();
        readonly Dictionary<uint, KeyValuePair<uint, long>> closed = new Dictionary<uint, KeyValuePair<uint, long>>();   // sid -> (recvNext, until)
        readonly AutoResetEvent beatNow = new AutoResetEvent(false);
        readonly ManualResetEvent done = new ManualResetEvent(false);
        Socket tun;
        Crypt crypt;
        int slot; string code, token, partyName = "";
        IPAddress self;
        IPEndPoint publicEp, localEp;
        ulong seq = (ulong)(DateTime.UtcNow - new DateTime(2026, 1, 1, 0, 0, 0, DateTimeKind.Utc)).Ticks;   // higher after every restart
        uint sidNext;
        HashSet<int> myUdp = new HashSet<int>(), myTcp = new HashSet<int>();
        IPEndPoint[] stun = new IPEndPoint[0]; int stunTurn; long nextStun, lastStunAsk;
        byte[] stunTx;
        string lobbyState = "starting";
        // Each member's pings to the others (from the lobby): the whole party's table, for host advice and routing.
        readonly Dictionary<int, Dictionary<int, int>> views = new Dictionary<int, Dictionary<int, int>>();
        int hostSlot; string myName = "", suggestion = ""; Dictionary<string, object> advice;
        readonly List<KeyValuePair<long, KeyValuePair<byte[], IPEndPoint>>> delayed = new List<KeyValuePair<long, KeyValuePair<byte[], IPEndPoint>>>();
        long dropUntil;
        volatile bool stopping, gone;
        int exitCode;

        public Link(Options opts) { o = opts; }
        IPAddress VAddr(int s) { return IPAddress.Parse(o.Subnet + "." + s); }

        // ---- Start, lobby -------------------------------------------------------------------------------------------
        public int Run()
        {
            try { if (File.Exists(o.QuitFile)) File.Delete(o.QuitFile); } catch { }   // a stale one from an earlier run
            WriteStatus(new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
                { "time", DateTime.UtcNow.ToString("o") }, { "state", "starting" }, { "code", o.Join ?? "" } }));
            tun = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
            Util.NoConnReset(tun);
            tun.ReceiveBufferSize = 4 << 20;   // room for a burst of resent stream pieces after a dropout
            tun.SendBufferSize = 1 << 20;
            tun.Bind(new IPEndPoint(IPAddress.Parse(o.Bind), o.Port));
            Util.Log("tunnel on {0}", Util.Str((IPEndPoint)tun.LocalEndPoint));
            localEp = LocalEndpoint();
            new Thread(TunnelThread) { IsBackground = true, Name = "tunnel" }.Start();
            if (o.TestDelay.Count > 0) new Thread(DelayThread) { IsBackground = true, Name = "delay" }.Start();
            if (!o.NoStun)
            {
                ResolveStun();
                AskStun(Util.Ms);
                for (int i = 0; i < 15 && publicEp == null; i++) Thread.Sleep(100);
                if (publicEp == null) Util.Log("no answer from STUN yet: joining without a public address (it is posted when it comes)");
            }
            if (!Enter()) return exitCode;
            Util.Out("@code " + code);
            Util.Out("@slot " + slot);
            Util.Out("@address " + self);
            var all = new List<string>();
            for (int s = 1; s <= MAX_SLOT; s++) all.Add(VAddr(s).ToString());
            Util.Out("@peers " + string.Join(",", all.ToArray()));
            new Thread(TickThread) { IsBackground = true, Name = "tick" }.Start();
            new Thread(PortsThread) { IsBackground = true, Name = "ports" }.Start();
            new Thread(LobbyThread) { IsBackground = true, Name = "lobby" }.Start();
            new Thread(InputThread) { IsBackground = true, Name = "input" }.Start();
            Console.CancelKeyPress += delegate (object sender, ConsoleCancelEventArgs e) { e.Cancel = true; Stop(0); };
            done.WaitOne();
            Util.Flush();
            return exitCode;
        }

        IPEndPoint LocalEndpoint()
        {
            int port = ((IPEndPoint)tun.LocalEndPoint).Port;
            IPAddress a = null;
            if (o.LocalIp != null) IPAddress.TryParse(o.LocalIp, out a);
            else if (o.Bind != "0.0.0.0") a = IPAddress.Parse(o.Bind);
            else
            {
                try
                {   // a UDP "connect" sends nothing: it only picks the adapter with the default route
                    using (var s = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp)) { s.Connect("8.8.8.8", 53); a = ((IPEndPoint)s.LocalEndPoint).Address; }
                }
                catch { }
            }
            return a == null ? null : new IPEndPoint(a, port);
        }

        bool Enter()
        {
            Dictionary<string, object> r; int status;
            try
            {
                if (o.Resume)
                {
                    var js = new JavaScriptSerializer();
                    var sess = (Dictionary<string, object>)js.DeserializeObject(File.ReadAllText(o.Session));
                    code = (string)sess["code"]; token = (string)sess["token"];
                    if (sess.ContainsKey("lobby") && o.LobbyGiven == false) o.Lobby = (string)sess["lobby"];
                    r = Http.Post(o.Lobby + "/api/beat", BeatBody(), out status);
                    if (status == 404)
                    {
                        Util.Out("@gone");
                        Util.Log("that party is gone (closed, or the slot was given up)");
                        try { File.Delete(o.Session); } catch { }
                        Ended("gone", "The party has closed.");
                        exitCode = 3;
                        return false;
                    }
                    if (status == 200) Util.Log("back in party {0}", code);
                }
                else if (o.Host != null)
                {
                    var b = new Dictionary<string, object> { { "name", o.Host }, { "host", o.Name }, { "game", o.Game }, { "region", o.Region },
                                                             { "slots", o.Slots }, { "password", o.Password }, { "note", o.Note } };
                    AddEndpoints(b);
                    r = Http.Post(o.Lobby + "/api/host", b, out status);
                }
                else
                {
                    var b = new Dictionary<string, object> { { "code", o.Join }, { "name", o.Name }, { "game", o.Game }, { "password", o.Password } };
                    AddEndpoints(b);
                    r = Http.Post(o.Lobby + "/api/join", b, out status);
                }
            }
            catch (Exception e)
            {
                Util.Log("the lobby can't be reached: {0}", e.Message);
                Ended("unreachable", "The party list can't be reached right now. Check the internet connection and try again.");
                exitCode = 2;
                return false;
            }
            if (status != 200)
            {
                string why = r != null && r.ContainsKey("error") ? Convert.ToString(r["error"]) : ("HTTP " + status);
                Util.Log("the lobby said no: {0}", why);
                Ended(status >= 500 ? "unreachable" : "refused", why);
                exitCode = 2;
                return false;
            }
            lock (L)
            {
                if (r.ContainsKey("code")) code = (string)r["code"];
                if (r.ContainsKey("token")) token = (string)r["token"];
                slot = Convert.ToInt32(r["slot"]);
                self = VAddr(slot);
                byte[] key = Util.Hex(r.ContainsKey("key") ? r["key"] as string : null);
                if (key == null || key.Length != 32) { Util.Log("the lobby gave no party key"); Ended("refused", "The party list answered without a party key."); exitCode = 2; return false; }
                crypt = new Crypt(key);
                Apply(r);
            }
            var js2 = new JavaScriptSerializer();
            File.WriteAllText(o.Session, js2.Serialize(new Dictionary<string, object> { { "lobby", o.Lobby }, { "code", code }, { "token", token }, { "slot", slot } }));
            Util.Log("in party {0} \"{1}\" as slot {2} ({3})", code, partyName, slot, self);
            return true;
        }

        void AddEndpoints(Dictionary<string, object> b)
        {
            lock (L)
            {
                if (publicEp != null) b["endpoint"] = Util.Str(publicEp);
                if (localEp != null) b["local"] = Util.Str(localEp);
            }
        }
        Dictionary<string, object> BeatBody()
        {
            var b = new Dictionary<string, object> { { "code", code }, { "token", token } };
            AddEndpoints(b);
            lock (L)
            {
                var rt = new Dictionary<string, object>();
                foreach (var p in peers.Values)
                    if (p.Samples >= 3 && (p.State == "direct" || p.State == "relayed")) rt[p.Slot.ToString()] = (int)Math.Round(p.Rtt);
                b["rtts"] = rt;
            }
            return b;
        }

        // Under L: the party and its members from a lobby answer.
        void Apply(Dictionary<string, object> r)
        {
            var party = r.ContainsKey("party") ? r["party"] as Dictionary<string, object> : null;
            if (party != null && party.ContainsKey("name")) partyName = (string)party["name"];
            var seen = new HashSet<int>();
            var list = r.ContainsKey("members") ? r["members"] as object[] : null;
            if (list == null) return;
            long now = Util.Ms;
            foreach (object x in list)
            {
                var m = x as Dictionary<string, object>;
                if (m == null) continue;
                int s = Convert.ToInt32(m["slot"]);
                if (s < 1 || s > MAX_SLOT) continue;
                if (m.ContainsKey("host") && m["host"] is bool && (bool)m["host"]) hostSlot = s;
                var rt = m.ContainsKey("rtts") ? m["rtts"] as Dictionary<string, object> : null;
                if (rt != null)
                {
                    var v = new Dictionary<int, int>();
                    foreach (var kv in rt) { int k; if (int.TryParse(kv.Key, out k)) v[k] = Convert.ToInt32(kv.Value); }
                    views[s] = v;
                }
                if (s == slot) { if (m.ContainsKey("name")) myName = (string)m["name"]; continue; }
                seen.Add(s);
                Peer p;
                if (!peers.TryGetValue(s, out p)) { p = new Peer { Slot = s }; peers[s] = p; Util.Log("slot {0} joined", s); }
                p.Name = m.ContainsKey("name") ? (string)m["name"] : "";
                var pub = Util.ParseEp(m.ContainsKey("endpoint") ? m["endpoint"] : null);
                var loc = Util.ParseEp(m.ContainsKey("local") ? m["local"] : null);
                if (pub != null && !pub.Equals(p.Pub)) { p.Pub = pub; p.LastPunch = 0; }
                if (loc != null && !loc.Equals(p.Loc)) { p.Loc = loc; p.LastPunch = 0; }
            }
            var goneSlots = new List<int>();
            foreach (int s in peers.Keys) if (!seen.Contains(s)) goneSlots.Add(s);
            foreach (int s in goneSlots)
            {
                Util.Log("slot {0} ({1}) left the party", s, peers[s].Name);
                peers.Remove(s);
                views.Remove(s);
                var drop = new List<Stream>();
                foreach (var st in streams.Values) if (st.Peer == s) drop.Add(st);
                foreach (var st in drop) Abort(st, false);
            }
        }

        void LobbyThread()
        {
            int wait = 5000;
            while (!stopping)
            {
                beatNow.WaitOne(wait);
                if (stopping) break;
                int status; Dictionary<string, object> r;
                try { r = Http.Post(o.Lobby + "/api/beat", BeatBody(), out status); }
                catch (Exception e) { lock (L) lobbyState = "retrying (" + e.Message + ")"; wait = 2000; continue; }
                if (status == 404)
                {
                    lock (L) lobbyState = "gone";
                    gone = true;
                    Util.Out("@gone");
                    Util.Log("the party is gone (the host closed it, or this slot was given up)");
                    try { File.Delete(o.Session); } catch { }
                    Stop(3);
                    return;
                }
                if (status != 200) { lock (L) lobbyState = "retrying (HTTP " + status + ")"; wait = 2000; continue; }
                lock (L) { lobbyState = "ok"; Apply(r); }
                wait = 5000;
            }
        }

        void InputThread()
        {
            string line;
            while ((line = Console.ReadLine()) != null)   // the launcher may close our input when it exits: that is not "quit"
                if (line.Trim() == "quit") { Stop(0); return; }
        }

        void Stop(int code)
        {
            if (stopping) return;
            stopping = true;
            exitCode = code;
            if (!gone)
            {
                int status;
                try { Http.Post(o.Lobby + "/api/leave", new Dictionary<string, object> { { "code", this.code }, { "token", token } }, out status); Util.Log("left the party"); }
                catch (Exception e) { Util.Log("couldn't tell the lobby we left ({0}): the slot frees itself in 2 minutes", e.Message); }
                try { File.Delete(o.Session); } catch { }
            }
            string json;
            lock (L) { json = StatusJson(gone ? "gone" : "stopped"); foreach (var st in new List<Stream>(streams.Values)) Abort(st, true); }
            WriteStatus(json);
            done.Set();
        }

        public void Failed(string why) { Ended("error", why); }

        // Status for a start that didn't get into the party: state refused / unreachable / gone, and a plain reason.
        void Ended(string state, string error)
        {
            WriteStatus(new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
                { "time", DateTime.UtcNow.ToString("o") }, { "state", state }, { "error", error }, { "code", code ?? o.Join ?? "" } }));
        }

        // ---- STUN ---------------------------------------------------------------------------------------------------
        void ResolveStun()
        {
            var list = new List<IPEndPoint>();
            foreach (string s in StunServers)
            {
                try
                {
                    int c = s.LastIndexOf(':');
                    foreach (var a in Dns.GetHostAddresses(s.Substring(0, c)))
                        if (a.AddressFamily == AddressFamily.InterNetwork) { list.Add(new IPEndPoint(a, int.Parse(s.Substring(c + 1)))); break; }
                }
                catch { }
            }
            lock (L) stun = list.ToArray();
            if (list.Count == 0) Util.Log("STUN servers can't be found right now");
        }
        void AskStun(long now)
        {
            IPEndPoint to;
            lock (L)
            {
                if (stun.Length == 0) return;
                to = stun[stunTurn++ % stun.Length];
                stunTx = new byte[12];
                new Random().NextBytes(stunTx);
                lastStunAsk = now;
            }
            var b = new byte[20];
            b[1] = 0x01;                                  // binding request, no attributes
            b[4] = 0x21; b[5] = 0x12; b[6] = 0xA4; b[7] = 0x42;
            Buffer.BlockCopy(stunTx, 0, b, 8, 12);
            RawSend(b, to);
        }
        // A binding success answer: the address this socket has on the internet.
        public static IPEndPoint ParseStun(byte[] b, int n, byte[] tx)
        {
            if (n < 20 || b[0] != 0x01 || b[1] != 0x01 || b[4] != 0x21 || b[5] != 0x12 || b[6] != 0xA4 || b[7] != 0x42) return null;
            if (tx != null) for (int i = 0; i < 12; i++) if (b[8 + i] != tx[i]) return null;
            int at = 20, end = Math.Min(n, 20 + Util.R16(b, 2));
            IPEndPoint plain = null;
            while (at + 4 <= end)
            {
                int type = Util.R16(b, at), len = Util.R16(b, at + 2), v = at + 4;
                if (v + len > end) break;
                if ((type == 0x0020 || type == 0x0001) && len >= 8 && b[v + 1] == 0x01)
                {
                    int port = Util.R16(b, v + 2);
                    var a = new byte[] { b[v + 4], b[v + 5], b[v + 6], b[v + 7] };
                    if (type == 0x0020)
                    {
                        port ^= 0x2112;
                        a[0] ^= 0x21; a[1] ^= 0x12; a[2] ^= 0xA4; a[3] ^= 0x42;
                        return new IPEndPoint(new IPAddress(a), port);
                    }
                    plain = new IPEndPoint(new IPAddress(a), port);
                }
                at = v + ((len + 3) & ~3);
            }
            return plain;
        }

        // ---- The tunnel socket --------------------------------------------------------------------------------------
        void RawSend(byte[] b, IPEndPoint to)
        {
            if (to == null || Util.Ms < dropUntil) return;
            int ms;
            if (o.TestDelay.TryGetValue(to.Port, out ms))
            {   // test only: a slow line to that tunnel port
                lock (delayed) delayed.Add(new KeyValuePair<long, KeyValuePair<byte[], IPEndPoint>>(Util.Ms + ms, new KeyValuePair<byte[], IPEndPoint>(b, to)));
                return;
            }
            try { tun.SendTo(b, to); } catch (Exception) { }
        }
        void DelayThread()
        {
            while (!stopping)
            {
                Thread.Sleep(2);
                var due = new List<KeyValuePair<byte[], IPEndPoint>>();
                long now = Util.Ms;
                lock (delayed)
                {
                    for (int i = 0; i < delayed.Count; i++) if (delayed[i].Key <= now) { due.Add(delayed[i].Value); delayed.RemoveAt(i--); }
                }
                foreach (var d in due) try { tun.SendTo(d.Key, d.Value); } catch { }
            }
        }

        void TunnelThread()
        {
            var buf = new byte[65536];
            while (!stopping)
            {
                EndPoint from = new IPEndPoint(IPAddress.Any, 0);
                int n;
                try { n = tun.ReceiveFrom(buf, ref from); }
                catch (ObjectDisposedException) { return; }
                catch (SocketException) { Thread.Sleep(50); continue; }
                if (Util.Ms < dropUntil) continue;
                var x = (IPEndPoint)from;
                if (n >= 20 && buf[0] == 0x01 && buf[1] == 0x01)
                {
                    IPEndPoint me;
                    lock (L) me = ParseStun(buf, n, stunTx);
                    if (me != null)
                    {
                        bool changed;
                        lock (L) { changed = !me.Equals(publicEp); if (changed) publicEp = me; }
                        if (changed) { Util.Log("public address {0}", Util.Str(me)); beatNow.Set(); }
                    }
                    continue;
                }
                lock (L) { try { Frame(buf, n, x); } catch (Exception e) { Util.Log("bad frame from {0}: {1}", Util.Str(x), e.Message); } }
            }
        }

        // Under L.
        void Frame(byte[] buf, int n, IPEndPoint from)
        {
            if (crypt == null || !Crypt.Looks(buf, n) || !crypt.Verify(buf, n)) return;
            byte type = buf[4]; int src = buf[5], dst = buf[6]; bool relayed = buf[7] != 0;
            if (src == slot || src < 1 || src > MAX_SLOT) return;
            long now = Util.Ms;
            Peer p;
            if (!peers.TryGetValue(src, out p)) { p = new Peer { Slot = src }; peers[src] = p; beatNow.Set(); }   // a check-in now fills in the name
            if (!relayed) { if (p.Active == null || !p.Active.Equals(from)) p.Active = from; p.LastRecv = now; }
            if (dst != slot)
            {   // pass it on: a member that can't reach dst directly sends through us
                Peer d;
                if (!relayed && peers.TryGetValue(dst, out d) && d.Direct(now))
                {
                    var copy = new byte[n];
                    Buffer.BlockCopy(buf, 0, copy, 0, n);
                    copy[7] = 1;
                    RawSend(copy, d.Active);
                }
                return;
            }
            if (!p.Accept(Util.R64(buf, 8))) return;   // a copy, or replayed
            if (relayed) p.LastRelayRecv = now;
            byte[] pl = crypt.Open(buf, n);
            switch (type)
            {
                case T_PING:
                    if (pl.Length >= 12) p.Bitmap = Util.R32(pl, 8);
                    {
                        var b = new List<byte>(12);
                        Util.U64(b, Util.R64(pl, 0));
                        Util.U32(b, MyBitmap(now));
                        byte[] f = crypt.Make(T_PONG, slot, src, ++seq, b.ToArray());
                        if (relayed) Send(p, f, now); else RawSend(f, from);
                    }
                    break;
                case T_PONG:
                    if (pl.Length >= 12)
                    {
                        double sample = now - (long)Util.R64(pl, 0);
                        if (sample >= 0 && sample < 10000) p.AddSample(sample);
                        p.Bitmap = Util.R32(pl, 8);
                    }
                    break;
                case T_UDP: GameUdp(p, pl); break;
                case T_PORTS: Ports(p, pl); break;
                case T_DATA: Data(p, pl, now); break;
                case T_ACK: Ack(p, pl, now); break;
                case T_RST:
                    {
                        Stream st;
                        if (pl.Length >= 4 && streams.TryGetValue(Util.R32(pl, 0), out st) && st.Peer == p.Slot) Abort(st, false);
                    }
                    break;
            }
        }

        uint MyBitmap(long now)
        {
            uint m = 0;
            foreach (var q in peers.Values) if (q.Direct(now)) m |= 1u << q.Slot;
            return m;
        }

        // Under L: the best way to peer p now: direct, or through a member that reaches it directly.
        Peer RelayFor(Peer p, long now)
        {
            Peer best = null;
            foreach (var r in peers.Values)
                if (r != p && r.Direct(now) && (r.Bitmap & (1u << p.Slot)) != 0 && (best == null || r.Rtt < best.Rtt)) best = r;
            return best;
        }
        // Under L. A direct peer can still be faster through another member (A-C slow, A-B and B-C quick): the
        // game's traffic then goes that way while the pings keep measuring the straight line.
        void Send(Peer p, byte[] f, long now)
        {
            if (p.Direct(now))
            {
                Peer via = null;
                double best = p.Rtt < 0 ? -1 : 0.8 * p.Rtt - 10;
                if (p.SmartVia != 0 && p.Rtt >= 0) best = 0.9 * p.Rtt;   // easier to stay on a detour than to take one
                foreach (var r in peers.Values)
                {
                    if (best < 0 || r == p || !r.Direct(now) || r.Rtt < 0 || (r.Bitmap & (1u << p.Slot)) == 0) continue;
                    double leg = PairRtt(r.Slot, p.Slot);
                    if (leg >= 0 && r.Rtt + leg < best) { best = r.Rtt + leg; via = r; }
                }
                int v = via == null ? 0 : via.Slot;
                if (v != p.SmartVia)
                {
                    if (v == 0) Util.Log("slot {0}: straight there again ({1} ms)", p.Slot, (int)p.Rtt);
                    else Util.Log("slot {0}: faster through slot {1} ({2} ms instead of {3} ms)", p.Slot, v, (int)best, (int)p.Rtt);
                    p.SmartVia = v;
                }
                RawSend(f, via == null ? p.Active : via.Active);
                return;
            }
            var rr = RelayFor(p, now);
            if (rr != null) RawSend(f, rr.Active);
        }

        // Under L: the ping between two members in ms, or -1 when nobody has measured it yet.
        double PairRtt(int i, int j)
        {
            if (i == j) return 0;
            if (i == slot || j == slot)
            {
                Peer p;
                if (peers.TryGetValue(i == slot ? j : i, out p) && p.Samples >= 3 && (p.State == "direct" || p.State == "relayed")) return p.Rtt;
            }
            int a = View(i, j), b = View(j, i);
            if (a >= 0 && b >= 0) return (a + b) / 2.0;
            return a >= 0 ? a : b;
        }
        int View(int from, int to)
        {
            Dictionary<int, int> v; int ms;
            return views.TryGetValue(from, out v) && v.TryGetValue(to, out ms) ? ms : -1;
        }
        string NameOf(int s)
        {
            if (s == slot) return myName != "" ? myName : o.Name != "" ? o.Name : "slot " + s;
            Peer p;
            return peers.TryGetValue(s, out p) && p.Name != "" ? p.Name : "slot " + s;
        }

        // Under L: everyone's ping to the host now, and what it would be with each other member hosting.
        void Advise()
        {
            var slots = new List<int> { slot };
            slots.AddRange(peers.Keys);
            slots.Sort();
            if (slots.Count < 2 || hostSlot == 0) { advice = null; return; }
            var options = new List<object>();
            int best = 0;
            double bestWorst = 0, bestAvg = 0, curWorst = -1;
            foreach (int h in slots)
            {
                double worst = 0, sum = 0;
                bool known = true;
                foreach (int m in slots)
                {
                    if (m == h) continue;
                    double r = PairRtt(m, h);
                    if (r < 0) { known = false; break; }
                    worst = Math.Max(worst, r);
                    sum += r;
                }
                if (!known) continue;
                double avg = sum / (slots.Count - 1);
                options.Add(new Dictionary<string, object> { { "slot", h }, { "name", NameOf(h) }, { "worst_ms", (int)Math.Round(worst) },
                                                             { "avg_ms", (int)Math.Round(avg) }, { "current", h == hostSlot } });
                if (h == hostSlot) curWorst = worst;
                if (best == 0 || worst < bestWorst - 0.5 || (Math.Abs(worst - bestWorst) <= 0.5 && avg < bestAvg)) { best = h; bestWorst = worst; bestAvg = avg; }
            }
            options.Sort((a, b) => ((int)((Dictionary<string, object>)a)["worst_ms"]).CompareTo((int)((Dictionary<string, object>)b)["worst_ms"]));
            string text = "";
            if (best != 0 && best != hostSlot && curWorst >= 0 && bestWorst + 15 < curWorst && bestWorst < 0.85 * curWorst)
                text = string.Format("{0} would be a better host: the highest ping in the party would be {1} ms instead of {2} ms.",
                                     NameOf(best), (int)Math.Round(bestWorst), (int)Math.Round(curWorst));
            double mine = hostSlot == slot ? 0 : PairRtt(slot, hostSlot);
            advice = new Dictionary<string, object> { { "host", hostSlot }, { "host_name", NameOf(hostSlot) }, { "your_ping_to_host_ms", mine < 0 ? -1 : (int)Math.Round(mine) },
                                                      { "best", best }, { "suggestion", text }, { "options", options } };
            if (text != suggestion) { suggestion = text; if (text != "") Util.Log("advice: {0}", text); }
        }
        void SendTo(int dst, byte type, byte[] payload)
        {
            Peer p;
            if (crypt == null || !peers.TryGetValue(dst, out p)) return;
            Send(p, crypt.Make(type, slot, dst, ++seq, payload), Util.Ms);
        }

        // ---- Health: punching, pings, state ------------------------------------------------------------------------
        void TickThread()
        {
            long lastStatus = 0, lastLocal = Util.Ms, lastDrop = 0, lastAdvice = 0;
            while (!stopping)
            {
                Thread.Sleep(50);
                long now = Util.Ms;
                if (now - lastDrop > 200)
                {
                    lastDrop = now;
                    bool quit = false;
                    try { quit = File.Exists(o.QuitFile); } catch { }
                    if (quit)
                    {   // the launcher's Leave: the link is started hidden, with no input to write "quit" to
                        try { File.Delete(o.QuitFile); } catch { }
                        Util.Log("asked to leave");
                        new Thread(() => Stop(0)) { IsBackground = true }.Start();
                        break;
                    }
                    if (o.DropFile != null) try
                    {
                        if (File.Exists(o.DropFile))
                        {
                            int ms = int.Parse(File.ReadAllText(o.DropFile).Trim());
                            File.Delete(o.DropFile);
                            dropUntil = now + ms;
                            Util.Log("test: dropping all tunnel traffic for {0} ms", ms);
                        }
                    }
                    catch { }
                }
                if (now - lastLocal >= 10000)
                {
                    lastLocal = now;
                    var l = LocalEndpoint();
                    bool changed;
                    lock (L) { changed = l != null && !l.Equals(localEp); if (changed) localEp = l; }
                    if (changed) { Util.Log("local address {0}", Util.Str(l)); beatNow.Set(); }
                }
                bool anyDown = false;
                string status = null;
                lock (L)
                {
                    uint mine = MyBitmap(now);
                    foreach (var p in peers.Values)
                    {
                        bool direct = p.Direct(now);
                        if (!direct)
                        {
                            if (now - p.LastPunch >= 200)
                            {
                                p.LastPunch = now;
                                var tried = new List<IPEndPoint>();
                                foreach (var ep in new[] { p.Pub, p.Loc, p.Active })
                                    if (ep != null && !tried.Contains(ep)) { tried.Add(ep); RawSend(Ping(p, mine), ep); }
                            }
                            var r = RelayFor(p, now);
                            if (r != null && now - p.LastRelayPing >= 250) { p.LastRelayPing = now; RawSend(Ping(p, mine), r.Active); }
                        }
                        else if (now - p.LastPing >= 250) { p.LastPing = now; RawSend(Ping(p, mine), p.Active); }
                        string state = direct ? "direct" : now - p.LastRelayRecv < 1500 ? "relayed" : p.Ever ? "reconnecting" : "connecting";
                        if (state == "relayed") { var r = RelayFor(p, now); p.Via = r == null ? 0 : r.Slot; }
                        if (state != p.State)
                        {
                            Util.Log("slot {0} ({1}): {2}{3}", p.Slot, p.Name, state,
                                     state == "direct" ? " at " + Util.Str(p.Active) : state == "relayed" ? " through slot " + p.Via : "");
                            if ((state == "direct" || state == "relayed") && p.State != "direct" && p.State != "relayed")
                                foreach (var st in streams.Values)   // back: resend what waited at once, not at the end of a long back-off
                                    if (st.Peer == p.Slot) foreach (var g in st.Unacked) { g.SentAt = 0; g.Tries = 1; }
                            p.State = state;
                            if (state == "direct" || state == "relayed") p.Ever = true;
                        }
                        if (state == "reconnecting" || (state == "connecting" && now - p.LastPunch < 60000)) anyDown = true;
                    }
                    Retransmit(now);
                    if (now - lastAdvice >= 2000) { lastAdvice = now; Advise(); }
                    if (now - lastStatus >= 1000) { lastStatus = now; status = StatusJson(null); }
                }
                WriteStatus(status);
                status = null;
                if (!o.NoStun && (now >= nextStun || (anyDown && now - lastStunAsk >= 3000)))
                {
                    nextStun = now + 20000;
                    if (stun.Length == 0) ResolveStun();
                    AskStun(now);
                }
            }
        }

        byte[] Ping(Peer p, uint mine)
        {
            var b = new List<byte>(12);
            Util.U64(b, (ulong)Util.Ms);
            Util.U32(b, mine);
            return crypt.Make(T_PING, slot, p.Slot, ++seq, b.ToArray());
        }

        // Under L: the status as text; written to the file after L is let go (a slow disk must not hold up pings).
        string StatusJson(string over)
        {
            var members = new List<object>();
            members.Add(new Dictionary<string, object> { { "slot", slot }, { "name", NameOf(slot) }, { "state", "you" }, { "host", slot == hostSlot } });
            foreach (var p in peers.Values)
                members.Add(new Dictionary<string, object> { { "slot", p.Slot }, { "name", p.Name }, { "state", p.State }, { "host", p.Slot == hostSlot },
                                                             { "rtt_ms", p.Rtt < 0 ? -1 : (int)Math.Round(p.Rtt) },
                                                             { "via", p.State == "relayed" ? p.Via : p.State == "direct" ? p.SmartVia : 0 } });
            members.Sort((a, b) => ((int)((Dictionary<string, object>)a)["slot"]).CompareTo((int)((Dictionary<string, object>)b)["slot"]));
            var st = new Dictionary<string, object> { { "time", DateTime.UtcNow.ToString("o") }, { "state", over ?? "running" }, { "code", code },
                                                      { "party", partyName }, { "slot", slot }, { "address", self == null ? "" : self.ToString() },
                                                      { "lobby", lobbyState }, { "streams", streams.Count }, { "members", members }, { "advice", advice } };
            return new JavaScriptSerializer().Serialize(st);
        }
        void WriteStatus(string json)
        {
            if (json == null) return;
            try
            {
                string tmp = o.Status + ".tmp";
                File.WriteAllText(tmp, json);
                if (File.Exists(o.Status)) File.Delete(o.Status);
                File.Move(tmp, o.Status);
            }
            catch { }
        }

        // ---- What this PC's game listens on, and stand-ins for the others ------------------------------------------
        // Its own thread: Windows' list of every open port can take seconds on a busy PC, and pings must not wait.
        void PortsThread()
        {
            bool saidSlow = false;
            while (!stopping)
            {
                long t0 = Util.Ms;
                ScanPorts();
                long took = Util.Ms - t0;
                if (took > 500 && !saidSlow) { saidSlow = true; Util.Log("listing this PC's open ports took {0} ms (a busy PC): the game's ports are found a little later", took); }
                Thread.Sleep(1000);
            }
        }

        void ScanPorts()
        {
            if (self == null) return;
            var udp = new HashSet<int>(); var tcp = new HashSet<int>();
            try
            {
                var props = IPGlobalProperties.GetIPGlobalProperties();
                foreach (var e in props.GetActiveUdpListeners()) if (e.Address.Equals(self)) udp.Add(e.Port);
                foreach (var e in props.GetActiveTcpListeners()) if (e.Address.Equals(self)) tcp.Add(e.Port);
            }
            catch { return; }
            long now = Util.Ms;
            lock (L)
            {
                bool changed = !udp.SetEquals(myUdp) || !tcp.SetEquals(myTcp);
                if (changed) Util.Log("this game listens on UDP {0} and TCP {1}", Join(udp), Join(tcp));
                myUdp = udp; myTcp = tcp;
                foreach (var p in peers.Values)
                {
                    if (!changed && now - p.LastPortsSent < 3000) continue;
                    p.LastPortsSent = now;
                    var b = new List<byte>();
                    Util.U16(b, udp.Count + tcp.Count);
                    foreach (int x in udp) { b.Add(17); Util.U16(b, x); }
                    foreach (int x in tcp) { b.Add(6); Util.U16(b, x); }
                    SendTo(p.Slot, T_PORTS, b.ToArray());
                }
            }
        }
        static string Join(HashSet<int> s) { if (s.Count == 0) return "-"; var l = new List<int>(s); l.Sort(); return string.Join(",", l.ConvertAll(x => x.ToString()).ToArray()); }

        // Under L.
        void Ports(Peer p, byte[] pl)
        {
            if (pl.Length < 2) return;
            int n = Util.R16(pl, 0);
            for (int i = 0; i < n && 2 + 3 * i + 3 <= pl.Length; i++)
            {
                int proto = pl[2 + 3 * i], port = Util.R16(pl, 3 + 3 * i);
                if (proto == 17) StandInUdp(p.Slot, port);
                else if (proto == 6) StandInTcp(p.Slot, port);
            }
        }

        bool BindFailedRecently(long key)
        {
            long t;
            return bindFailed.TryGetValue(key, out t) && Util.Ms - t < 10000;
        }

        // Under L: a socket at the other member's address on this PC, so this game can send to it, and so what it
        // sends this game arrives from its address and port.
        Socket StandInUdp(int s, int port)
        {
            long key = ((long)s << 16) | (uint)port;
            Socket k;
            if (udpIn.TryGetValue(key, out k)) return k;
            if (BindFailedRecently(key)) return null;
            try
            {
                k = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
                Util.NoConnReset(k);
                k.Bind(new IPEndPoint(VAddr(s), port));
            }
            catch (Exception e)
            {
                bindFailed[key] = Util.Ms;
                Util.Log("can't stand in for slot {0} at UDP {1}: {2}", s, port, e.Message);
                return null;
            }
            udpIn[key] = k;
            UdpReceive(k, s, port, new byte[65536]);
            return k;
        }

        void UdpReceive(Socket k, int s, int port, byte[] buf)   // one receive at a time per socket, so one buffer each
        {
            EndPoint from = new IPEndPoint(IPAddress.Any, 0);
            try
            {
                k.BeginReceiveFrom(buf, 0, buf.Length, SocketFlags.None, ref from, ar =>
                {
                    EndPoint f = new IPEndPoint(IPAddress.Any, 0);
                    int n;
                    try { n = k.EndReceiveFrom(ar, ref f); }
                    catch (ObjectDisposedException) { return; }
                    catch (SocketException) { UdpReceive(k, s, port, buf); return; }
                    var fe = (IPEndPoint)f;
                    lock (L)
                    {
                        if (self != null && fe.Address.Equals(self))
                        {
                            var b = new List<byte>(n + 4);
                            Util.U16(b, fe.Port);
                            Util.U16(b, port);
                            for (int i = 0; i < n; i++) b.Add(buf[i]);
                            SendTo(s, T_UDP, b.ToArray());
                        }
                    }
                    UdpReceive(k, s, port, buf);
                }, null);
            }
            catch (ObjectDisposedException) { }
        }

        // Under L: a datagram from peer p's game for this game.
        void GameUdp(Peer p, byte[] pl)
        {
            if (pl.Length < 4 || self == null) return;
            int sp = Util.R16(pl, 0), dp = Util.R16(pl, 2);
            var k = StandInUdp(p.Slot, sp);
            if (k == null) return;
            try { k.SendTo(pl, 4, pl.Length - 4, SocketFlags.None, new IPEndPoint(self, dp)); } catch { }
        }

        // Under L.
        void StandInTcp(int s, int port)
        {
            long key = ((long)s << 16) | (uint)port;
            if (tcpIn.ContainsKey(key) || BindFailedRecently(key)) return;
            TcpListener t;
            try { t = new TcpListener(VAddr(s), port); t.Start(); }
            catch (Exception e)
            {
                bindFailed[key] = Util.Ms;
                Util.Log("can't stand in for slot {0} at TCP {1}: {2}", s, port, e.Message);
                return;
            }
            tcpIn[key] = t;
            TcpAccept(t, s, port);
        }

        void TcpAccept(TcpListener t, int s, int port)
        {
            try
            {
                t.BeginAcceptSocket(ar =>
                {
                    Socket c;
                    try { c = t.EndAcceptSocket(ar); } catch { return; }
                    TcpAccept(t, s, port);
                    var rem = (IPEndPoint)c.RemoteEndPoint;
                    lock (L)
                    {
                        if (self == null || !rem.Address.Equals(self) || !peers.ContainsKey(s))
                        {
                            Util.Log("TCP to slot {0} port {1} from {2} not carried: only this game's address ({3}) is", s, port, rem, self);
                            c.Close();
                            return;
                        }
                        var st = new Stream { Sid = ((uint)slot << 24) | (++sidNext & 0xFFFFFF), Peer = s, Sock = c, SrcPort = rem.Port, DstPort = port, LastProgress = Util.Ms };
                        streams[st.Sid] = st;
                        Util.Log("TCP to slot {0} port {1}: stream {2:X8}", s, port, st.Sid);
                        Queue(st, new byte[0], false);   // opens it on the other side even if this end says nothing first
                        StartReader(st);
                    }
                }, null);
            }
            catch (ObjectDisposedException) { }
        }

        // ---- Reliable streams --------------------------------------------------------------------------------------
        void StartReader(Stream st)
        {
            new Thread(() => Reader(st)) { IsBackground = true, Name = "stream in" }.Start();
            new Thread(() => Writer(st)) { IsBackground = true, Name = "stream out" }.Start();
        }

        void Reader(Stream st)
        {
            var buf = new byte[8192];
            while (true)
            {
                int n;
                try { n = st.Sock.Receive(buf); } catch { n = -1; }
                lock (L)
                {
                    if (st.Closed) return;
                    if (n < 0) { Abort(st, true); return; }
                    if (n == 0) { Queue(st, new byte[0], true); return; }
                    for (int at = 0; at < n; at += SEG)
                    {
                        int len = Math.Min(SEG, n - at);
                        var d = new byte[len];
                        Buffer.BlockCopy(buf, at, d, 0, len);
                        Queue(st, d, false);
                    }
                    while (st.InFlight > WINDOW && !st.Closed && !stopping) Monitor.Wait(L, 200);
                }
            }
        }

        // Under L.
        void Queue(Stream st, byte[] d, bool fin)
        {
            var g = new Seg { Off = st.SendNext, Data = d, Fin = fin };
            st.SendNext = g.End;
            st.InFlight += d.Length;
            if (fin) st.FinSent = true;
            st.Unacked.Add(g);
            SendSeg(st, g);
        }
        void SendSeg(Stream st, Seg g)
        {
            var b = new List<byte>(g.Data.Length + 13);
            Util.U32(b, st.Sid); Util.U32(b, g.Off); b.Add((byte)(g.Fin ? 1 : 0)); Util.U16(b, st.SrcPort); Util.U16(b, st.DstPort);
            b.AddRange(g.Data);
            g.SentAt = Util.Ms;
            g.Tries++;
            SendTo(st.Peer, T_DATA, b.ToArray());
        }
        void SendAck(int peer, uint sid, uint ack)
        {
            var b = new List<byte>(8);
            Util.U32(b, sid); Util.U32(b, ack);
            SendTo(peer, T_ACK, b.ToArray());
        }
        void SendRst(int peer, uint sid) { var b = new List<byte>(4); Util.U32(b, sid); SendTo(peer, T_RST, b.ToArray()); }

        // Under L: a piece of a stream from peer p.
        void Data(Peer p, byte[] pl, long now)
        {
            if (pl.Length < 13) return;
            uint sid = Util.R32(pl, 0), off = Util.R32(pl, 4);
            bool fin = pl[8] != 0;
            int sp = Util.R16(pl, 9), dp = Util.R16(pl, 11);
            var d = new byte[pl.Length - 13];
            Buffer.BlockCopy(pl, 13, d, 0, d.Length);
            Stream st;
            if (!streams.TryGetValue(sid, out st))
            {
                KeyValuePair<uint, long> c;
                if (closed.TryGetValue(sid, out c)) { SendAck(p.Slot, sid, c.Key); return; }   // a late copy after a clean close
                if ((sid >> 24) != (uint)p.Slot || self == null) { SendRst(p.Slot, sid); return; }   // only the opener opens
                var sock = new Socket(AddressFamily.InterNetwork, SocketType.Stream, ProtocolType.Tcp);
                try
                {
                    sock.Bind(new IPEndPoint(VAddr(p.Slot), 0));
                    sock.Connect(new IPEndPoint(self, dp));
                }
                catch (Exception e)
                {
                    sock.Close();
                    Util.Log("TCP from slot {0} to this game's port {1} refused: {2}", p.Slot, dp, e.Message);
                    SendRst(p.Slot, sid);
                    return;
                }
                st = new Stream { Sid = sid, Peer = p.Slot, Sock = sock, SrcPort = sp, DstPort = dp, LastProgress = now };
                streams[sid] = st;
                Util.Log("TCP from slot {0} to port {1}: stream {2:X8}", p.Slot, dp, sid);
                StartReader(st);
            }
            if (st.Peer != p.Slot) return;
            var g = new Seg { Off = off, Data = d, Fin = fin };
            if (off == st.RecvNext) Deliver(st, g);
            else if (off > st.RecvNext && !st.Ooo.ContainsKey(off) && st.OooBytes < 2 * WINDOW) { st.Ooo[off] = g; st.OooBytes += d.Length; }
            while (!st.Closed && st.Ooo.Count > 0)
            {
                var first = default(KeyValuePair<uint, Seg>);
                foreach (var kv in st.Ooo) { first = kv; break; }
                if (first.Key > st.RecvNext) break;
                if (first.Key == st.RecvNext && !Deliver(st, first.Value)) break;   // the game is behind: keep it for later
                st.Ooo.Remove(first.Key);
                st.OooBytes -= first.Value.Data.Length;
            }
            SendAck(p.Slot, sid, st.RecvNext);
            if (!st.Closed && st.FinRecv && st.FinSent && st.Unacked.Count == 0) Finish(st);
        }

        // Under L. A game that reads slowly: past 1 MB waiting for it, pieces aren't taken (the sender sends them again).
        bool Deliver(Stream st, Seg g)
        {
            if (st.ToGameBytes > 1 << 20) return false;
            if (g.Data.Length > 0) { st.ToGame.Enqueue(g.Data); st.ToGameBytes += g.Data.Length; }
            st.RecvNext = g.End;
            if (g.Fin && !st.FinRecv) { st.FinRecv = true; st.ShutdownAfter = true; }
            Monitor.PulseAll(L);
            return true;
        }

        void Writer(Stream st)
        {
            while (true)
            {
                byte[] d = null;
                bool shut = false;
                lock (L)
                {
                    while (!st.Closed && st.ToGame.Count == 0 && !st.ShutdownAfter) Monitor.Wait(L, 500);
                    if (st.ToGame.Count > 0) { d = st.ToGame.Dequeue(); st.ToGameBytes -= d.Length; }
                    else if (st.ShutdownAfter) { shut = true; st.ShutdownAfter = false; }
                    else if (st.Closed) { try { st.Sock.Close(); } catch { } return; }
                }
                try
                {
                    if (d != null) st.Sock.Send(d);
                    if (shut) st.Sock.Shutdown(SocketShutdown.Send);
                }
                catch { lock (L) Abort(st, true); return; }
            }
        }

        // Under L.
        void Ack(Peer p, byte[] pl, long now)
        {
            if (pl.Length < 8) return;
            Stream st;
            if (!streams.TryGetValue(Util.R32(pl, 0), out st) || st.Peer != p.Slot) return;
            uint ack = Util.R32(pl, 4);
            int before = st.Unacked.Count;
            st.Unacked.RemoveAll(g => g.End <= ack);   // an ack exists only once the stream is open there, so it covers the opening empty piece too
            if (st.Unacked.Count != before)
            {
                st.LastProgress = now;
                int f = 0;
                foreach (var g in st.Unacked) f += g.Data.Length;
                st.InFlight = f;
                Monitor.PulseAll(L);
            }
            if (st.FinRecv && st.FinSent && st.Unacked.Count == 0) Finish(st);
        }

        // Under L.
        void Retransmit(long now)
        {
            foreach (var st in new List<Stream>(streams.Values))
            {
                if (st.Unacked.Count == 0) { st.LastProgress = now; continue; }
                if (now - st.LastProgress > STREAM_GIVE_UP_MS)
                {
                    Util.Log("stream {0:X8} to slot {1}: nothing got through for 30 s, closing it", st.Sid, st.Peer);
                    Abort(st, true);
                    continue;
                }
                Peer p;
                double rtt = peers.TryGetValue(st.Peer, out p) && p.Rtt >= 0 ? p.Rtt : 300;
                int budget = 32;   // per stream and tick (about 700 KB/s): a long queue goes out paced, not in one burst
                foreach (var g in st.Unacked)
                {
                    long rto = Math.Min(2000, (long)Math.Max(100, Math.Min(800, 2 * rtt + 50)) << Math.Max(0, Math.Min(g.Tries - 1, 3)));
                    if (now - g.SentAt >= rto) { SendSeg(st, g); if (--budget == 0) break; }
                }
            }
            var old = new List<uint>();
            foreach (var kv in closed) if (now > kv.Value.Value) old.Add(kv.Key);
            foreach (uint sid in old) closed.Remove(sid);
        }

        // Under L: both ends are done; keep answering late copies for a while. The writer thread closes the
        // socket once the game has everything.
        void Finish(Stream st)
        {
            st.Closed = true;
            streams.Remove(st.Sid);
            closed[st.Sid] = new KeyValuePair<uint, long>(st.RecvNext, Util.Ms + 15000);
            Monitor.PulseAll(L);
        }

        // Under L.
        void Abort(Stream st, bool tellPeer)
        {
            if (st.Closed) return;
            st.Closed = true;
            try { st.Sock.Close(); } catch { }
            streams.Remove(st.Sid);
            if (tellPeer) SendRst(st.Peer, st.Sid);
            Monitor.PulseAll(L);
        }

        // ---- Self test ---------------------------------------------------------------------------------------------
        public static int SelfTest()
        {
            int fails = 0;
            Action<bool, string> check = (ok, what) => { if (!ok) { fails++; Console.WriteLine("FAIL " + what); } };
            var key = new byte[32];
            new Random(5).NextBytes(key);
            var c = new Crypt(key);
            var payload = Encoding.ASCII.GetBytes("hello from slot 3, a bit longer than one AES block");
            byte[] f = c.Make(T_UDP, 3, 7, 123456789UL, payload);
            check(c.Verify(f, f.Length), "a frame verifies");
            check(Encoding.ASCII.GetString(c.Open(f, f.Length)) == Encoding.ASCII.GetString(payload), "a frame opens to its payload");
            check(Encoding.ASCII.GetString(f, 16, payload.Length) != Encoding.ASCII.GetString(payload), "the payload is not sent in the clear");
            f[7] = 1;
            check(c.Verify(f, f.Length), "the relay hop byte is outside the tag");
            f[20] ^= 1;
            check(!c.Verify(f, f.Length), "a changed byte fails");
            f[20] ^= 1; f[5] = 4;
            check(!c.Verify(f, f.Length), "a changed sender fails");
            check(!new Crypt(new byte[32]).Verify(c.Make(T_PING, 1, 2, 1, null), 32), "another party's key fails");
            var p = new Peer();
            check(p.Accept(100) && p.Accept(102) && p.Accept(101), "in-order and late frames are taken");
            check(!p.Accept(101) && !p.Accept(100), "copies are refused");
            check(p.Accept(500) && !p.Accept(400) && p.Accept(499), "the replay window moves");
            var tx = new byte[12];
            for (int i = 0; i < 12; i++) tx[i] = (byte)(i + 1);
            var r = new byte[32];
            r[0] = 0x01; r[1] = 0x01; r[3] = 12; r[4] = 0x21; r[5] = 0x12; r[6] = 0xA4; r[7] = 0x42;
            Buffer.BlockCopy(tx, 0, r, 8, 12);
            r[20] = 0x00; r[21] = 0x20; r[23] = 8; r[25] = 0x01;
            int port = 40000 ^ 0x2112; r[26] = (byte)(port >> 8); r[27] = (byte)port;
            byte[] ip = { 203, 0, 113, 5 }, mask = { 0x21, 0x12, 0xA4, 0x42 };
            for (int i = 0; i < 4; i++) r[28 + i] = (byte)(ip[i] ^ mask[i]);
            var me = ParseStun(r, r.Length, tx);
            check(me != null && me.ToString() == "203.0.113.5:40000", "STUN XOR-MAPPED-ADDRESS");
            tx[0] ^= 1;
            check(ParseStun(r, r.Length, tx) == null, "a STUN answer to another request is ignored");
            Console.WriteLine(fails == 0 ? "selftest ok" : fails + " selftest failure(s)");
            return fails == 0 ? 0 : 1;
        }
    }

    static class Http
    {
        public static Dictionary<string, object> Post(string url, Dictionary<string, object> body, out int status)
        {
            var req = (HttpWebRequest)WebRequest.Create(url);
            req.Method = "POST";
            req.ContentType = "application/json";
            req.UserAgent = "GT5Link";
            req.Timeout = 10000;
            req.ReadWriteTimeout = 10000;
            byte[] b = Encoding.UTF8.GetBytes(new JavaScriptSerializer().Serialize(body));
            using (var s = req.GetRequestStream()) s.Write(b, 0, b.Length);
            HttpWebResponse r;
            try { r = (HttpWebResponse)req.GetResponse(); }
            catch (WebException e)
            {
                r = e.Response as HttpWebResponse;
                if (r == null) throw;
            }
            using (r)
            {
                status = (int)r.StatusCode;
                using (var sr = new StreamReader(r.GetResponseStream(), Encoding.UTF8))
                {
                    try { return new JavaScriptSerializer().DeserializeObject(sr.ReadToEnd()) as Dictionary<string, object>; }
                    catch { return null; }
                }
            }
        }
    }

    sealed class Options
    {
        public string Lobby = "https://gt5-lobby.lack-age-im.workers.dev"; public bool LobbyGiven;
        public string Host, Join, Name = "", Game = "", Region = "", Password = "", Note = "";
        public int Slots = 8, Port;
        public bool Resume, NoStun, SelfTest;
        public string Session, Status, Subnet = "127.77.0", Bind = "0.0.0.0", LocalIp, DropFile, QuitFile, Log;
        public Dictionary<int, int> TestDelay = new Dictionary<int, int>();   // tunnel port -> ms, tests only

        public static Options Parse(string[] a)
        {
            var o = new Options();
            for (int i = 0; i < a.Length; i++)
            {
                string k = a[i];
                Func<string> v = () => { if (i + 1 >= a.Length) throw new ArgumentException(k + " needs a value"); return a[++i]; };
                switch (k)
                {
                    case "--lobby": o.Lobby = v().TrimEnd('/'); o.LobbyGiven = true; break;
                    case "--host": o.Host = v(); break;
                    case "--join": o.Join = v().ToUpperInvariant(); break;
                    case "--resume": o.Resume = true; break;
                    case "--name": o.Name = v(); break;
                    case "--game": o.Game = v(); break;
                    case "--region": o.Region = v(); break;
                    case "--slots": o.Slots = int.Parse(v()); break;
                    case "--password": o.Password = v(); break;
                    case "--note": o.Note = v(); break;
                    case "--session": o.Session = v(); break;
                    case "--status": o.Status = v(); break;
                    case "--subnet": o.Subnet = v(); break;
                    case "--bind": o.Bind = v(); break;
                    case "--port": o.Port = int.Parse(v()); break;
                    case "--no-stun": o.NoStun = true; break;
                    case "--local-ip": o.LocalIp = v(); break;
                    case "--drop-file": o.DropFile = v(); break;
                    case "--quit-file": o.QuitFile = v(); break;
                    case "--log": o.Log = v(); break;
                    case "--test-delay":
                        foreach (string pair in v().Split(','))
                        {
                            string[] pm = pair.Split(':');
                            o.TestDelay[int.Parse(pm[0])] = int.Parse(pm[1]);
                        }
                        break;
                    case "--selftest": o.SelfTest = true; break;
                    default: throw new ArgumentException("unknown option " + k);
                }
            }
            string dir = AppDomain.CurrentDomain.BaseDirectory;
            if (o.Session == null) o.Session = Path.Combine(dir, "link_session.json");
            if (o.Status == null) o.Status = Path.Combine(dir, "link_status.json");
            if (o.QuitFile == null) o.QuitFile = Path.ChangeExtension(o.Session, ".quit");
            if (!o.SelfTest && !o.Resume && o.Host == null && o.Join == null) throw new ArgumentException("--host, --join or --resume is needed");
            if (!o.SelfTest && !o.Resume && o.Name == "") throw new ArgumentException("--name is needed");
            return o;
        }
    }

    static class Program
    {
        static int Main(string[] args)
        {
            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;   // TLS 1.2
            Options o;
            try { o = Options.Parse(args); }
            catch (Exception e) { Console.WriteLine(e.Message); return 64; }
            if (o.SelfTest) return Link.SelfTest();
            if (o.Log != null) Util.OpenLog(o.Log);
            Util.Log("GT5Link {0}", string.Join(" ", args).Replace(o.Password.Length > 0 ? o.Password : "\u0001", "***"));
            var link = new Link(o);
            try { return link.Run(); }
            catch (Exception e) { Util.Log("stopped: {0}", e); link.Failed(e.Message); Util.Flush(); return 1; }
        }
    }
}
