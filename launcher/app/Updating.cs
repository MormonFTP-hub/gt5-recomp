// What the long scripts say while they work, as one figure from 0 to 1 that goes by time: an update (and why it stopped when it did), another
// version of the game, the Master Mod, the game built again.
using System;
using System.Globalization;
using System.Text.RegularExpressions;

namespace Gt5Launcher
{
    // One bar for a whole piece of work: its steps one after the other, each with the seconds it usually takes. A step that counts follows its
    // count, and goes on a little between two figures; any other creeps towards its end by its usual time. Never backwards.
    class StepBar
    {
        protected double lo, hi = 0.05, expect = 20, within, shown, ahead;        // ahead: a long step without a line is due, that much of this one
        protected bool counted;
        protected DateTime from; DateTime seen;
        public string Key, Figure = "";       // what is being done (T.Get) and its count; null: the script's own lines say it
        public double First, Last = 1;        // its stretch of something longer (the version, the Master Mod, the build)
        public StepBar(DateTime now) { from = now; }
        public virtual void Line(string line, DateTime now) { }
        protected void Step(double l, double h, double secs, DateTime now) { lo = Math.Max(l, shown); hi = Math.Max(h, lo); expect = secs; within = 0; counted = false; from = now; }
        protected void Step(string key, double l, double h, double secs, DateTime now) { Key = key; Figure = ""; Step(l, h, secs, now); }
        protected void At(double part, DateTime now) { counted = true; part = Math.Min(1, part); if (part > within || seen < from) { within = Math.Max(within, part); seen = now; } }
        // From here on it doesn't count any more: what is left of the step goes by its time.
        protected void Rest(double part, double secs, DateTime now) { Step(lo + (hi - lo) * Math.Max(within, part), hi, secs, now); }
        public double Part(DateTime now)
        {
            double secs = Math.Max(1, expect), w = counted ? Math.Min(1, within + Math.Min(Math.Max(0.04, ahead), 0.6 * (now - seen).TotalSeconds / secs)) : Math.Max(within, Math.Min(0.95, 1 - Math.Exp(-(now - from).TotalSeconds / secs)));
            shown = Math.Max(shown, lo + (hi - lo) * w);
            return First + (Last - First) * Math.Min(0.999, shown);
        }
        protected static double Num(Match m, int i) { return double.Parse(m.Groups[i].Value, CultureInfo.InvariantCulture); }
        // gt5.exe is linked: the build's last step, whatever its count (ninja's total can have a few that never come: "[260/263]").
        protected static bool Linked(string t) { return t.Contains("] Linking ") && t.EndsWith(" gt5.exe"); }
        // build_run.ps1: how much of the build the one long step is that says nothing until it is done.
        protected bool Waits(string t) { var m = Wait.Match(t); if (m.Success) { ahead = Num(m, 1) / 100; return true; } if (t.Contains("] Preparing the game code")) ahead = 0; return false; }
        protected static string Of(double n, double of) { return string.Format("{0:N0} / {1:N0}", n, of); }
        protected static readonly Regex Ninja = new Regex(@"^\[(\d+)/(\d+)\]"), Shaders = new Regex(@"^GT5_SHADERS (\d+) (\d+)$"), Estimate = new Regex(@"^GT5_ESTIMATE (\d+) (\d+) (\d+) (\d+)$"),
                                        // The build by the time its files take (GT5\scripts\build_run.ps1).
                                        Timed = new Regex(@"^GT5_BUILD (\d+(?:\.\d+)?) (compile|link)$"), Wait = new Regex(@"^GT5_BUILD_AHEAD (\d+(?:\.\d+)?)$"),
                                        Mb = new Regex(@"^(\d+) MB of (\d+) MB$"), Files = new Regex(@"^(\d+) of (\d+) files$");
    }

    // game_version.ps1 and install_pkg.ps1: Sony's updates downloaded, then installed one after the other.
    class VersionSteps : StepBar
    {
        static readonly Regex Down = new Regex(@"^== Downloading the game updates from Sony \((\d+) MB\)"), Many = new Regex(@"^Packages \((\d+)\):$"), Pct = new Regex(@"^(\d+) %$");
        double all = 1, done; bool down;
        public const double Install = 80;     // seconds
        public VersionSteps(DateTime now) : base(now) { hi = 0.02; }
        public override void Line(string line, DateTime now)
        {
            string t = (line ?? "").Trim(); Match m;
            if ((m = Down.Match(t)).Success) { down = true; double s = Num(m, 1) / 10; Step("st.download", 0.02, s / (s + Install), s, now); }
            else if (down && done == 0 && (m = Mb.Match(t)).Success) { At(Num(m, 1) / Math.Max(1, Num(m, 2)), now); Figure = Of(Num(m, 1), Num(m, 2)) + " MB"; }
            else if ((m = Many.Match(t)).Success) { all = Math.Max(1, Num(m, 1)); done = 0; Step("st.install", 0.02, 1, Install, now); At(0, now); Figure = Of(0, all); }
            else if (Key == "st.install" && (m = Pct.Match(t)).Success) At((done + Num(m, 1) / 100) / all, now);
            else if (Key == "st.install" && (t.StartsWith("installed") || t.StartsWith("it is installed already") || t.EndsWith("is installed already, skipped"))) { done++; At(done / all, now); Figure = Of(Math.Min(done, all), all); }
        }
    }

    // master_mod.ps1: its zip downloaded, then its files put in.
    class MasterSteps : StepBar
    {
        public const double Secs = 110;
        public MasterSteps(DateTime now) : base(now) { hi = 0.03; expect = 3; }
        public override void Line(string line, DateTime now)
        {
            string t = (line ?? "").Trim(); Match m;
            if (t.StartsWith("== Downloading")) Step("st.download", 0.03, 0.75, 80, now);
            else if (Key == "st.download" && (m = Mb.Match(t)).Success) { At(Num(m, 1) / Math.Max(1, Num(m, 2)), now); Figure = Of(Num(m, 1), Num(m, 2)) + " MB"; }
            else if (t.StartsWith("== Installing")) Step("st.install", 0.75, 1, 25, now);
            else if ((m = Files.Match(t)).Success) { At(Num(m, 1) / Math.Max(1, Num(m, 2)), now); Figure = Of(Num(m, 1), Num(m, 2)); }
        }
    }

    // setup.ps1: the game's code translated (update_estimate.py's times, on this PC), the build, and what it adds. The installer's bar goes
    // by the same shares (GT5-Installer.bat: New-SetupState, Get-BuildMarks, Read-SetupLine).
    class SetupSteps : StepBar
    {
        static readonly Regex Phase = new Regex(@"^== (\w+)$"), Func1 = new Regex(@"(lifted|emitting) (\d+)/(\d+) functions"), Add = new Regex(@"^GT5_ADD (\w+) (\S+) ?(.*)$");
        static readonly string[] Name = { "version_addrs", "ppu_loader", "find_functions", "filter", "mods", "ppu_lifter", "setjmp_patch", "spu_programs", "spu_jobs_find", "spu_jobs", "gen_hle_nids", "lift_stamp" };
        static readonly double[] Time = { 1, 8, 36, 1, 1, 120, 13, 13, 4, 30, 2, 1 };
        const double Before = 15;             // its checks
        double lift, build, finish = 120, b0, bw, bs; string part = ""; int count; bool timed, building, built;
        public SetupSteps(DateTime now) : base(now)
        {
            lift = LiftSecs; build = BuildSecs; hi = Before / All; expect = Before; Key = "st.prepare";
        }
        // Until the script has its own estimate: by the processor's threads.
        static double LiftSecs { get { return Math.Max(250, 5000.0 / Environment.ProcessorCount); } }
        static double BuildSecs { get { return Math.Max(400, 9000.0 / Environment.ProcessorCount); } }
        public static double Secs { get { return Before + LiftSecs + BuildSecs + 120; } }
        double All { get { return Before + lift + build + finish; } }
        // A step between two moments of the whole, in seconds from its beginning.
        void Go(string key, double a, double b, DateTime now) { Step(key, a / All, b / All, Math.Max(1, b - a), now); }
        public override void Line(string line, DateTime now)
        {
            string t = (line ?? "").Trim(); Match m;
            double b = Before + lift, e = b + build;                                   // where the build begins and ends
            if (Waits(t)) return;
            if ((m = Estimate.Match(t)).Success)
            {
                if (Num(m, 2) > 0) lift = Num(m, 2);
                if (Num(m, 3) > 0) build = Num(m, 3);
                finish = Math.Max(20, Num(m, 4));
            }
            else if (t.StartsWith("Generating the game code")) Go("st.convert", Before, Before + 0.01 * lift, now);
            else if (!building && (m = Phase.Match(t)).Success && Array.IndexOf(Name, m.Groups[1].Value) >= 0)
            {
                double all = 0, done = 0; int k = Array.IndexOf(Name, m.Groups[1].Value); part = Name[k]; count = 0;
                for (int i = 0; i < Time.Length; i++) { all += Time[i]; if (i < k) done += Time[i]; }
                b0 = Before + lift * done / all; bw = lift * Time[k] / all;
                // The lifter reads for a third of its time before its first count.
                Go("st.convert", b0, b0 + (part == "ppu_lifter" ? 0.36 : 1) * bw, now);
            }
            else if (!building && part == "ppu_lifter" && (m = Func1.Match(t)).Success)
            {
                bool writes = m.Groups[1].Value == "emitting"; double n = Num(m, 2), of = Math.Max(1, Num(m, 3));
                if (!writes && count == 0) { count = 1; Go("st.convert", b0 + 0.36 * bw, b0 + 0.51 * bw, now); }
                if (writes && count < 3) { count = 3; Go("st.convert", b0 + 0.9 * bw, b0 + bw, now); }
                At(n / of, now); if (!writes) Figure = Of(n, of);
                if (!writes && n >= of) { count = 2; Go("st.convert", b0 + 0.51 * bw, b0 + 0.9 * bw, now); }     // the jumps between them: not counted
            }
            else if (t.StartsWith("The game code is already generated")) Go("st.prepare", b, b + 0.01 * build, now);
            else if (t.StartsWith("Building gt5.exe")) { building = true; Go("st.prepare", b, b + 0.03 * build, now); }
            else if (t.StartsWith("The build stopped. ")) { built = false; ahead = 0; if (building) Rest(0, build, now); }
            else if (!building) { }
            else if ((m = Timed.Match(t)).Success)
            {
                double q = Num(m, 1) / 100; timed = true;
                if (Key != "st.buildgame") Go("st.buildgame", b + 0.03 * build, e, now);
                if (m.Groups[2].Value == "link") { Rest(q, build * (1 - q), now); Figure = ""; } else At(q, now);
            }
            else if ((m = Ninja.Match(t)).Success)
            {
                double n = Num(m, 1), of = Num(m, 2);
                if (of <= 0 || t.Contains("] Re-")) return;                          // "[0/1] Re-running CMake" counts nothing of the build
                if (Linked(t)) { built = true; Go("st.prepare", e, e + 0.15 * finish, now); return; }
                if (part == "add" || built) return;                                  // an added part's own build
                if (!timed) { if (Key != "st.buildgame") Go("st.buildgame", b + 0.03 * build, e, now); At(0.9 * n / of, now); }
                Figure = Of(n, of);
            }
            else if (!built && t.StartsWith("launcher: built")) { built = true; Go("st.prepare", e, e + 0.15 * finish, now); }     // nothing to link
            else if ((m = Add.Match(t)).Success)
            {
                string w = m.Groups[1].Value, what = m.Groups[3].Value;
                if (w == "start")
                {
                    part = "add"; bs = built ? what.Contains("FSR") ? 0.15 : 0.55 : -1;
                    if (built) Go("st.install", e + bs * finish, e + (bs == 0.15 ? 0.55 : 0.92) * finish, now); else Step("st.prepare", b / All, (b + 0.08 * build) / All, 100, now);     // (Vulkan, where it isn't there yet)
                }
                else if (w == "done" || w == "skip" || w == "fail") part = "";
                else { double pc; if (double.TryParse(m.Groups[2].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out pc)) At(pc / 100, now); }
            }
            else if (built && (m = Shaders.Match(t)).Success)
            {
                if (Key != "st.shaders") Go("st.shaders", e + 0.92 * finish, All, now);
                At(Num(m, 1) / Math.Max(1, Num(m, 2)), now); Figure = Of(Num(m, 1), Num(m, 2));
            }
        }
    }

    // update.ps1.
    class UpdateSteps : StepBar
    {
        static readonly Regex Ports = new Regex(@"^Native SPU: \w+, (\d+) of (\d+) done$"), Switch = new Regex(@"^Switching from (.+) to (.+)$");
        bool relifted, making, timed;
        double estLift, estBuild;
        string said = "", net;
        public int Big;                 // it stopped to ask: a long update, and how many minutes
        public bool AlreadyOn;          // there was nothing to do
        public bool NoTest { get { return said.Contains("there is no test build"); } }

        public UpdateSteps(DateTime now) : base(now) { }

        public override void Line(string line, DateTime now)
        {
            string t = (line ?? "").Trim();
            net = NetKind(t) ?? net;
            if (Waits(t)) return;
            Match m = Ninja.Match(t);
            if (m.Success)
            {
                double n = Num(m, 1), of = Num(m, 2);
                if (of <= 0 || t.Contains("Re-running CMake")) return;       // "[0/1]" there counts nothing of the build
                if (n >= of || Linked(t)) { Step(0.97, 0.98, 15, now); return; }
                if (!timed) At(n / of, now);
                Figure = Of(n, of);
                return;
            }
            m = Timed.Match(t);
            if (m.Success)
            {
                double q = Num(m, 1) / 100; timed = true;
                if (m.Groups[2].Value == "link") { Rest(q, (estBuild > 0 ? estBuild : 300) * (1 - q), now); Figure = ""; } else At(q, now);
                return;
            }
            m = Ports.Match(t);
            if (m.Success) { counted = true; within = Math.Max(within, 0.1 * Num(m, 1) / Math.Max(1, Num(m, 2))); return; }
            m = Shaders.Match(t);
            if (m.Success)
            {
                if (!making) { making = true; Step("st.shaders", 0.98, 0.999, 60, now); }
                At(Num(m, 1) / Math.Max(1, Num(m, 2)), now); Figure = Of(Num(m, 1), Num(m, 2));
                return;
            }
            m = Estimate.Match(t);
            if (m.Success) { estLift = Num(m, 2); estBuild = Num(m, 3); return; }
            if (t.StartsWith("GT5_BIG ")) { int.TryParse(t.Substring(8), out Big); return; }
            if (Switch.IsMatch(t) || t.StartsWith("Reinstalling ")) { Step(0.02, 0.08, 15, now); return; }
            if (t.StartsWith("Already on ")) { AlreadyOn = true; return; }
            if (t.StartsWith("Putting back the build")) { Step(0.1, 0.95, 8, now); return; }
            if (t.StartsWith("ps3recomp:")) { Step(0.08, 0.12, 40, now); return; }
            // Translating and building share the bar as their times do on this PC; without an estimate, about half each.
            double mid = estLift > 0 && estBuild > 0 ? 0.12 + 0.85 * Math.Min(0.8, Math.Max(0.2, estLift / (estLift + estBuild))) : 0.55;
            if (t.StartsWith("Re-lifting")) { relifted = true; Step("st.convert", 0.12, mid, estLift > 0 ? estLift : 600, now); return; }
            if (t.StartsWith("Building (only what changed)")) { Step("st.buildgame", relifted ? mid : 0.12, 0.97, estBuild > 0 ? estBuild : 300, now); return; }
            if (t.StartsWith("The build stopped. ")) { counted = false; ahead = 0; return; }     // again with fewer jobs, or once more without Vulkan
            if (t.StartsWith("update: ")) said = t.Substring(8).ToLowerInvariant();
        }

        // The text for how it ended (T.Get): the player's game open, no way to github.com, or anything else.
        public string Why()
        {
            if (said.Contains("close the game")) return "fail.game";
            if (said.Contains("couldn't reach") || said.Contains("couldn't clone")) return net == "cert" ? "up.cert" : net == "cut" ? "up.cut" : "up.net";
            return "up.stop";
        }
        // What git said when it couldn't fetch: "cert" when something on the way replaced GitHub's certificate (an antivirus that reads
        // encrypted connections, a company's network), "cut" when the connection ended in the middle, else null.
        public static string NetKind(string line)
        {
            string s = (line ?? "").ToLowerInvariant();
            if (s.Contains("ssl certificate problem") || s.Contains("sec_e_untrusted_root") || s.Contains("certificate verify failed") ||
                s.Contains("server certificate verification failed") || s.Contains("cert_e_untrustedroot")) return "cert";
            if (s.Contains("connection was reset") || s.Contains("connection reset by peer") || s.Contains("recv failure") || s.Contains("early eof") || s.Contains("unexpected disconnect")) return "cut";
            return null;
        }
    }
}
