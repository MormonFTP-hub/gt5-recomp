// Ranked races (league\src\worker.js is the service): who this player is, what is on today, the way into the room of a race, and the result.
//   Who: a key made on this PC when the player signs up (GT5\league\me.key). Every call that changes something is signed with it; there is no
//   account, no password and no address. Whoever has the file is the driver.
//   The way in: from the player's word on (Go) this asks the service every few seconds what to do: open a room (a party that is in no list),
//   join one, or wait. The settings of the race go to GT5\league\race.txt, and the game starts (src\gt5_league.cpp takes it from there).
//   The result: the game writes GT5\league\out\*.json; it is signed and sent from here, again and again until the service has it.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Net;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Threading;

namespace Gt5Launcher
{
    class League
    {
        // The service's address. Empty: there is none yet, and the pages of the races aren't there. (GT5_LEAGUE_SERVER: another one, for tests.)
        const string Home = "";
        readonly Hub A;
        public event Action Changed = delegate { };
        public Dictionary<string, object> Day, Me, Room;        // /api/day, /api/me, and the last answer of the waiting room
        public bool Lost;                                       // the service didn't answer
        public string At = "";                                  // the race this PC is waiting for, or driving in
        public string Note = "";                                // why it stopped
        public Action Start; public Func<bool> Up;              // the game (a stand-in in league\test\launcher)
        public event Action<string, string> Result = delegate { };      // a result came in: the race and its room
        readonly Dictionary<string, object> canned;             // (pictures: answers from a file)
        DispatcherTimer timer; long offset; bool clock;         // the service's time less this PC's
        ECDsaCng key; string pub;

        public League(Hub a)
        {
            A = a; Start = delegate { A.Game.Play(); }; Up = delegate { return A.Game.Up; }; string f = Environment.GetEnvironmentVariable("GT5_LEAGUE_ANSWERS");
            if (A.Look && !string.IsNullOrEmpty(f)) try { canned = Read(File.ReadAllText(f)); Day = Js.Sub(canned, "/api/day"); Me = Js.Sub(canned, "/api/me"); } catch { }
        }
        static string Server { get { string s = Environment.GetEnvironmentVariable("GT5_LEAGUE_SERVER"); return (string.IsNullOrEmpty(s) ? Home : s).TrimEnd('/'); } }
        public bool On { get { return canned != null || (!A.Look && Server != ""); } }
        string Dir { get { return Path.Combine(A.P.Gt5, "league"); } }
        string File1(string n) { return Path.Combine(Dir, n); }
        static Dictionary<string, object> Read(string s) { return new JavaScriptSerializer { MaxJsonLength = 1 << 24 }.DeserializeObject(s) as Dictionary<string, object>; }
        static string Json(object o) { return new JavaScriptSerializer { MaxJsonLength = 1 << 24 }.Serialize(o); }
        public static long Long(Dictionary<string, object> d, string k) { object o; if (d == null || !d.TryGetValue(k, out o) || o == null) return 0; try { return Convert.ToInt64(o, CultureInfo.InvariantCulture); } catch { return 0; } }
        public static double Num(Dictionary<string, object> d, string k) { object o; if (d == null || !d.TryGetValue(k, out o) || o == null) return 0; try { return Convert.ToDouble(o, CultureInfo.InvariantCulture); } catch { return 0; } }

        // -- time --
        static readonly DateTime Zero = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc);
        static long Here() { return (long)(DateTime.UtcNow - Zero).TotalMilliseconds; }
        public long Now { get { return canned != null ? Long(Room ?? canned, "now") : Here() + offset; } }
        public DateTime Local(long ms) { return Zero.AddMilliseconds(ms - (canned != null ? 0 : offset)).ToLocalTime(); }

        // -- who --
        public bool Known { get { return key != null || canned != null || File.Exists(File1("me.key")); } }
        public bool Named { get { return Js.Sub(Me, "me") != null; } }
        // make: the player signs up. Nothing else ever makes a driver.
        void Key(bool make)
        {
            if (key != null) return;
            string f = File1("me.key"); CngKey k = null;
            if (File.Exists(f))
            {
                string s = File.ReadAllText(f).Trim();
                try { k = CngKey.Import(Convert.FromBase64String(s), CngKeyBlobFormat.EccPrivateBlob); }
                catch (Exception e)
                {
                    if (!(e is FormatException || e is CryptographicException || e is ArgumentException)) throw;
                    // Damaged. Kept beside, and said: whoever has another copy can put it back.
                    int n = 1; string to = f + ".bad"; while (File.Exists(to)) to = f + ".bad" + ++n; File.Move(f, to);
                    ProblemReport.Log(A.P, "league: me.key can't be read (" + e.GetType().Name + "), kept as " + Path.GetFileName(to)); A.Later(delegate { Me = null; A.Say(T.Get("lg.badkey")); Changed(); });
                }
            }
            if (k == null && make)
            {
                k = CngKey.Create(CngAlgorithm.ECDsaP256, null, new CngKeyCreationParameters { ExportPolicy = CngExportPolicies.AllowPlaintextExport });
                Directory.CreateDirectory(Dir); File.WriteAllText(f + ".new", Convert.ToBase64String(k.Export(CngKeyBlobFormat.EccPrivateBlob))); File.Move(f + ".new", f);
            }
            if (k == null) return;
            byte[] b = k.Export(CngKeyBlobFormat.EccPublicBlob); var xy = new byte[64]; Array.Copy(b, 8, xy, 0, 64);          // ("ECS1", 32, x, y)
            pub = Convert.ToBase64String(xy); key = new ECDsaCng(k) { HashAlgorithm = CngAlgorithm.Sha256 };
        }
        static string Hex(byte[] b) { var s = new StringBuilder(b.Length * 2); foreach (byte x in b) s.Append(x.ToString("x2", CultureInfo.InvariantCulture)); return s.ToString(); }

        // -- calls --
        class Reply { public int Status; public Dictionary<string, object> D = new Dictionary<string, object>(); public byte[] Raw; }
        Reply Exec(string method, string path, byte[] body, bool sign, IDictionary<string, string> more)
        {
            for (int n = 0; ; n++)
            {
                var a = Once(method, path, body, sign, more);
                if (n == 0 && a.Status == 401 && ModTools.Str(a.D, "error") == "clock") continue;       // this PC's clock is off: its answer said by how much
                return a;
            }
        }
        Reply Once(string method, string path, byte[] body, bool sign, IDictionary<string, string> more)
        {
            var a = new Reply();
            try
            {
                ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;                // TLS 1.2
                var rq = (HttpWebRequest)WebRequest.Create(Server + path); rq.Method = method; rq.Timeout = rq.ReadWriteTimeout = 15000; rq.UserAgent = "GT5Launcher";
                if (more != null) foreach (var h in more) rq.Headers[h.Key] = h.Value;
                if (sign)
                {
                    byte[] sig, sum; string t = (Here() + offset).ToString(CultureInfo.InvariantCulture);
                    using (var sha = SHA256.Create()) sum = sha.ComputeHash(body ?? new byte[0]);
                    lock (key) sig = key.SignData(Encoding.UTF8.GetBytes("gt5-league 1\n" + method + "\n" + path + "\n" + t + "\n" + Hex(sum)));
                    rq.Headers["x-gt5-key"] = pub; rq.Headers["x-gt5-time"] = t; rq.Headers["x-gt5-sign"] = Convert.ToBase64String(sig);
                }
                if (method == "POST") { rq.ContentType = "application/json"; rq.ContentLength = body.Length; using (var s = rq.GetRequestStream()) s.Write(body, 0, body.Length); }
                long from = Here(); HttpWebResponse r;
                try { r = (HttpWebResponse)rq.GetResponse(); }
                catch (WebException e) { r = e.Response as HttpWebResponse; if (r == null) throw; }   // 4xx and 5xx still say why
                using (r)
                {
                    var m = new MemoryStream(); using (var s = r.GetResponseStream()) s.CopyTo(m);
                    a.Status = (int)r.StatusCode; a.Raw = m.ToArray();
                    if ((r.ContentType ?? "").IndexOf("json", StringComparison.OrdinalIgnoreCase) >= 0) a.D = Read(Encoding.UTF8.GetString(a.Raw)) ?? a.D;
                }
                long said = Long(a.D, "now"), took = Here() - from;
                if (said > 0 && took < 8000) { long o = said - from - took / 2; if (!clock || Math.Abs(o - offset) > 1500) { offset = o; clock = true; } }
            }
            catch { a.Status = 0; }
            return a;
        }
        // done on the window's thread: the status (0: not reached) and the answer.
        void Call(string method, string path, byte[] body, bool sign, IDictionary<string, string> more, Action<Reply> done, bool make = false)
        {
            if (A.Look) { var r = new Reply(); var d = Js.Sub(canned, path); if (d != null) { r.Status = 200; r.D = d; } done(r); return; }
            ThreadPool.QueueUserWorkItem(delegate
            {
                Reply r;
                try { if (sign) lock (this) Key(make); r = Exec(method, path, body, sign && key != null, more); } catch { r = new Reply(); }
                A.Later(delegate { done(r); });
            });
        }
        public void Get(string path, Action<int, Dictionary<string, object>> done) { Call("GET", path, null, Known, null, delegate (Reply r) { done(r.Status, r.D); }); }
        public void Post(string path, Dictionary<string, object> body, Action<int, Dictionary<string, object>> done)
        {
            if (path != "/api/me" && path != "/api/wait" && path != "/api/lap/check") kept.Clear(); Call("POST", path, Encoding.UTF8.GetBytes(Json(body ?? new Dictionary<string, object>())), true, null, delegate (Reply r) { done(r.Status, r.D); }, path == "/api/me" && ModTools.Str(body, "name") != "");
        }
        // Lists and clubs: the same answer for a minute, however often its page is drawn; asked anew once this player has changed something.
        readonly Dictionary<string, KeyValuePair<DateTime, Dictionary<string, object>>> kept = new Dictionary<string, KeyValuePair<DateTime, Dictionary<string, object>>>();
        public void Look(string path, Action<int, Dictionary<string, object>> done)
        {
            KeyValuePair<DateTime, Dictionary<string, object>> k; if (kept.TryGetValue(path, out k) && (DateTime.UtcNow - k.Key).TotalSeconds < 60) { done(200, k.Value); return; }
            Get(path, delegate (int s, Dictionary<string, object> d) { if (s == 200) { if (kept.Count > 60) kept.Clear(); kept[path] = new KeyValuePair<DateTime, Dictionary<string, object>>(DateTime.UtcNow, d); } done(s, d); });
        }
        // The same with the line about what went wrong already said.
        public void Do(string path, Dictionary<string, object> body, Action<Dictionary<string, object>> ok) { Post(path, body, delegate (int s, Dictionary<string, object> d) { if (s == 200) ok(d); else A.Say(Why(s, d)); }); }
        public static string Why(int status, Dictionary<string, object> d)
        {
            string e = ModTools.Str(d, "error"); if (status == 0) return T.Get("lg.offline");
            switch (e)
            {
                case "slow": case "newbies": return T.Get("lg.e.slow");
                case "badname": case "badtag": case "ban": case "closed": case "many": case "club": case "clubs": case "code": case "full": case "taken": case "changed": case "asks": case "late": case "ghost": case "rest": return T.Get("lg.e." + e);
                case "name": return T.Get(status == 400 ? "lg.e.badname" : "e.oops");
                case "track": case "car": return T.Get("lg.e.ghost");
                case "body": case "time": return T.Get("lg.e.body");
            }
            return T.Get("e.oops");
        }

        // -- the day and the driver --
        bool asking, anew; DateTime asked = DateTime.MinValue, askedMe = DateTime.MinValue; public bool Watched;
        public void Ask(bool now)
        {
            if (!On || A.Look) return; if (asking) { anew |= now; return; }
            if (!now && (DateTime.UtcNow - asked).TotalSeconds < 60) return;
            asking = true; asked = DateTime.UtcNow;
            if (Day == null) try { if (File.Exists(File1("day.json"))) Day = Read(File.ReadAllText(File1("day.json"))); } catch { }       // the last one seen, until the new one is there
            Get("/api/day", delegate (int s, Dictionary<string, object> d)
            {
                asking = false; Lost = s != 200;
                if (s == 200) { Day = d; try { Directory.CreateDirectory(Dir); File.WriteAllText(File1("day.json"), Json(d)); } catch { } }
                Changed(); if (anew) { anew = false; Ask(true); }
            });
            if (Known) AskMe();
        }
        public void AskMe() { askedMe = DateTime.UtcNow; Post("/api/me", new Dictionary<string, object>(), delegate (int s, Dictionary<string, object> d) { if (s == 200) { Me = d; Changed(); } }); }
        public List<Dictionary<string, object>> Races
        {
            get
            {
                var l = new List<Dictionary<string, object>>(); long now = Now;
                foreach (var r in ModTools.Rows(Day, "races")) if (Long(r, "at") > now) l.Add(r);
                foreach (var r in ModTools.Rows(Me, "clubraces")) if (Long(r, "at") > now && Long(r, "at") < now + 36 * 3600000L) l.Add(r);
                l.Sort(delegate (Dictionary<string, object> a, Dictionary<string, object> b) { return Long(a, "at").CompareTo(Long(b, "at")); });
                return l;
            }
        }
        public bool Entered(string race) { return Js.Strings(Me, "entered").Contains(race); }
        // How many of them this player can meet: only the same version of the game comes together.
        public int In(Dictionary<string, object> race) { var of = Js.Sub(race, "of"); string region, mine = A.Party.Game(out region); return of == null || of.Count == 0 || mine == "" ? Js.Int(race, "in", 0) : Js.Int(of, mine, 0); }

        // Where the player lives, by the clock: people near each other come into one room when there are enough.
        static string Part()
        {
            try
            {
                var z = TimeZoneInfo.Local; string id = z.Id; double h = z.BaseUtcOffset.TotalHours;
                foreach (string s in new[] { "South America", "SA ", "Argentina", "Bahia", "Venezuela", "Montevideo", "Paraguay", "Tocantins", "Magallanes" }) if (id.IndexOf(s, StringComparison.Ordinal) >= 0) return "SA";
                foreach (string s in new[] { "Africa", "Egypt", "Morocco", "Libya", "Sudan", "Namibia", "Sao Tome" }) if (id.IndexOf(s, StringComparison.Ordinal) >= 0) return "AF";
                foreach (string s in new[] { "AUS", "Australia", "New Zealand", "Tasmania", "Fiji", "Tonga", "Samoa", "West Pacific", "Central Pacific", "Norfolk", "Lord Howe" }) if (id.IndexOf(s, StringComparison.Ordinal) >= 0) return "OC";
                return h < -2.5 ? "NA" : h < 4.75 ? "EU" : "AS";
            }
            catch { return "EU"; }
        }
        // The driver, made or brought up to date with the name and the choice whether to show it. then: once the service knows them.
        public void Sign(Action then)
        {
            string name = A.S.Get("PS3_USER_NAME").Trim(); var m = Js.Sub(Me, "me");
            var b = new Dictionary<string, object> { { "name", name }, { "region", Part() }, { "hidden", A.Party.Hidden ? 1 : 0 } };
            if (m != null && (ModTools.Str(m, "name") == name || A.Party.Hidden) && (Js.Int(m, "hidden", 0) == 1) == A.Party.Hidden) { then(); return; }
            Do("/api/me", b, delegate (Dictionary<string, object> d) { Me = d; then(); Changed(); });
        }
        // Everything about the driver, here as well: nothing of it may go out later and nothing makes a new one.
        public void Forget(Action then)
        {
            Do("/api/forget", null, delegate
            {
                Stop(); lock (this) key = null; Me = null; called.Clear(); kept.Clear(); wrote = "";
                foreach (string n in new[] { "me.key", "now.txt", "race.txt", "laps.txt", "day.json", "send.gt5ghost" }) try { File.Delete(File1(n)); } catch { }
                try { foreach (string f in Directory.GetFiles(Dir, "ghost*.gt5ghost")) File.Delete(f); } catch { }
                foreach (string n in new[] { "out", "sent" }) try { if (Directory.Exists(File1(n))) Directory.Delete(File1(n), true); } catch { }
                then(); Changed();
            });
        }

        public void Enter(string race, Action<string> then)
        {
            string region, game = A.Party.Game(out region);
            Sign(delegate
            {
                Do("/api/enter", new Dictionary<string, object> { { "race", race }, { "host", 1 }, { "game", game } }, delegate (Dictionary<string, object> d)
                {
                    var r = Js.Sub(d, "race"); string id = ModTools.Str(r, "id");
                    Ask(true); Run();
                    if (then != null) then(id);
                });
            });
        }
        public void Leave(string race) { Do("/api/leave", new Dictionary<string, object> { { "race", race } }, delegate { Ask(true); }); if (At == race) Stop(); }

        // -- into the room --
        // The player is there and wants to drive: from here on everything goes by itself.
        public void Go(string race)
        {
            if (At == race || A.Look) return;
            At = race; Room = null; Note = ""; next = DateTime.MinValue; lost = said = tried = ""; begun = false; rooms = 0; ours = "";
            try { Directory.CreateDirectory(Dir); File.WriteAllText(File1("now.txt"), race); } catch { }
            Run(); Changed();
        }
        // Out again: the party of the race as well. The game goes on for whoever plays.
        public void Stop()
        {
            if (At == "") return;
            At = ""; Room = null; try { File.Delete(File1("now.txt")); File.Delete(File1("race.txt")); } catch { }
            if (ours != "" && A.Party.In) A.Party.Leave(); ours = ""; Changed();
        }
        DateTime next; bool waiting, begun; int rooms; string lost = "", said = "", tried = "", ours = "", wrote = "";
        string Phase { get { return ModTools.Str(Room, "phase"); } }
        // What there is to do, for the page: see PageRaces.Steps.
        public bool Host { get { return Phase == "host" || Phase == "hosting"; } }
        public bool Joined { get { return ours != "" && A.Party.Ready || canned != null; } }
        // When a race is over for certain: the service waits for nothing any more.
        static long Until(Dictionary<string, object> r) { long u = Long(r, "until"); return u > 0 ? u : Long(r, "at") + 2 * 3600000L; }
        void Step()
        {
            var race = Js.Sub(Room, "race"); if (race != null && Now > Until(race) + 60000) { Stop(); return; }         // no result came: the game was closed, or nobody finished
            var P = A.Party; string phase = Phase, party = ModTools.Str(Room, "party"), pass = ModTools.Str(Room, "pass");
            if (phase == "host" || phase == "hosting")
            {
                // A room that broke down is opened again, three times at the most; then the others say so and somebody else gets it.
                if (!P.In && rooms < 3 && (ours != "host" || P.Error != "" || phase == "hosting")) { rooms++; ours = "host"; P.Create("League", 16, pass, "", false, false); }
                else if (P.Ready && ours == "host" && P.Code != "" && P.Code != party && said != P.Code) { said = P.Code; next = DateTime.MinValue; }        // the others may come
            }
            else if (phase == "join")
            {
                if (P.In && P.Ready && P.Code != party) { P.Leave(); tried = ""; }
                else if (!P.In && tried != party) { tried = party; ours = party; P.Join(party, pass); }
                else if (!P.In && P.Error != "" && lost != party) { lost = party; next = DateTime.MinValue; }           // it isn't there: the service gives the room to somebody else
            }
            if (Joined && (phase == "hosting" || phase == "join") && P.Ready)
            {
                Write();
                if (!begun) { begun = true; if (!Up()) Start(); else wants = true; }
                // The game ran on without the party: once it is closed it starts again in it.
                if (wants && !Up()) { wants = false; Start(); }
            }
            if (waiting || DateTime.UtcNow < next) return;
            var b = new Dictionary<string, object> { { "race", At } }; if (said != "" && said != party && Host) b["party"] = said; if (lost != "") b["lost"] = lost;
            if (Joined && Up()) b["in"] = 1;                                                      // in the room and in the game: this player drives
            waiting = true; string at = At;
            Post("/api/wait", b, delegate (int s, Dictionary<string, object> d)
            {
                waiting = false; if (At != at) return;
                if (s == 200)
                {
                    if (ModTools.Str(d, "phase") != "join" || ModTools.Str(d, "party") != lost) lost = "";
                    if (ModTools.Str(d, "phase") == "host" && !Host) { tried = said = ""; rooms = 0; if (P.In && ours != "") P.Leave(); ours = ""; }
                    Room = d; next = DateTime.UtcNow.AddSeconds(Math.Max(3, Js.Int(d, "again", 10)));
                    if (ModTools.Str(d, "phase") == "over") { if (Joined || begun) next = DateTime.MaxValue; else { Note = T.Get("lg.w.over"); Stop(); } }
                }
                else if (s == 409 || s == 403 || s == 404) { Note = Why(s, d); Stop(); }
                else next = DateTime.UtcNow.AddSeconds(s == 429 ? 30 : 10);
                Lost = s == 0; Changed();
            });
        }
        bool wants;
        // The running game knows nothing of this party: it has to start again.
        public bool Restart { get { return wants || (Joined && A.Party.Apart); } }
        // The race for the game (gt5_league.h: read_race).
        void Write()
        {
            var r = Js.Sub(Room, "race"); if (r == null) return; var seats = new List<string>();
            foreach (var x in ModTools.Rows(Room, "drivers")) if (Js.Int(x, "seat", 0) > 0) seats.Add(Js.Int(x, "seat", 0).ToString(CultureInfo.InvariantCulture));
            var lines = new[] { "race=" + ModTools.Str(r, "id"), "k=" + ModTools.Str(Room, "k"), "seat=" + Js.Int(Room, "seat", 0), "seats=" + string.Join(",", seats.ToArray()), "host=" + (Host ? 1 : 0),
                "track=" + ModTools.Str(r, "track"), "laps=" + Js.Int(r, "laps", 5), "pp=" + Js.Int(r, "pp", 450), "tyre=" + Js.Int(r, "tyre", 3), "start=" + ModTools.Str(r, "start"), "damage=" + Js.Int(r, "damage", 0),
                "at=" + Long(r, "at"), "until=" + Until(r), "clock=" + offset, "hint=" + T.Get(Host ? "lg.g.host" : "lg.g.join"), "done=" + T.Get("lg.g.done"), "" };
            string t = string.Join("\n", Array.ConvertAll(lines, delegate (string x) { return x.Replace("\r", " ").Replace("\n", " "); }));       // one line each, whatever the service says
            if (t == wrote && File.Exists(File1("race.txt"))) return;
            try { Directory.CreateDirectory(Dir); File.WriteAllText(File1("race.txt.new"), t, new UTF8Encoding(false)); if (MoveFileEx(File1("race.txt.new"), File1("race.txt"), 1)) wrote = t; } catch { }       // in one go: the game may look at any moment
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern bool MoveFileEx(string from, string to, int flags);

        // -- once a second while there is something to do --
        public void Begin()
        {
            if (A.Look || !On) return;
            try { if (File.Exists(File1("now.txt")) && (DateTime.UtcNow - File.GetLastWriteTimeUtc(File1("now.txt"))).TotalHours < 3) { At = File.ReadAllText(File1("now.txt")).Trim(); ours = At == "" ? "" : "kept"; begun = true; } } catch { }
            if (Known) { Ask(true); Run(); }
        }
        public void Run()
        {
            if (A.Look || !On) return;
            if (timer == null) { timer = new DispatcherTimer(DispatcherPriority.Background) { Interval = TimeSpan.FromSeconds(1) }; timer.Tick += delegate { Tick(); }; }
            timer.Start();
        }
        readonly HashSet<string> called = new HashSet<string>();
        void Tick()
        {
            Send();
            if (At != "") { Step(); return; }
            if ((DateTime.UtcNow - asked).TotalSeconds >= (Watched && !A.IsSmall() ? 60 : Soon() ? 600 : 3 * 3600)) Ask(true);
            // A race this player entered opens: said once, wherever the launcher is.
            long now = Now;
            foreach (var r in Races)
            {
                string id = ModTools.Str(r, "id"); long at = Long(r, "at");
                if (at - now > 600000 || at - now < 60000 || !Entered(id) || A.Shell == null || A.Shell.Layers > 0 || !called.Add(id)) continue;
                Outside.Light(A.Shell);
                A.Shell.Ask(string.Format(T.Get("lg.soon"), Track(ModTools.Str(r, "track")), Math.Max(1, (int)((at - now + 30000) / 60000))), null, T.Get("lg.go"), T.Get("b.later"), delegate { Come(id); }, null);
                break;
            }
        }
        // Out of sight it asks rarely, unless a race of this player is near (it may have been called off, or moved).
        bool Soon() { foreach (var r in Races) if (Entered(ModTools.Str(r, "id")) && Long(r, "at") < Now + 2 * 3600000L) return true; return false; }
        // To the race, out of another party first.
        public void Come(string id)
        {
            Action go = delegate { Go(id); if (A.Shell != null) { A.Shell.Go("online"); var p = A.Shell.PageOf("online") as PageOnline; if (p != null) p.Open("races"); } };
            if (!A.Party.In) { go(); return; }
            A.Shell.Ask(T.Get("lg.party"), null, T.Get("lg.go"), T.Get("b.cancel"), delegate
            {
                A.Party.Leave(); int n = 0; Action wait = null;
                wait = delegate { if (A.Party.In && n++ < 20) A.After(500, wait); else go(); }; wait();
            }, null);
        }

        // -- results --
        bool sending; DateTime send = DateTime.MinValue, again; int fails; string soon = "";         // soon: the report that came before anybody could be through, and when it goes again
        void Send()
        {
            if (sending || DateTime.UtcNow < send) return;
            send = DateTime.UtcNow.AddSeconds(5); string dir = File1("out"); string[] all;
            try { if (!Directory.Exists(dir)) return; all = Directory.GetFiles(dir, "*.json"); } catch { return; }
            if (all.Length == 0) return;
            if (!Known) { foreach (string x in all) try { File.Delete(x); } catch { } return; }         // of a driver who is gone
            Dictionary<string, object> b = null; string f = Array.Find(all, delegate (string x) { return x != soon || DateTime.UtcNow >= again; }); if (f == null) return; try { b = Read(File.ReadAllText(f)); } catch { }
            if (b == null) { Away(f); return; }
            var mine = Js.Sub(b, "mine"); string code = ModTools.Str(mine, "car");
            if (mine != null) { mine["car"] = ""; foreach (var c in A.Cars.List()) if (c.Code > 0 && c.Code.ToString(CultureInfo.InvariantCulture) == code) { mine["car"] = c.Label; break; } }
            sending = true;
            Post("/api/result", b, delegate (int s, Dictionary<string, object> d)
            {
                sending = false; string race = ModTools.Str(b, "race");
                if (s == 0 || s == 429 || s >= 500) { fails++; send = DateTime.UtcNow.AddSeconds(Math.Min(600, 15 << Math.Min(6, fails))); return; }
                if (ModTools.Str(d, "error") == "early") { soon = f; again = DateTime.UtcNow.AddSeconds(Math.Max(5, Math.Min(900, Js.Int(d, "again", 60)))); return; }
                fails = 0; Away(f); if (s != 200) { ProblemReport.Log(A.P, "league: the result of " + race + " wasn't taken (" + ModTools.Str(d, "error") + ")"); return; }
                Follow(race, 0);
            });
        }
        // Kept for a while: a question about a result can be looked up.
        void Away(string f)
        {
            try
            {
                string to = File1("sent"); Directory.CreateDirectory(to); string t = Path.Combine(to, Path.GetFileName(f)); File.Delete(t); File.Move(f, t);
                var l = new List<FileInfo>(new DirectoryInfo(to).GetFiles("*.json")); l.Sort(delegate (FileInfo a, FileInfo b) { return b.LastWriteTimeUtc.CompareTo(a.LastWriteTimeUtc); }); for (int i = 20; i < l.Count; i++) l[i].Delete();
            }
            catch { try { File.Delete(f); } catch { } }
        }
        // Sent: the others' reports come in within a few minutes.
        void Follow(string race, int n)
        {
            Get("/api/race?id=" + Uri.EscapeDataString(race), delegate (int s, Dictionary<string, object> d)
            {
                string st = ModTools.Str(d, "state");
                if (s == 200 && (st == "done" || st == "void")) { if (At == race) { At = ""; Room = null; try { File.Delete(File1("now.txt")); File.Delete(File1("race.txt")); } catch { } End(); } Ask(true); Changed(); Outside.Light(A.Shell); Result(race, ModTools.Str(d, "k")); return; }
                if (n < 40) A.After(n < 10 ? 10000 : 30000, delegate { Follow(race, n + 1); });
            });
        }
        // The party of the race ends once nobody of it is in the game's room any more.
        void End() { if (ours == "" || !A.Party.In) { ours = ""; return; } if (Up()) { A.After(20000, End); return; } ours = ""; A.Party.Leave(); }

        // -- laps --
        // A ghost file for the world's list. The file says which track and car it is.
        public void Lap(string file, Action<int, Dictionary<string, object>> done)
        {
            byte[] b; try { b = File.ReadAllBytes(file); } catch { done(400, new Dictionary<string, object> { { "error", "ghost" } }); return; }
            kept.Clear(); Call("POST", "/api/lap", b, true, null, delegate (Reply r) { done(r.Status, r.D); });
        }
        public void Ghost(string id, Action<string> done, Action not = null)
        {
            Call("GET", "/api/ghost?id=" + Uri.EscapeDataString(id), null, false, null, delegate (Reply r)
            {
                if (r.Status != 200 || r.Raw == null) { A.Say(Why(r.Status, r.D)); if (not != null) not(); return; }
                string f = File1("ghost-" + Guid.NewGuid().ToString("N") + ".gt5ghost");       // (two asked for at once: each its own)
                try { Directory.CreateDirectory(Dir); File.WriteAllBytes(f, r.Raw); } catch { A.Say(T.Get("e.oops")); if (not != null) not(); return; }
                done(f);
            });
        }

        // -- for the pictures --
        public void Say() { Changed(); }
        public void Wait(bool on) { At = on ? ModTools.Str(canned, "next") : ""; Room = on ? Js.Sub(canned, "/api/wait") : null; if (on) { ours = "look"; A.Party.Status = Js.Sub(canned, "party"); } else { ours = ""; A.Party.Status = null; } }
        public string LastRace() { return ModTools.Str(canned, "last"); }

        // -- names --
        public static readonly string[][] Tracks = {
            new[] { "highspeedring", "High Speed Ring", "7" }, new[] { "deepforest", "Deep Forest", "7" }, new[] { "grandvalley", "Grand Valley", "5" }, new[] { "grandvalley_east", "Grand Valley East", "8" }, new[] { "trialmt", "Trial Mountain", "6" },
            new[] { "autumn", "Autumn Ring", "7" }, new[] { "mini", "Autumn Ring Mini", "12" }, new[] { "cape_ring_north", "Cape Ring North", "8" }, new[] { "cape_ring_south", "Cape Ring South", "5" }, new[] { "cape_ring_periphery", "Cape Ring Periphery", "5" },
            new[] { "eiger_short", "Eiger Nordwand", "9" }, new[] { "london", "London", "10" }, new[] { "rome", "Rome", "6" }, new[] { "madrid", "Madrid", "6" }, new[] { "akasaka", "Tokyo R246", "5" }, new[] { "route5", "Special Stage Route 5", "5" },
            new[] { "new_fisco", "Fuji Speedway F", "5" }, new[] { "suzuka", "Suzuka", "4" }, new[] { "suzuka_east", "Suzuka East", "10" }, new[] { "daytona_road", "Daytona Road Course", "5" }, new[] { "tsukuba", "Tsukuba", "9" },
            new[] { "nurburgring_GP", "N\u00fcrburgring GP/F", "5" }, new[] { "nurburgring_dtm", "N\u00fcrburgring GP/D", "7" }, new[] { "indianapolis_f1", "Indianapolis Road Course", "6" }, new[] { "monza", "Monza", "5" },
            new[] { "laguna", "Laguna Seca", "6" }, new[] { "montecarlo", "C\u00f4te d'Azur", "6" } };
        // The others that a lap can be on. Any track that is in neither goes by its number ("c296").
        static readonly string[][] Others = {
            new[] { "cape_ring", "Cape Ring" }, new[] { "cape_ring_inner_periphery", "Cape Ring Inside" }, new[] { "eiger_long", "Eiger Nordwand Long" }, new[] { "eiger_dirt_east", "Eiger Nordwand K-Trail" }, new[] { "eiger_dirt_west", "Eiger Nordwand G-Trail" },
            new[] { "snow_2010", "Chamonix" }, new[] { "snow_2010_east", "Chamonix East" }, new[] { "snow_2010_west", "Chamonix West" }, new[] { "snow_2010_mini", "Chamonix Mini" }, new[] { "toscana", "Toscana" }, new[] { "madrid_short", "Madrid Mini" },
            new[] { "route5_club", "Special Stage Route 5 Club" }, new[] { "route7", "Special Stage Route 7" }, new[] { "new_fisco_gt", "Fuji Speedway GT" }, new[] { "daytona", "Daytona Superspeedway" }, new[] { "sarthe2009", "La Sarthe 2009" }, new[] { "sarthe2009_old", "La Sarthe 2009 II" },
            new[] { "sarthe", "La Sarthe 2005" }, new[] { "sarthe_old", "La Sarthe 2005 II" }, new[] { "nurburgring", "N\u00fcrburgring Nordschleife" }, new[] { "nurburgring_24h", "N\u00fcrburgring 24h" }, new[] { "nurburgring_vln", "N\u00fcrburgring VLN" },
            new[] { "indianapolis", "Indianapolis Superspeedway" }, new[] { "monza_no_chicane", "Monza II" }, new[] { "topgear", "Top Gear Test Track" } };
        // The numbers some of them have once more, for the road with weather: lists of their own.
        static readonly Dictionary<string, string> Weather = new Dictionary<string, string> { { "c321", "highspeedring" }, { "c320", "eiger_short" }, { "c318", "suzuka" }, { "c319", "monza" }, { "c327", "snow_2010" }, { "c328", "snow_2010_east" }, { "c329", "snow_2010_west" },
            { "c330", "snow_2010_mini" }, { "c322", "sarthe2009" }, { "c325", "nurburgring" }, { "c323", "nurburgring_24h" }, { "c324", "topgear" } };
        public static readonly Dictionary<string, string> Own = new Dictionary<string, string>();          // "c296" -> the name in the player's own game (PageTimes)
        public static bool Listed(string t) { if (t.StartsWith("r_", StringComparison.Ordinal)) t = t.Substring(2); return Array.Exists(Tracks, delegate (string[] x) { return x[0] == t; }) || Array.Exists(Others, delegate (string[] x) { return x[0] == t; }); }
        // The list of a lap: its track's label, or the number where there is none or the label has two.
        public static string List(string label, long number) { string c = "c" + number; return Listed(label) && !Weather.ContainsKey(c) && !(label == "topgear" && number != 183) ? label : c; }
        // The ones that are driven the other way round too.
        public static bool Both(string t) { return Array.IndexOf(new[] { "highspeedring", "deepforest", "grandvalley", "grandvalley_east", "trialmt", "autumn", "mini", "eiger_short", "london", "rome", "madrid", "akasaka", "route5" }, t) >= 0; }
        public static string Track(string t)
        {
            string w; if (Weather.TryGetValue(t, out w)) return string.Format(T.Get("lg.weather"), Track(w));
            bool r = t.StartsWith("r_", StringComparison.Ordinal); string b = r ? t.Substring(2) : t, n = ""; foreach (var l in new[] { Tracks, Others }) foreach (var x in l) if (x[0] == b) n = x[1];
            if (n == "" && !Own.TryGetValue(t, out n)) n = string.Format(T.Get("lg.track"), t.Length > 1 ? t.Substring(1) : t);
            return r ? string.Format(T.Get("lg.reverse"), n) : n;
        }
        public static string Tyre(int n) { return T.Get(n <= 2 ? "lg.t.comfort" : n <= 3 ? "lg.t.hard" : n <= 5 ? "lg.t.soft" : "lg.t.race"); }
    }
}
