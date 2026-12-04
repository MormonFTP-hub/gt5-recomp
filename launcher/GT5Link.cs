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
// A new key after a kick: this link says in its check-ins that it takes a new party key ("rekey": 1). When the host
// takes a member out and every remaining member's link said so, the lobby makes a new key and lists the old one as
// key_prev for about 30 s. Meanwhile frames under either key are taken (pass-through ones too); pings go under both
// to a member not yet heard under the new key, and everything else under the old one until it is. A frame from a
// member that matches neither key makes this link check in at once (that member may have the new key already).
// Released links (v0.1.160-0.1.162) read the key only when they join or resume: a party with one of them in it keeps
// its key, and they never see a frame under another key.
//
// Disconnects: every peer is pinged 4 times a second. When a path goes quiet the link punches again on both known
// addresses, asks STUN for its own public address again (posted to the lobby at once when it changes) and meanwhile
// sends through another member that still reaches both. When no member can (two players whose routers can't be
// punched through), the frames go through the lobby relay after about 8 s: a WebSocket to the lobby that forwards
// them, still encrypted, to the other member; a direct path that starts working later takes over again. A member
// nothing reaches for about 30 s shows as "unreachable" with a plain sentence (it keeps trying). The game's
// addresses never change, so its sockets only see some loss; TCP data waits in the stream buffers (up to 30 s) and
// carries on where it stopped. The party (code, token, slot) is kept in a session file: --resume after a crash or
// restart gets the same slot back.
//
//   GT5Link.exe --host "Party name" --name Jess --game "EU 2.11 + MM" [--slots 8] [--password x] [--note text]
//               [--private]
//   GT5Link.exe --join CODE --name Jess [--game ...] [--password x]
//   GT5Link.exe --resume
//   common: [--lobby URL] [--session file] [--status file] [--subnet 127.77.0] [--bind 0.0.0.0] [--port 0]
//           [--no-stun] [--local-ip a.b.c.d] [--drop-file file] [--quit-file file] [--kick-file file] [--log file]
//           [--hide-name] [--no-relay]
//   GT5Link.exe --selftest
// --private: the party is left out of public lists (joined by code). --hide-name: this player shows as "Hidden
// driver" in public lists. --no-relay: never use the lobby relay. Test only: GT5_LINK_NO_DIRECT=1 in the
// environment blocks every direct path, so only the lobby relay is left.
// Lines for the launcher start with "@" (@code, @slot, @address, @peers, @gone). "quit" on its input, or the quit
// file appearing (default: the session file's name with .quit), leaves the party and stops it. The status file's
// "state" is starting, running, stopped, gone, or refused / unreachable / error with a plain "error" sentence.
// A "gone" status also has "reason": kicked (the host took this player out), removed (the lobby's owner did),
// closed (the party closed), expired (this player's place was given up after 2 minutes away) or "" (not known).
// The host kicks a member by writing its slot number to the kick file (default: the session file's name with
// .kick); the answer shows in the status as "kick" {n, slot, name, ok, error}. The lobby relay's "reason" when it
// is refused: flood (paused 10 minutes for this player), party / address (that share is used up for the UTC day),
// day (everyone's limit), busy (no reason given), member, windows. The status's "key" {changes, old_ms}: how often
// the party key changed since this link started, and how long the old one is still taken (0: not at all).
using System;
using System.Collections.Generic;
using System.IO;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Net.WebSockets;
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
        // Lobby relay: used when neither a direct path nor a member works for a while.
        public bool Lobby, OnRelay;   // we send through the lobby relay / the lobby says this peer is on it
        public long LastLobbyRecv = -100000, LastLobbyPing, DownSince = Util.Ms, LastUp = Util.Ms;
        public string Route = "none", Error = "";
        // After a key change: this member may still have only the old key (not heard under the new one yet).
        public bool OldKey;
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
        // The party key (hex, to see a change) and, for a while after a change, the old one (accepted until prevUntil).
        string keyHex; Crypt cryptPrev; string keyPrevHex; long prevUntil; int keyChanges; long lastBadKey = -100000, lastBadKeyLog = -100000;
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
        string visibility = "public";
        // Lobby relay (under L): one WebSocket to the lobby, frames for each member batched for about one game frame.
        const int RELAY_BATCH = 8192, RELAY_MAX = 32 * 1024 - 3, RELAY_QUEUE_MAX = 1 << 20;
        const long RELAY_AFTER_MS = 8000, UNREACHABLE_MS = 30000, RELAY_KEEP_MS = 60000;
        ClientWebSocket relayWs;
        string relayState = "off", relayError = "";
        bool relayWanted; long relayLastNeeded = -100000, relayRetryAt;
        readonly Dictionary<int, List<byte[]>> relayOut = new Dictionary<int, List<byte[]>>();
        int relayOutBytes; long relayFirstAt, relaySentMsgs, relaySentFrames, relayLastFlush = -100000;
        const int RELAY_COALESCE_MS = 2;
        readonly AutoResetEvent relayKick = new AutoResetEvent(false);
        // Why the relay is refused (relayState "refused") and until when (UTC; MinValue: not known).
        string relayReason = ""; DateTime relayUntil = DateTime.MinValue;
        // Why this player is out of the party (the lobby's 404 "reason", or the 4004 close of the relay connection).
        string goneReason = "", goneHint = "";
        // Slots the lobby no longer lists (a member that left or was kicked): their frames are ignored until the lobby
        // lists that slot again, so a link that lingers can't come back as a "new" member.
        readonly Dictionary<int, long> departed = new Dictionary<int, long>();
        long departedBeat = -100000;
        // The host's kick: the last answer, for the launcher.
        Dictionary<string, object> kickResult; int kickN;

        public Link(Options opts) { o = opts; }
        IPAddress VAddr(int s) { return IPAddress.Parse(o.Subnet + "." + s); }

        // ---- Start, lobby -------------------------------------------------------------------------------------------
        public int Run()
        {
            try { if (File.Exists(o.QuitFile)) File.Delete(o.QuitFile); } catch { }   // a stale one from an earlier run
            try { if (File.Exists(o.KickFile)) File.Delete(o.KickFile); } catch { }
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
            new Thread(RelayThread) { IsBackground = true, Name = "relay" }.Start();
            new Thread(InputThread) { IsBackground = true, Name = "input" }.Start();
            if (o.NoDirect) Util.Log("test: GT5_LINK_NO_DIRECT is set, so no direct path is used");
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
                    if (sess.ContainsKey("hide_name") && sess["hide_name"] is bool && (bool)sess["hide_name"]) o.HideName = true;
                    if (sess.ContainsKey("no_relay") && sess["no_relay"] is bool && (bool)sess["no_relay"]) o.NoRelay = true;
                    r = Http.Post(o.Lobby + "/api/beat", BeatBody(), out status);
                    if (status == 404)
                    {
                        goneReason = OutReason(r);
                        Util.Out("@gone");
                        Util.Log("that party is gone for this player: {0}", GoneText());
                        try { File.Delete(o.Session); } catch { }
                        WriteStatus(new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
                            { "time", DateTime.UtcNow.ToString("o") }, { "state", "gone" }, { "reason", goneReason }, { "error", GoneText() }, { "code", code ?? "" } }));
                        exitCode = 3;
                        return false;
                    }
                    if (status == 200) Util.Log("back in party {0}", code);
                }
                else if (o.Host != null)
                {
                    var b = new Dictionary<string, object> { { "name", o.Host }, { "host", o.Name }, { "game", o.Game }, { "region", o.Region },
                                                             { "slots", o.Slots }, { "password", o.Password }, { "note", o.Note },
                                                             { "visibility", o.Private ? "private" : "public" }, { "show_name", !o.HideName },
                                                             { "rekey", 1 } };
                    AddEndpoints(b);
                    r = Http.Post(o.Lobby + "/api/host", b, out status);
                }
                else
                {
                    var b = new Dictionary<string, object> { { "code", o.Join }, { "name", o.Name }, { "game", o.Game }, { "password", o.Password },
                                                             { "show_name", !o.HideName }, { "rekey", 1 } };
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
                byte[] key = KeyOf(r, "key");
                if (key == null) { Util.Log("the lobby gave no party key"); Ended("refused", "The party list answered without a party key."); exitCode = 2; return false; }
                Apply(r);   // takes the key (and the old one, if the key changed a moment ago)
            }
            var js2 = new JavaScriptSerializer();
            File.WriteAllText(o.Session, js2.Serialize(new Dictionary<string, object> { { "lobby", o.Lobby }, { "code", code }, { "token", token }, { "slot", slot },
                                                                                        { "hide_name", o.HideName }, { "no_relay", o.NoRelay } }));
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
            var b = new Dictionary<string, object> { { "code", code }, { "token", token }, { "show_name", !o.HideName }, { "rekey", 1 } };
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

        // A 32-byte key in hex from a lobby answer, or null.
        static byte[] KeyOf(Dictionary<string, object> r, string name)
        {
            try
            {
                byte[] k = Util.Hex(r != null && r.ContainsKey(name) ? r[name] as string : null);
                return k != null && k.Length == 32 ? k : null;
            }
            catch (FormatException) { return null; }
        }
        bool PrevKeyOn(long now) { return cryptPrev != null && now < prevUntil; }

        // Under L: the party key from a lobby answer (join, resume, every check-in, the host's kick). A new one means a
        // member was taken out: the members known now may still have only the old one, which the lobby lists as
        // key_prev for a while (key_prev_ms); it is taken that long and used for them until they are heard under the
        // new one.
        void SetKeys(Dictionary<string, object> r)
        {
            byte[] k = KeyOf(r, "key");
            if (k == null) return;
            string hex = ((string)r["key"]).ToLowerInvariant();
            long now = Util.Ms;
            if (hex != keyHex)
            {
                bool change = crypt != null;
                crypt = new Crypt(k);
                keyHex = hex;
                if (change)
                {
                    keyChanges++;
                    foreach (var p in peers.Values) p.OldKey = true;
                    Util.Log("the party key changed (a member was taken out of the party)");
                }
            }
            byte[] kp = KeyOf(r, "key_prev");
            long left = 0;
            try { if (r.ContainsKey("key_prev_ms")) left = Convert.ToInt64(r["key_prev_ms"]); } catch { }
            if (kp != null && left > 0)
            {
                string phex = ((string)r["key_prev"]).ToLowerInvariant();
                if (phex != keyHex)
                {
                    prevUntil = now + Math.Min(left, 120000);
                    if (phex != keyPrevHex || cryptPrev == null)
                    {
                        if (phex != keyPrevHex) Util.Log("the old party key is still taken for {0:0} s", left / 1000.0);
                        cryptPrev = new Crypt(kp); keyPrevHex = phex;
                    }
                }
            }
            else if (cryptPrev != null) prevUntil = Math.Min(prevUntil, now);   // the lobby no longer lists it: dropped at the next tick
        }

        // Under L: the party and its members from a lobby answer.
        void Apply(Dictionary<string, object> r)
        {
            SetKeys(r);
            var party = r.ContainsKey("party") ? r["party"] as Dictionary<string, object> : null;
            if (party != null && party.ContainsKey("name")) partyName = (string)party["name"];
            // Why the lobby relay is closed to this player now (lobby since 4 Dec): the plain reason while it is refused.
            var rb = r.ContainsKey("relay_block") ? r["relay_block"] as Dictionary<string, object> : null;
            if (rb != null && relayState == "refused")
            {
                string why = rb.ContainsKey("reason") ? Convert.ToString(rb["reason"]) : "";
                if (why == "day" || why == "flood" || why == "party" || why == "address")
                {
                    long ms = 0;
                    try { ms = Convert.ToInt64(rb["until"]); } catch { }
                    if (why != relayReason) Util.Log("lobby relay: the lobby says {0}", RelayText(why));
                    relayReason = why; relayError = RelayText(why);
                    if (ms > 0) relayUntil = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc).AddMilliseconds(ms);
                }
            }
            if (r.ContainsKey("visibility") && r["visibility"] is string) visibility = (string)r["visibility"];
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
                departed.Remove(s);
                Peer p;
                if (!peers.TryGetValue(s, out p)) { p = new Peer { Slot = s, OldKey = PrevKeyOn(now) }; peers[s] = p; Util.Log("slot {0} joined", s); }
                p.Name = m.ContainsKey("name") ? (string)m["name"] : "";
                p.OnRelay = m.ContainsKey("relay") && m["relay"] is bool && (bool)m["relay"];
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
                departed[s] = now;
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
                    lock (L) { lobbyState = "gone"; goneReason = OutReason(r); }
                    gone = true;
                    Util.Out("@gone");
                    Util.Log("the party is gone for this player: {0}", GoneText());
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
            RelayClose("leaving");
            string json;
            lock (L) { json = StatusJson(gone ? "gone" : "stopped"); foreach (var st in new List<Stream>(streams.Values)) Abort(st, true); }
            WriteStatus(json, true);
            done.Set();
        }

        public void Failed(string why) { Ended("error", why); }

        // Status for a start that didn't get into the party: state refused / unreachable / gone, and a plain reason.
        void Ended(string state, string error)
        {
            WriteStatus(new JavaScriptSerializer().Serialize(new Dictionary<string, object> {
                { "time", DateTime.UtcNow.ToString("o") }, { "state", state }, { "error", error }, { "code", code ?? o.Join ?? "" } }));
        }

        // Why the lobby says this player is out (its 404's "reason"; an older lobby gives none: then what the relay's
        // 4004 close said, if it came first).
        string OutReason(Dictionary<string, object> r)
        {
            string why = r != null && r.ContainsKey("reason") ? Convert.ToString(r["reason"]) : "";
            if (why == "") why = goneHint;
            return why == "kicked" || why == "removed" || why == "closed" || why == "expired" ? why : "";
        }
        string GoneText()
        {
            switch (goneReason)
            {
                case "kicked": return "The host removed you from the party.";
                case "removed": return "You were removed from the party.";
                case "closed": return "This party was closed.";
                case "expired": return "Your place in the party was given up after 2 minutes without contact.";
                default: return "The party is gone: it was closed, or this player's place in it was given up.";
            }
        }
        // The lobby relay's refusals, in plain words: what happens and when it works again.
        static string RelayText(string why)
        {
            switch (why)
            {
                case "flood": return "Too much was sent through the lobby relay at once, so it is paused for this player for 10 minutes. Direct connections still work.";
                case "party": return "This party has used its share of the lobby relay for today. It works again at 00:00 UTC. Direct connections still work.";
                case "address": return "This internet connection has used its share of the lobby relay for today. It works again at 00:00 UTC. Direct connections still work.";
                case "day": return "The lobby relay has reached today's limit. It works again at 00:00 UTC. Direct connections still work.";
                case "member": return "The lobby relay doesn't know this party member.";
                case "windows": return "The lobby relay needs Windows 8 or newer.";
                default: return "The lobby relay isn't available right now. The link tries again by itself.";
            }
        }
        static string RelayShort(string why)
        {
            switch (why)
            {
                case "flood": return "the lobby relay is paused for this player for 10 minutes";
                case "party": return "this party has used its lobby relay share for today";
                case "address": return "this internet connection has used its lobby relay share for today";
                case "day": return "the lobby relay has reached today's limit";
                case "windows": return "the lobby relay needs Windows 8 or newer";
                default: return "the lobby relay isn't available right now";
            }
        }
        static DateTime NextUtcMidnight() { return DateTime.UtcNow.Date.AddDays(1); }

        // The host's kick (the launcher writes the member's slot to the kick file): on its own thread, like a check-in.
        void Kick(int target)
        {
            string name; bool host; int n;
            lock (L) { name = NameOf(target); host = hostSlot == slot && slot != 0; n = ++kickN; }
            var res = new Dictionary<string, object> { { "n", n }, { "slot", target }, { "name", name }, { "ok", false }, { "error", "" } };
            if (!host) res["error"] = "Only the host can kick a player.";
            else if (target == slot) res["error"] = "The host can't kick itself: leave the party instead.";
            else
            {
                try
                {
                    int status;
                    var r = Http.Post(o.Lobby + "/api/kick", new Dictionary<string, object> { { "code", code }, { "token", token }, { "slot", target } }, out status);
                    if (status == 200 && r != null)
                    {
                        res["ok"] = true;
                        lock (L) Apply(r);
                        Util.Log("kicked slot {0} ({1}) from the party", target, name);
                    }
                    else
                    {
                        res["error"] = r != null && r.ContainsKey("error") ? Convert.ToString(r["error"]) : "HTTP " + status;
                        Util.Log("couldn't kick slot {0} ({1}): {2}", target, name, res["error"]);
                    }
                }
                catch (Exception e) { res["error"] = "The party list can't be reached right now."; Util.Log("couldn't kick slot {0}: {1}", target, e.Message); }
            }
            lock (L) kickResult = res;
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
            if (to == null || Util.Ms < dropUntil || o.NoDirect) return;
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
                if (Util.Ms < dropUntil || o.NoDirect) continue;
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

        // Under L. lobbySrc: the slot the lobby relay says it came from (0 for the tunnel socket).
        void Frame(byte[] buf, int n, IPEndPoint from, int lobbySrc = 0)
        {
            if (crypt == null || !Crypt.Looks(buf, n)) return;
            long now = Util.Ms;
            // The party key, or for a while after a key change the old one (k: the one it was made with).
            Crypt k = crypt;
            if (!crypt.Verify(buf, n))
            {
                if (PrevKeyOn(now) && cryptPrev.Verify(buf, n)) k = cryptPrev;
                else { BadKey(buf[5], now); return; }
            }
            byte type = buf[4]; int src = buf[5], dst = buf[6]; bool relayed = buf[7] != 0 || lobbySrc != 0;
            if (src == slot || src < 1 || src > MAX_SLOT) return;
            if (lobbySrc != 0 && (src != lobbySrc || dst != slot)) return;
            Peer p;
            if (!peers.TryGetValue(src, out p))
            {
                if (departed.ContainsKey(src))
                {   // the lobby took that slot out: ignored until the lobby lists it again (a new member who got the slot
                    // shows up at the next check-in, asked for here at most every 2 s)
                    if (now - departedBeat >= 2000) { departedBeat = now; beatNow.Set(); }
                    return;
                }
                p = new Peer { Slot = src, OldKey = k != crypt }; peers[src] = p; beatNow.Set();   // a check-in now fills in the name
            }
            if (k == crypt) p.OldKey = false;   // it has the new key: everything to it goes under that one now
            if (dst != slot)
            {   // pass it on: a member that can't reach dst directly sends through us. Its number is not checked
                // here (dst does that), so it only counts as heard from the address we know; it never moves it.
                if (!relayed && p.Active != null && p.Active.Equals(from)) p.LastRecv = now;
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
            // Only a new frame moves the member's address: a copy sent again from elsewhere can't redirect them.
            if (!relayed) { if (p.Active == null || !p.Active.Equals(from)) p.Active = from; p.LastRecv = now; }
            if (lobbySrc != 0) { p.LastLobbyRecv = now; if (!o.NoRelay) p.Lobby = true; }   // answer the same way
            else if (relayed) p.LastRelayRecv = now;
            byte[] pl = k.Open(buf, n);
            switch (type)
            {
                case T_PING:
                    if (pl.Length >= 12) p.Bitmap = Util.R32(pl, 8);
                    {
                        var b = new List<byte>(12);
                        Util.U64(b, Util.R64(pl, 0));
                        Util.U32(b, MyBitmap(now));
                        byte[] f = k.Make(T_PONG, slot, src, ++seq, b.ToArray());   // under the key the ping came with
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

        // Under L: a frame that looks like ours but matches neither key. From a member we know, it most likely means
        // the key changed and that member heard it first: check in now (at most every 3 s) to get the new one.
        void BadKey(int src, long now)
        {
            if (!peers.ContainsKey(src) || now - lastBadKey < 3000) return;
            lastBadKey = now;
            beatNow.Set();
            if (now - lastBadKeyLog >= 60000) { lastBadKeyLog = now; Util.Log("a frame from slot {0} doesn't match the party key: checking in with the lobby", src); }
        }
        // Under L: the key for what goes to peer p: the old one while p may have only that (for a while after a change).
        Crypt CryptFor(Peer p, long now) { return p.OldKey && PrevKeyOn(now) ? cryptPrev : crypt; }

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
            else if (p.Lobby) RelayQueue(p.Slot, f);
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
            long now = Util.Ms;
            Send(p, CryptFor(p, now).Make(type, slot, dst, ++seq, payload), now);
        }

        // ---- Health: punching, pings, state ------------------------------------------------------------------------
        void TickThread()
        {
            long lastStatus = 0, lastLocal = Util.Ms, lastDrop = 0, lastAdvice = 0, lastTick = Util.Ms;
            while (!stopping)
            {
                Thread.Sleep(50);
                long now = Util.Ms;
                long paused = now - lastTick - 50;
                lastTick = now;
                if (paused > 1000)
                {   // the whole PC stood still (sleep, a freeze): that time doesn't count as trying, or every member
                    // would flash "unreachable" on the first tick after it
                    lock (L)
                    {
                        foreach (var p in peers.Values)
                        {
                            p.LastRecv += paused; p.LastRelayRecv += paused; p.LastLobbyRecv += paused; p.LastUp += paused;
                            if (p.DownSince >= 0) p.DownSince += paused;
                        }
                        foreach (var st in streams.Values) st.LastProgress += paused;
                    }
                    Util.Log("this PC paused for {0:0.0} s: the members' timers carry on from where they were", paused / 1000.0);
                }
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
                    try
                    {
                        if (File.Exists(o.KickFile))
                        {   // the launcher's Kick: the member's slot number
                            string t = File.ReadAllText(o.KickFile).Trim();
                            File.Delete(o.KickFile);
                            int target;
                            if (int.TryParse(t, out target) && target >= 1 && target <= MAX_SLOT)
                                new Thread(() => Kick(target)) { IsBackground = true, Name = "kick" }.Start();
                        }
                    }
                    catch { }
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
                    if (cryptPrev != null && now >= prevUntil)
                    {
                        cryptPrev = null;
                        foreach (var p in peers.Values) p.OldKey = false;
                        Util.Log("the old party key is no longer taken");
                    }
                    uint mine = MyBitmap(now);
                    bool wantRelay = false;
                    foreach (var p in peers.Values)
                    {
                        bool direct = p.Direct(now);
                        bool member = !direct && now - p.LastRelayRecv < 1500;
                        if (direct || member) p.DownSince = -1;
                        else if (p.DownSince < 0) p.DownSince = now;
                        long down = p.DownSince < 0 ? 0 : now - p.DownSince;
                        if (!direct)
                        {
                            if (now - p.LastPunch >= (down > UNREACHABLE_MS ? 1000 : 200))
                            {
                                p.LastPunch = now;
                                var tried = new List<IPEndPoint>();
                                foreach (var ep in new[] { p.Pub, p.Loc, p.Active })
                                    if (ep != null && !tried.Contains(ep)) { tried.Add(ep); foreach (var f in Pings(p, mine, now)) RawSend(f, ep); }
                            }
                            var r = RelayFor(p, now);
                            if (r != null && now - p.LastRelayPing >= 250) { p.LastRelayPing = now; foreach (var f in Pings(p, mine, now)) RawSend(f, r.Active); }
                        }
                        else if (now - p.LastPing >= 250) { p.LastPing = now; foreach (var f in Pings(p, mine, now)) RawSend(f, p.Active); }
                        // The lobby relay: for a peer that no direct path or member has reached for a while (sooner when
                        // that peer is already on the relay, at once when it already reaches us that way).
                        p.Lobby = !o.NoRelay && !direct && !member &&
                                  (down >= RELAY_AFTER_MS || (p.OnRelay && down >= 2000) || now - p.LastLobbyRecv < 3000);
                        if (p.Lobby)
                        {
                            wantRelay = true;
                            if (relayState == "on" && now - p.LastLobbyPing >= 1000) { p.LastLobbyPing = now; foreach (var f in Pings(p, mine, now)) RelayQueue(p.Slot, f); }
                        }
                        bool lobby = !direct && !member && now - p.LastLobbyRecv < 3000;
                        string route = direct ? "direct" : member ? "member" : lobby ? "lobby" : "none";
                        string state = direct ? "direct" : member || lobby ? "relayed" : p.Ever ? "reconnecting" : "connecting";
                        if (route != "none") p.LastUp = now;
                        else if (now - p.LastUp >= UNREACHABLE_MS) state = "unreachable";
                        if (member) { var r = RelayFor(p, now); p.Via = r == null ? 0 : r.Slot; }
                        else if (lobby) p.Via = 0;
                        p.Error = state == "unreachable" ? Unreachable(p) : "";
                        if (state != p.State || route != p.Route)
                        {
                            Util.Log("slot {0} ({1}): {2}{3}", p.Slot, p.Name, state,
                                     state == "direct" ? " at " + Util.Str(p.Active) : route == "member" ? " through slot " + p.Via
                                     : route == "lobby" ? " through the lobby relay" : state == "unreachable" ? " (" + p.Error + ")" : "");
                            if ((state == "direct" || state == "relayed") && p.State != "direct" && p.State != "relayed")
                                foreach (var st in streams.Values)   // back: resend what waited at once, not at the end of a long back-off
                                    if (st.Peer == p.Slot) foreach (var g in st.Unacked) { g.SentAt = 0; g.Tries = 1; }
                            p.State = state;
                            p.Route = route;
                            if (state == "direct" || state == "relayed") p.Ever = true;
                        }
                        if (state == "reconnecting" || ((state == "connecting" || state == "unreachable") && down < 60000)) anyDown = true;
                    }
                    if (wantRelay) relayLastNeeded = now;
                    relayWanted = wantRelay;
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

        // Under L: a ping for peer p; for a while after a key change, to a peer not yet heard under the new key, one under
        // each key (the one it answers tells which key it has).
        List<byte[]> Pings(Peer p, uint mine, long now)
        {
            var b = new List<byte>(12);
            Util.U64(b, (ulong)Util.Ms);
            Util.U32(b, mine);
            byte[] pl = b.ToArray();
            var fs = new List<byte[]>(2) { crypt.Make(T_PING, slot, p.Slot, ++seq, pl) };
            if (p.OldKey && PrevKeyOn(now)) fs.Add(cryptPrev.Make(T_PING, slot, p.Slot, ++seq, pl));
            return fs;
        }

        // Under L: the status as text; written to the file after L is let go (a slow disk must not hold up pings).
        string StatusJson(string over)
        {
            var members = new List<object>();
            members.Add(new Dictionary<string, object> { { "slot", slot }, { "name", NameOf(slot) }, { "state", "you" }, { "host", slot == hostSlot } });
            foreach (var p in peers.Values)
                members.Add(new Dictionary<string, object> { { "slot", p.Slot }, { "name", p.Name }, { "state", p.State }, { "host", p.Slot == hostSlot },
                                                             { "rtt_ms", p.Rtt < 0 ? -1 : (int)Math.Round(p.Rtt) },
                                                             { "via", p.State == "relayed" ? p.Via : p.State == "direct" ? p.SmartVia : 0 },
                                                             { "route", p.Route }, { "route_text", RouteText(p) }, { "error", p.Error } });
            members.Sort((a, b) => ((int)((Dictionary<string, object>)a)["slot"]).CompareTo((int)((Dictionary<string, object>)b)["slot"]));
            var st = new Dictionary<string, object> { { "time", DateTime.UtcNow.ToString("o") }, { "state", over ?? "running" }, { "code", code },
                                                      { "party", partyName }, { "slot", slot }, { "address", self == null ? "" : self.ToString() },
                                                      { "lobby", lobbyState }, { "streams", streams.Count }, { "members", members }, { "advice", advice },
                                                      { "api", 2 }, { "visibility", visibility }, { "show_name", !o.HideName },
                                                      { "relay", new Dictionary<string, object> { { "state", relayState }, { "error", relayError },
                                                                                                  { "sent_msgs", relaySentMsgs }, { "sent_frames", relaySentFrames },
                                                                                                  { "reason", relayState == "refused" ? relayReason : "" },
                                                                                                  { "until", relayState == "refused" && relayUntil != DateTime.MinValue ? relayUntil.ToString("o") : "" } } },
                                                      { "can_kick", slot != 0 && slot == hostSlot }, { "kick", kickResult },
                                                      { "key", new Dictionary<string, object> { { "changes", keyChanges },
                                                                                                { "old_ms", PrevKeyOn(Util.Ms) ? prevUntil - Util.Ms : 0 } } } };
            if (over == "gone") { st["reason"] = goneReason; st["error"] = GoneText(); }
            return new JavaScriptSerializer().Serialize(st);
        }
        string RouteText(Peer p)
        {
            if (p.State == "direct") return p.SmartVia != 0 ? "through " + NameOf(p.SmartVia) : "direct";
            if (p.Route == "member") return "through " + NameOf(p.Via);
            if (p.Route == "lobby") return "through the lobby relay";
            return p.State == "unreachable" ? "can't be reached" : p.State;
        }
        // Under L: why peer p can't be reached, in one plain sentence.
        string Unreachable(Peer p)
        {
            string n = p.Name != "" ? p.Name : "slot " + p.Slot;
            string why = o.NoRelay ? "the lobby relay is turned off on this PC"
                       : relayState == "refused" ? RelayShort(relayReason)
                       : relayState == "on" && !p.OnRelay ? n + " isn't on the lobby relay"
                       : relayState == "on" ? "nothing has come through the lobby relay"
                       : "the lobby relay can't be reached right now";
            return "Can't reach " + n + " yet: no direct path, and " + why + ". Still trying.";
        }

        // ---- Lobby relay -------------------------------------------------------------------------------------------
        // Under L: a frame for member dst through the lobby relay. Frames of a burst go in one WebSocket message (the
        // lobby's free plan counts incoming messages); a lone frame is not held back.
        void RelayQueue(int dst, byte[] f)
        {
            if (relayWs == null || relayState != "on" || f.Length > RELAY_MAX || relayOutBytes + f.Length > RELAY_QUEUE_MAX) return;
            List<byte[]> q;
            if (!relayOut.TryGetValue(dst, out q)) { q = new List<byte[]>(); relayOut[dst] = q; }
            if (relayOutBytes == 0) relayFirstAt = Util.Ms;
            q.Add(f);
            relayOutBytes += f.Length + 2;
            relayKick.Set();   // a lone frame goes at once; the relay thread holds it back only inside a burst
        }

        // Under L: what waits, as messages [dst][u16 length][frame]... of up to 8 KB (a bigger frame goes alone).
        List<byte[]> RelayTake()
        {
            var msgs = new List<byte[]>();
            foreach (var kv in relayOut)
            {
                var cur = new List<byte>(RELAY_BATCH);
                foreach (var f in kv.Value)
                {
                    if (cur.Count > 1 && cur.Count + 2 + f.Length > RELAY_BATCH) { msgs.Add(cur.ToArray()); cur = new List<byte>(RELAY_BATCH); }
                    if (cur.Count == 0) cur.Add((byte)kv.Key);
                    Util.U16(cur, f.Length);
                    cur.AddRange(f);
                    relaySentFrames++;
                }
                if (cur.Count > 1) msgs.Add(cur.ToArray());
            }
            relayOut.Clear();
            relayOutBytes = 0;
            return msgs;
        }

        [System.Runtime.InteropServices.DllImport("winmm.dll")] static extern uint timeBeginPeriod(uint ms);
        [System.Runtime.InteropServices.DllImport("winmm.dll")] static extern uint timeEndPeriod(uint ms);

        // Connects when a peer needs the relay, sends, and closes a minute after nobody needs it. A frame goes out at
        // once when nothing was sent in the last 2 ms; inside a burst the frames for the next 2 ms (up to 8 KB) go
        // together. While the relay is on, Windows' timer runs at 1 ms so that wait is 2 ms, not 15.6.
        void RelayThread()
        {
            int backoff = 2000;
            bool fineTimer = false;
            while (!stopping)
            {
                bool on; int wait;
                lock (L)
                {
                    on = relayState == "on";
                    wait = !on ? 200 : relayOutBytes == 0 ? 100 : (int)Math.Max(0, relayLastFlush + RELAY_COALESCE_MS - Util.Ms);
                }
                if (on != fineTimer) { try { if (on) timeBeginPeriod(1); else timeEndPeriod(1); } catch { } fineTimer = on; }
                if (wait > 0) relayKick.WaitOne(wait);
                if (stopping) break;
                long now = Util.Ms;
                bool want, busy; long retryAt; ClientWebSocket c; List<byte[]> msgs = null;
                lock (L)
                {
                    want = relayWanted; busy = relayWs != null; retryAt = relayRetryAt;
                    c = relayState == "on" ? relayWs : null;
                    if (c != null && relayOutBytes > 0 && (now - relayLastFlush >= RELAY_COALESCE_MS || relayOutBytes >= RELAY_BATCH))
                    {
                        msgs = RelayTake();
                        relayLastFlush = now;
                    }
                }
                if (c == null)
                {
                    if (want && !busy && !o.NoRelay && now >= retryAt)
                    {
                        if (RelayConnect()) backoff = 2000;
                        else { lock (L) relayRetryAt = Math.Max(relayRetryAt, Util.Ms + backoff); backoff = Math.Min(backoff * 2, 30000); }
                    }
                    continue;
                }
                if (!want && now - relayLastNeeded > RELAY_KEEP_MS) { RelayClose("not needed any more"); continue; }
                if (msgs == null) continue;
                try
                {
                    foreach (var m in msgs)
                        if (!c.SendAsync(new ArraySegment<byte>(m), WebSocketMessageType.Binary, true, CancellationToken.None).Wait(10000))
                            throw new TimeoutException("sending took more than 10 s");
                    lock (L) relaySentMsgs += msgs.Count;
                }
                catch (Exception e) { RelayLost(c, "the connection to the lobby relay was lost (" + Msg(e) + ")", 0); }
            }
            RelayClose("leaving");
        }

        bool RelayConnect()
        {
            string url = o.Lobby.Replace("https://", "wss://").Replace("http://", "ws://") + "/api/relay";
            string before;
            lock (L) { before = relayState == "refused" ? relayReason : ""; relayState = "connecting"; }
            ClientWebSocket c = null;
            try
            {
                c = new ClientWebSocket();
                c.Options.SetRequestHeader("X-Party-Code", code);
                c.Options.SetRequestHeader("X-Party-Token", token);
                c.Options.KeepAliveInterval = TimeSpan.FromSeconds(30);
                if (!c.ConnectAsync(new Uri(url), CancellationToken.None).Wait(10000)) throw new TimeoutException("no answer in 10 s");
            }
            catch (Exception e)
            {
                if (c != null) try { c.Abort(); c.Dispose(); } catch { }
                string m = Msg(e);
                var sm = System.Text.RegularExpressions.Regex.Match(m, "[('](\\d{3})[)']");
                int status = sm.Success ? int.Parse(sm.Groups[1].Value) : 0;
                bool old = e is PlatformNotSupportedException || e.InnerException is PlatformNotSupportedException;
                // A 503 doesn't say which limit (a WebSocket refusal has no readable body): the reason the lobby gave
                // before (a 4003/4005 close) stays, else the next check-in's relay_block fills it in (asked for at once).
                string why;
                lock (L)
                {
                    string reason = status == 503 ? (before == "flood" || before == "party" || before == "address" || before == "day" ? before : "busy")
                                  : status == 404 ? "member" : old ? "windows" : "";
                    why = reason == "" ? "The lobby relay can't be reached right now." : RelayText(reason);
                    relayState = status == 503 || status == 404 || old ? "refused" : "off";
                    relayReason = relayState == "refused" ? reason : "";
                    relayError = why;
                    if (status == 503) relayRetryAt = Util.Ms + 600000;
                    if (old) relayRetryAt = long.MaxValue;
                }
                if (status == 503 || status == 404) beatNow.Set();   // 404: maybe kicked; the check-in says
                Util.Log("lobby relay: {0} ({1})", why, m);
                return false;
            }
            lock (L) { relayWs = c; relayState = "on"; relayError = ""; relayReason = ""; relayUntil = DateTime.MinValue; relayOut.Clear(); relayOutBytes = 0; }
            Util.Log("lobby relay: connected");
            new Thread(() => RelayReceive(c)) { IsBackground = true, Name = "relay in" }.Start();
            return true;
        }

        void RelayReceive(ClientWebSocket c)
        {
            var buf = new byte[65536];
            var msg = new MemoryStream();
            string why = "the lobby relay closed the connection", desc = "";
            int closeCode = 0;
            try
            {
                while (!stopping)
                {
                    var r = c.ReceiveAsync(new ArraySegment<byte>(buf), CancellationToken.None).Result;
                    if (r.MessageType == WebSocketMessageType.Close)
                    {
                        closeCode = r.CloseStatus.HasValue ? (int)r.CloseStatus.Value : 0;
                        desc = r.CloseStatusDescription ?? "";
                        if (desc != "") why = "the lobby relay closed the connection: " + desc;
                        break;
                    }
                    if (msg.Length + r.Count <= 65536) msg.Write(buf, 0, r.Count);
                    if (!r.EndOfMessage) continue;
                    byte[] m = msg.ToArray();
                    msg.SetLength(0);
                    if (r.MessageType != WebSocketMessageType.Binary || m.Length < 3) continue;
                    int src = m[0];
                    lock (L)
                    {
                        for (int at = 1; at + 2 <= m.Length; )
                        {
                            int len = Util.R16(m, at); at += 2;
                            if (len < 32 || at + len > m.Length) break;
                            var f = new byte[len];
                            Buffer.BlockCopy(m, at, f, 0, len);
                            at += len;
                            try { Frame(f, len, null, src); } catch (Exception e) { Util.Log("bad relayed frame from slot {0}: {1}", src, e.Message); }
                        }
                    }
                }
            }
            catch (Exception e) { why = "the connection to the lobby relay was lost (" + Msg(e) + ")"; }
            RelayLost(c, why, closeCode, desc);
        }

        // 4003: a daily share is used up (the text says whose); 4005: this player sent far too much, no relay for 10
        // minutes; 4004: this player is out of the party (the lobby's check-in answer says why, asked for at once).
        void RelayLost(ClientWebSocket c, string why, int closeCode, string desc = "")
        {
            bool mine;
            lock (L)
            {
                mine = relayWs == c;
                if (mine)
                {
                    relayWs = null; relayOut.Clear(); relayOutBytes = 0;
                    if (closeCode == 4003 || closeCode == 4005)
                    {
                        relayState = "refused";
                        relayReason = closeCode == 4005 ? "flood" : desc.StartsWith("This party") ? "party" : desc.StartsWith("This address") ? "address" : "day";
                        relayError = RelayText(relayReason);
                        relayUntil = closeCode == 4005 ? DateTime.UtcNow.AddMinutes(10) : NextUtcMidnight();
                        relayRetryAt = Util.Ms + (closeCode == 4005 ? 605000 : 600000);
                    }
                    else { relayState = "off"; relayError = ""; relayReason = ""; relayRetryAt = Util.Ms + 1000; }
                    if (closeCode == 4004)
                    {
                        var hm = System.Text.RegularExpressions.Regex.Match(desc, "\\((kicked|removed|closed|expired)\\)");
                        if (hm.Success) goneHint = hm.Groups[1].Value;
                        relayRetryAt = Util.Ms + 5000;
                    }
                }
            }
            try { c.Abort(); c.Dispose(); } catch { }
            if (mine && (closeCode == 4004 || closeCode == 4005 || closeCode == 4003)) beatNow.Set();
            if (mine && !stopping) Util.Log("lobby relay: {0}", why);
        }

        void RelayClose(string why)
        {
            ClientWebSocket c;
            lock (L) { c = relayWs; relayWs = null; relayState = "off"; relayError = ""; relayOut.Clear(); relayOutBytes = 0; }
            if (c == null) return;
            try { c.CloseOutputAsync(WebSocketCloseStatus.NormalClosure, why, CancellationToken.None).Wait(2000); } catch { }
            try { c.Abort(); c.Dispose(); } catch { }
            Util.Log("lobby relay: closed ({0})", why);
        }

        static string Msg(Exception e)
        {
            var parts = new List<string>();
            for (; e != null && parts.Count < 4; e = e.InnerException) if (!(e is AggregateException)) parts.Add(e.Message);
            return parts.Count == 0 ? "unknown" : string.Join(" / ", parts.ToArray());
        }
        // One writer at a time (they share the .tmp name), and nothing after the final "gone"/"stopped" status: a tick
        // that was already under way could otherwise delete the final file or write an older state over it.
        readonly object statusLock = new object();
        bool statusFinal;
        void WriteStatus(string json) { WriteStatus(json, false); }
        void WriteStatus(string json, bool final)
        {
            if (json == null) return;
            lock (statusLock)
            {
                if (statusFinal) return;
                if (final) statusFinal = true;
                // The final one is tried a few times: a reader (the launcher) holding the file open for a moment makes
                // the delete fail, and nothing comes after it. A periodic one is simply written again next tick.
                for (int tries = final ? 10 : 1; tries > 0; tries--)
                {
                    try
                    {
                        string tmp = o.Status + ".tmp";
                        File.WriteAllText(tmp, json);
                        if (File.Exists(o.Status)) File.Delete(o.Status);
                        File.Move(tmp, o.Status);
                        return;
                    }
                    catch { if (tries > 1) Thread.Sleep(20); }
                }
            }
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
                    // repeated every 3 s (every 10 s through the lobby relay, where each message counts)
                    if (!changed && now - p.LastPortsSent < (p.Route == "lobby" ? 10000 : 3000)) continue;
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
        public bool Resume, NoStun, SelfTest, Private, HideName, NoRelay;
        public bool NoDirect = Environment.GetEnvironmentVariable("GT5_LINK_NO_DIRECT") == "1";   // tests: the lobby relay only
        public string Session, Status, Subnet = "127.77.0", Bind = "0.0.0.0", LocalIp, DropFile, QuitFile, KickFile, Log;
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
                    case "--kick-file": o.KickFile = v(); break;
                    case "--log": o.Log = v(); break;
                    case "--private": o.Private = true; break;
                    case "--hide-name": o.HideName = true; break;
                    case "--no-relay": o.NoRelay = true; break;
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
            if (o.KickFile == null) o.KickFile = Path.ChangeExtension(o.Session, ".kick");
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
            // Small writes go out at once (the lobby relay's WebSocket rides on these connections), and a check-in
            // doesn't wait a round trip for "100 Continue".
            ServicePointManager.UseNagleAlgorithm = false;
            ServicePointManager.Expect100Continue = false;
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
