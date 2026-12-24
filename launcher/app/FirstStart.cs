// What suits this PC at the first start.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Diagnostics.Eventing.Reader;
using System.Globalization;
using System.IO;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;

namespace Gt5Launcher
{
    // What the rules know about a PC, as plain values.
    class TunePc
    {
        public string Cpu = "", Gpu = "";
        public int Cores, Threads, Mhz, VramMb, ScreenW, ScreenH, ScreenHz;
        public bool Avx2 = true;
        public bool DlssReady, FsrReady;       // the add-on is there (DLSS: and the card is an NVIDIA RTX)
        public bool HalfRate = true;           // this gt5.exe has the 30 fps switch
        public bool AutoDetailOk = true;       // Automatic detail isn't missing on this game version
        public bool Vulkan;                    // the Vulkan renderer is chosen (its anti-aliasing is left alone)
        public HashSet<string> Off = new HashSet<string>();   // rows greyed in this launcher (not in this version, renderer)
    }

    // One suggested change: the setting, its value now and the one suggested, and why (a T key).
    class TuneChange { public string Key, From, To, Why; }

    // What the last drive measured.
    class TuneRun
    {
        public bool Signal;                    // the log says when the player drives at all
        public int Windows;                    // 5-second stretches of driving read
        public double Fps, Low;                // average, and the slowest tenth (or the slowest 1 % with GT5_BENCH)
        public double Ratio = 1, LowRatio = 1; // the same against what the game aims for (60, or 30 at half rate)
        public bool Half;                      // most of it ran at the game's 30 fps
        public double Busiest = -1;            // the busiest thread, 100 = one core busy all the time (median)
        public double Whole = -1;              // the whole game's processor time as a share of all of them, 0..1
        public double GpuWait = -1;            // share of the time spent waiting for the graphics card (-1: not said)
        public int Cores;                      // logical processors the game saw
        public string GpuName = "";            // the card the game drew with ([gpu] line)
        public bool Bench;                     // the frame rates come from [benchmark] lines
    }

    // The suggested values (key -> value), why each one (key -> T key), and what set the pace.
    class TuneAdvice
    {
        public Dictionary<string, string> Want = new Dictionary<string, string>();
        public Dictionary<string, string> Why = new Dictionary<string, string>();
        public string Limit = "";              // cpu, gpu, both, none, unclear; "" = not from a drive
        public bool Room;                      // none: and there was room for more
        public List<string> Tips = new List<string>();   // T keys of things only the player should choose
    }

    static class TuneRules
    {
        public static readonly string[] Steps = { "", "lighter", "light", "vlight", "1999" };
        // Everything a suggestion may change (a Detail step also writes its own rows, as the Detail list does).
        public static readonly string[] Keys = { "GT5_DETAIL", "GT5_AUTO_DETAIL", "LD_RES_TARGET", "LD_AA", "GT5_SPEED", "LD_FRAMEGEN" };
        const RegexOptions I = RegexOptions.IgnoreCase | RegexOptions.CultureInvariant;

        // How fast one core of this processor runs the game, an i5-9400F = 100, from its name (the rated clock only for
        // a name it doesn't know). Rough on purpose: it picks a step, the last drive's numbers correct it.
        public static int CpuIndex(string name, int mhz)
        {
            string n = Regex.Replace(name ?? "", @"\((R|TM)\)", "", I);
            Match m;
            // Steam Deck (Zen 2 at 3.5 GHz)
            if (Regex.IsMatch(n, @"AMD Custom APU (0405|0932)", I)) return 85;
            m = Regex.Match(n, @"Ryzen\s+(?:AI\s+)?(?:\d+\s+)?(?:PRO\s+)?(?:HX\s+)?(\d)(\d)(\d)(\d?)([A-Z0-9]*)", I);
            if (m.Success && n.IndexOf("Threadripper", StringComparison.OrdinalIgnoreCase) < 0)
            {
                int a = m.Groups[1].Value[0] - '0', c = m.Groups[3].Value[0] - '0';
                string suf = m.Groups[5].Value.ToUpperInvariant();
                bool ai = Regex.IsMatch(n, @"Ryzen\s+AI", I) || m.Groups[4].Value == "";
                double zen;   // one Zen 2 core = 100
                if (ai) zen = 170;
                else if (a == 1) zen = 75;
                else if (a == 2) zen = 82;
                else if (a == 3) zen = suf.StartsWith("G") || suf.StartsWith("U") || suf.StartsWith("H") ? 82 : 100;
                else if (a == 4) zen = 100;
                else if (a == 5) zen = suf.StartsWith("U") && c == 0 ? 100 : 125;
                else if (a == 6) zen = 130;
                else if (a == 7) zen = suf == "" || suf.StartsWith("X") ? 155 : c <= 2 ? 100 : c == 3 ? 125 : 155;
                else if (a == 8) zen = 155;
                else zen = 170;
                if (suf.Contains("X3D")) zen *= 1.12;
                if (suf.StartsWith("U")) zen *= 0.8;
                else if (suf.StartsWith("H")) zen *= 0.92;
                return (int)Math.Round(zen);
            }
            if (Regex.IsMatch(n, @"Threadripper", I)) return 110;
            if (Regex.IsMatch(n, @"\bFX-|\bA\d+-\d|Phenom|Athlon\s+(II|X\d)|Opteron", I)) return 50;
            if (Regex.IsMatch(n, @"Athlon", I)) return 70;
            // Intel Core Ultra (Meteor / Lunar Lake 1xx, Arrow Lake 2xx)
            m = Regex.Match(n, @"Core\s+Ultra\s+\d\s+(\d)(\d\d)([A-Z]*)", I);
            if (m.Success)
            {
                double v = m.Groups[1].Value == "1" ? 140 : 160;
                string suf = m.Groups[3].Value.ToUpperInvariant();
                if (suf.StartsWith("U") || suf.StartsWith("V")) v *= 0.85; else if (suf.StartsWith("H")) v *= 0.92;
                return (int)Math.Round(v);
            }
            m = Regex.Match(n, @"\bi[3579]-?\s*(\d{3,5})([A-Z]*)(\d?)", I);
            if (m.Success)
            {
                string d = m.Groups[1].Value, suf = (m.Groups[2].Value + m.Groups[3].Value).ToUpperInvariant();
                int gen = d.Length == 5 ? int.Parse(d.Substring(0, 2)) : d.Length == 4 && d[0] == '1' ? int.Parse(d.Substring(0, 2))
                        : d.Length == 4 ? d[0] - '0' : 1;
                int[] byGen = { 50, 50, 60, 65, 75, 78, 85, 90, 95, 100, 103, 120, 140, 155, 158 };
                double v = byGen[Math.Max(0, Math.Min(byGen.Length - 1, gen))];
                if (Regex.IsMatch(suf, @"^(U|Y|G\d|P)")) v *= 0.8;
                else if (suf.StartsWith("H")) v *= 0.92;
                else if (suf.StartsWith("T")) v *= 0.9;
                return (int)Math.Round(v);
            }
            m = Regex.Match(n, @"Xeon.*?E[357]-\d{4}\w*\s*v(\d)", I);
            if (m.Success)
            {
                int[] byV = { 60, 60, 65, 75, 78, 85, 90 };
                int v = int.Parse(m.Groups[1].Value);
                return byV[Math.Max(0, Math.Min(byV.Length - 1, v))] - (Regex.IsMatch(n, @"E[57]-", I) ? 8 : 0);
            }
            if (Regex.IsMatch(n, @"Xeon.*?E[357]-\d{4}", I)) return 60;                 // the first ones had no "v"
            if (Regex.IsMatch(n, @"Xeon.*?\b(W-\d{4,5}|w[579]-)", I)) return 110;
            if (Regex.IsMatch(n, @"Xeon", I)) return 80;
            if (Regex.IsMatch(n, @"Pentium.*G\d{4}|Pentium\s+Gold", I)) return 85;
            if (Regex.IsMatch(n, @"Celeron|Pentium|Atom|Intel\s+Processor\s+N\d|\bN\d{3}\b", I)) return 55;
            if (mhz > 0) return Math.Max(50, Math.Min(150, mhz / 36));
            return 90;
        }

        // 0 very light work only ... 4 plenty. Threads count too: the game keeps about six busy.
        public static int CpuTier(TunePc pc)
        {
            int idx = CpuIndex(pc.Cpu, pc.Mhz);
            if (!pc.Avx2) idx = Math.Min(idx, 85);   // a processor without AVX2 runs the game's slower build
            int th = pc.Threads > 0 ? pc.Threads : 4, co = pc.Cores > 0 ? pc.Cores : Math.Max(1, th / 2);
            if (th < 4 || co < 2 || idx < 70) return 0;
            if (co <= 4 && idx < 85) return 0;
            if (co <= 4 || th <= 6 || idx < 95) return 1;
            if (idx < 115) return 2;
            if (idx < 145) return 3;
            return 4;
        }

        // 0 integrated or very old ... 4 high end, from the name; the card's own memory where the name says nothing.
        public static int GpuTier(TunePc pc)
        {
            string n = (pc.Gpu ?? "").Trim();
            int mb = pc.VramMb;
            Match m;
            if (n == "") return mb >= 8192 ? 3 : mb >= 6144 ? 2 : mb >= 3072 ? 1 : mb > 0 ? 0 : 1;
            bool laptop = Regex.IsMatch(n, @"Laptop|Mobile|Max-Q|\b\d{3,4}M\b", I);
            bool shared = false;   // built into the processor: its "own memory" is a small slice of the PC's
            int t = -1;
            if (Regex.IsMatch(n, @"Custom GPU (0405|0932)|Van Gogh|Sephiroth", I)) { t = 0; shared = true; }   // Steam Deck
            else if (Regex.IsMatch(n, @"\bArc\b", I))
            {
                m = Regex.Match(n, @"\b([AB])(\d)(\d\d)", I);
                t = !m.Success ? 1 : m.Groups[1].Value.ToUpperInvariant() == "B" ? 3 : m.Groups[2].Value == "3" ? 1 : m.Groups[2].Value == "5" ? 2 : 3;
            }
            else if (Regex.IsMatch(n, @"Intel", I)) t = 0;                                                  // UHD, Iris Xe
            else if (Regex.IsMatch(n, @"Radeon\s+(\d)(\d)0M\b", I))                                         // 680M ... 890M
            {
                m = Regex.Match(n, @"Radeon\s+(\d)(\d)0M\b", I);
                t = m.Groups[1].Value[0] >= '7' ? 1 : 0;
                shared = true;
            }
            else if (Regex.IsMatch(n, @"Radeon(\s*\(TM\))?\s+(Graphics|Vega|R[2-7]\b)|Vega\s+\d+\s+Graphics", I)) t = 0;
            else if ((m = Regex.Match(n, @"RX\s*(\d{3,4})\s*(XT|GRE|XTX)?", I)).Success)
            {
                int num = int.Parse(m.Groups[1].Value);
                if (num < 1000)            // RX 460 ... 590
                    t = num >= 580 || num == 480 ? 2 : num >= 570 || num == 470 ? 1 : 0;
                else if (num < 6000)       // RX 5300 ... 5700
                    t = num >= 5700 ? 3 : num >= 5500 ? 2 : 1;
                else if (num < 7000)       // RX 6400 ... 6950
                    t = num >= 6800 ? 4 : num >= 6600 ? 3 : 1;
                else if (num < 8000)       // RX 7600 ... 7900
                    t = num >= 7700 ? 4 : 3;
                else                       // RX 9060, 9070
                    t = num >= 9070 ? 4 : 3;
            }
            else if (Regex.IsMatch(n, @"\b(R[579]|HD)\s+\d", I)) t = 0;                                    // older AMD
            else if ((m = Regex.Match(n, @"RTX\s*A?(\d{2})(\d0)", I)).Success && n.IndexOf("Quadro", StringComparison.OrdinalIgnoreCase) < 0)
            {
                int series = int.Parse(m.Groups[1].Value), model = int.Parse(m.Groups[2].Value);
                if (series == 20) t = model >= 70 ? 3 : 2;
                else if (series == 30) t = model >= 80 ? 4 : model >= 60 ? 3 : 2;
                else if (series == 40) t = model >= 70 ? 4 : model >= 60 ? 3 : 2;
                else if (series >= 50) t = model >= 70 ? 4 : 3;
                else t = 3;
            }
            else if ((m = Regex.Match(n, @"GTX\s*(\d{3,4})\s*(Ti|SUPER)?", I)).Success)
            {
                int num = int.Parse(m.Groups[1].Value);
                bool plus = m.Groups[2].Success && m.Groups[2].Value != "";
                if (num >= 1600) t = num >= 1660 ? 2 : num >= 1650 ? (plus ? 2 : 1) : 0;   // 1630, 1650, 1650 Super, 1660
                else if (num >= 1000) t = num >= 1080 ? 3 : num >= 1060 ? 2 : num == 1050 && plus ? 1 : 0;
                else t = num >= 970 ? 1 : num >= 960 ? 1 : 0;                             // 900 series and older
                if (num == 1060 && mb > 0 && mb < 4096) t = 1;
                if (num == 980 && plus) t = 2;
            }
            else if (Regex.IsMatch(n, @"\b(GT|MX)\s*\d", I)) t = 0;
            else if (Regex.IsMatch(n, @"Quadro|RTX", I)) t = 2;
            if (t < 0) t = mb >= 8192 ? 3 : mb >= 6144 ? 2 : mb >= 3072 ? 1 : mb > 0 ? 0 : 1;
            if (laptop && t > 0 && !Regex.IsMatch(n, @"Radeon\s+\d{3}M", I)) t--;
            if (mb > 0 && mb < 2048 && t > 0 && !shared) t = 0;
            return t;
        }

        public static int StepOf(string v) { return Array.IndexOf(Steps, v ?? ""); }
        static int Lines(string v)
        {
            v = (v ?? "").Trim();
            int n;
            return v == "" || !int.TryParse(v, NumberStyles.Integer, CultureInfo.InvariantCulture, out n) ? 1080 : n;
        }
        static string LinesValue(int n) { return n == 1080 ? "" : n.ToString(CultureInfo.InvariantCulture); }
        static string Cur(Func<string, string> cur, string key)
        {
            string v = (cur(key) ?? "").Trim();
            if (key == "LD_AA" || key == "LD_FRAMEGEN") v = v.ToLowerInvariant();
            return v;
        }
        static void Put(TuneAdvice a, string key, string value, string why) { a.Want[key] = value; a.Why[key] = why; }

        // The resolution for this screen and card, for the steps that keep the player's (Original to Light).
        static int ScreenLines(TunePc pc, int gt)
        {
            int h = pc.ScreenH > 0 ? pc.ScreenH : 1080;
            if (h >= 2000) return gt >= 4 ? 2160 : gt == 3 ? (pc.DlssReady || pc.FsrReady) && !pc.Vulkan ? 2160 : 1440 : gt == 2 ? 1440 : 1080;
            if (h >= 1400) return gt >= 2 ? 1440 : 1080;
            return 1080;
        }

        // A new install's resolution: the screen's own height when the card is surely strong enough at the settings every
        // install starts with (no upscaler counted on, 60 frames a second also in rain), else 1080. An ultrawide has a
        // third more points at the same height: one class more. Players' logs: 5.6 ms a picture at 1080p on a GTX 1650, 5.8
        // at 1440p on an RTX 2070 Super, up to 13 in rain at 3440 x 1440 on an RTX 2080 Super. The two lowest classes go by
        // the card's own speed (WeakLines), down to 540.
        public static int FirstLines(TunePc pc)
        {
            int h = Math.Min(pc.ScreenW, pc.ScreenH), w = Math.Max(pc.ScreenW, pc.ScreenH), gt = GpuTier(pc);
            if (gt < 2) return WeakLines(pc);
            if (w > h * 2) gt--;
            if (h >= 2000) return gt >= 4 ? 2160 : gt >= 2 ? 1440 : 1080;
            return h >= 1400 && gt >= 2 ? 1440 : 1080;
        }

        // A new install's anti-aliasing: SMAA, except on the weakest cards (most graphics built into processors).
        public static string FirstAa(TunePc pc) { return GpuTier(pc) >= 1 || CardIndex(pc) >= 45 ? "smaa" : ""; }

        // How fast the weaker cards draw, a GTX 1650 = 100, by name: the first line that fits. Rough on purpose: it is where
        // Resolution on Automatic starts, and the game measures from there. GT5\linux\settings_menu.py has the same list
        // (test_linux_settings.py compares them).
        public static readonly string[] WeakCards =
        {
            @"Custom GPU (0405|0932)|Van ?Gogh|Sephiroth=55",
            @"\bArc.*\bA3\d\d=85", @"\bArc\b=55", @"Iris.*Xe=38", @"Iris.*(Plus|Pro)=18", @"UHD Graphics 7[357]0=18", @"Intel=10",
            @"Radeon\s+8[89]0M=62", @"Radeon\s+8\d0M=42", @"Radeon\s+780M=58", @"Radeon\s+760M=45", @"Radeon\s+7\d0M=28",
            @"Radeon\s+680M=50", @"Radeon\s+660M=30", @"Radeon\s+6\d0M=8", @"Vega\s+1[01]=34", @"Vega\s+[89]=28", @"Vega\s+\d\b=20",
            @"RX\s*6[45]\d0=95", @"RX\s*5[35]\d0=95", @"RX\s*[45][78]0=105", @"RX\s*[45]60=55", @"RX\s*(540|550|640)=30",
            @"R9\s+([23]9\d|Fury)=115", @"R9\s+[23]8\d=75", @"R9\s+[23]7\d=52", @"R7\s+[23]6\d=40", @"R7\s+[23][45]\d=16", @"R9\s+[23]\d\d=60", @"R7\s+[23]\d\d=22",
            @"HD\s+79\d\d=72", @"HD\s+78\d\d=48", @"HD\s+77\d\d=26", @"\b(R[579]|HD)\s+\d=8", @"Radeon=26",
            @"GTX\s*1650=100", @"GTX\s*1630=50", @"GTX\s*1060=130", @"GTX\s*1050\s*Ti=72", @"GTX\s*1050=60",
            @"GTX\s*980M=95", @"GTX\s*970M=75", @"GTX\s*965M=55", @"GTX\s*8[78]0M=52", @"GTX\s*[89]\d0M=38",
            @"GTX\s*9[78]0=130", @"GTX\s*960=75", @"GTX\s*950=60", @"GTX\s*780=100", @"GTX\s*770=78", @"GTX\s*760=64",
            @"GTX\s*750\s*Ti=45", @"GTX\s*750=38", @"GTX\s*6[78]0=72", @"GTX\s*660=55", @"GTX\s*650\s*Ti=40", @"GTX\s*\d+=30",
            @"MX\s*(350|4[35]0|5\d0)=48", @"MX\s*(150|250|330)=28", @"MX\s*\d+=18", @"GT\s*1030=28", @"\bGT\s*\d=8", @"\b\d{3}MX?\b=18",
        };
        // The card's place in that list, or by its class where it isn't in it; 0 = nothing known.
        public static int CardIndex(TunePc pc)
        {
            int gt = GpuTier(pc);
            if (gt >= 2) return new[] { 160, 260, 450 }[gt - 2];
            foreach (string s in WeakCards)
            {
                int at = s.LastIndexOf('=');
                if (Regex.IsMatch(pc.Gpu ?? "", s.Substring(0, at), I)) return int.Parse(s.Substring(at + 1), CultureInfo.InvariantCulture);
            }
            return (pc.Gpu ?? "") == "" && pc.VramMb <= 0 ? 0 : gt == 1 ? 90 : 25;
        }
        // The lines a weaker card surely has time for 60 times a second. A GTX 1650 takes 5.7 ms a picture at 1080p in players'
        // logs, a quarter of it whatever the lines.
        static int WeakLines(TunePc pc)
        {
            int i = CardIndex(pc);
            if (Math.Max(pc.ScreenW, pc.ScreenH) > Math.Min(pc.ScreenW, pc.ScreenH) * 2) i = i * 3 / 4;   // an ultrawide: a third more points
            return i == 0 || i >= 60 ? 1080 : i >= 45 ? 900 : i >= 30 ? 720 : 540;
        }

        // A new install's settings, those that aren't the game's own: the key and its value.
        public static Dictionary<string, string> First(TunePc pc)
        {
            var d = new Dictionary<string, string>();
            int gt = GpuTier(pc), ct = CpuTier(pc), index = CardIndex(pc);
            // The slowest graphics, or a really old processor: fewer things to draw, whatever the lines. (A processor that is only
            // too slow for a full grid has Automatic detail, which gives the detail back where there is time.)
            bool light = (index > 0 && index < 25) || (ct == 0 && (CpuIndex(pc.Cpu, pc.Mhz) < 70 || pc.Threads < 4));
            if (light) d["GT5_DETAIL"] = "light";
            d["LD_RES_TARGET"] = "auto";                          // changes with what the races show
            d["LD_RES_FIRST"] = FirstLines(pc).ToString(CultureInfo.InvariantCulture);
            if (FirstAa(pc) == "") d["LD_AA"] = "off";             // nothing set is SMAA
            if (index > 0 && index < 45) d["LD_ANISO"] = "4";
            if (ct <= 2 && pc.AutoDetailOk) d["GT5_AUTO_DETAIL"] = "1";
            return d;
        }
        public static string LinesName(int n) { return n == 2160 ? "4K" : n == 2880 ? "5K" : n.ToString(CultureInfo.InvariantCulture) + "p"; }

        // What a Detail step brings with it (the rows of DetailTable the list shows), and the anti-aliasing and frame
        // generation that go with it on this PC.
        static void WithStep(TuneAdvice a, TunePc pc, Func<string, string> cur, int step, int gt, string why)
        {
            Put(a, "GT5_DETAIL", Steps[step], why);
            if (step >= 3)
            {
                Put(a, "LD_RES_TARGET", step == 3 ? "720" : "240", why);
                if (pc.HalfRate) Put(a, "GT5_SPEED", "30", "tune.why.speed");
            }
            else
            {
                int want = ScreenLines(pc, gt), now = Lines(Cur(cur, "LD_RES_TARGET"));
                // A strong card drawing above the screen's size on purpose keeps that.
                if (now > want && gt >= 3 && step == 0) want = now;
                // On Automatic the game itself goes by what it measures.
                string res = Cur(cur, "LD_RES_TARGET");
                if (res != "auto") Put(a, "LD_RES_TARGET", res == "1080" && want == 1080 ? res : LinesValue(want), "tune.why.res");
                // Automatic: 60, and more where the PC holds it. A chosen 60 stays, and so does more than that, unless
                // detail has to go down first.
                string sp = Cur(cur, "GT5_SPEED");
                if ((step > 0 && sp != "60") || sp == "" || sp == "30") Put(a, "GT5_SPEED", "", "tune.why.speed60");
            }
            // Anti-aliasing. Vulkan: SMAA, on a card with time for it.
            if (pc.Vulkan)
            {
                string aa = Cur(cur, "LD_AA");
                if (aa == "" && gt >= 2) Put(a, "LD_AA", "smaa", "tune.why.aa");
                else if (aa == "smaa" && gt == 0) Put(a, "LD_AA", "", "tune.why.aaoff");
            }
            else
            {
                string aa = Cur(cur, "LD_AA"), to = aa, aw = "tune.why.aa";
                bool dl = aa.StartsWith("dlss") || aa == "dlaa", fs = aa.StartsWith("fsr");
                if ((dl && !pc.DlssReady) || (fs && !pc.FsrReady)) to = gt >= 1 ? "smaa" : "";
                int lines = Lines(a.Want.ContainsKey("LD_RES_TARGET") ? a.Want["LD_RES_TARGET"] : "");
                if (lines >= 2160 && gt == 3 && step < 3 && (pc.DlssReady || pc.FsrReady))
                { to = pc.DlssReady ? "dlss_q" : "fsr_q"; aw = "tune.why.upscale"; }
                else if (gt == 0) { if (to == "smaa" || to == "dlaa" || to == "fsr_aa") { to = ""; aw = "tune.why.aaoff"; } }
                else if (gt == 1) { if (to == "dlaa" || to == "fsr_aa") to = "smaa"; }
                else if (to == "") to = "smaa";
                Put(a, "LD_AA", to, to == "" ? "tune.why.aaoff" : aw);
            }
            // Frame generation: fills the 30 fps game back up to 60 on a card with time to spare; only in replays on a
            // fast screen; off on a card that has no time for it.
            string fg = Cur(cur, "LD_FRAMEGEN"), fto = fg, fw = "";
            if (step >= 3 && pc.HalfRate && gt >= 2) { fto = "1"; fw = "tune.why.fg"; }
            else if (gt <= 1 && fg != "") { fto = ""; fw = "tune.why.fgoff"; }
            else if (fg == "" && step == 0 && gt >= 3 && pc.ScreenHz >= 100) { fto = "replay"; fw = "tune.why.fgreplay"; }
            if (fto != fg) Put(a, "LD_FRAMEGEN", fto, fw);
        }

        // 1. From the PC's parts alone.
        public static TuneAdvice Guess(TunePc pc, Func<string, string> cur)
        {
            var a = new TuneAdvice();
            int ct = CpuTier(pc), gt = GpuTier(pc);
            int step = ct == 0 ? 3 : ct == 1 ? 2 : ct == 2 ? 1 : 0;
            string why = step > 0 ? "tune.why.cpu" : "tune.why.fast";
            if (gt == 0 && step < 3) { step = 3; why = "tune.why.gpu"; }
            else if (gt == 1 && step < 1) { step = 1; why = "tune.why.gpu"; }
            WithStep(a, pc, cur, step, gt, why);
            if (pc.AutoDetailOk) Put(a, "GT5_AUTO_DETAIL", "1", "tune.why.auto");
            return a;
        }

        // What set the pace on the drive: cpu, gpu, both, none, unclear; "" when there is too little to tell.
        public static string Limit(TuneRun r, out bool room)
        {
            room = false;
            if (r == null || !r.Signal || r.Windows < 4) return "";
            bool holds = r.Ratio >= 0.97 && r.LowRatio >= 0.9;
            bool cpu = r.Busiest >= 85 || r.Whole >= 0.85;
            bool gpu = r.GpuWait >= 0.15;
            if (holds)
            {
                room = r.Half ? r.Busiest >= 0 && r.Busiest < 45 && r.Whole < 0.45 && r.LowRatio >= 0.95
                              : r.Busiest >= 0 && r.Busiest < 65 && r.Whole < 0.6 && r.LowRatio >= 0.95;
                if (r.GpuWait >= 0.10) room = false;
                return "none";
            }
            if (cpu && gpu) return "both";
            if (gpu) return "gpu";
            if (cpu) return "cpu";
            // Nothing waits for the card, and no thread is at its limit: the game's threads hand work to each other, so
            // the processor is still what it waits for.
            if (r.GpuWait >= 0 && r.GpuWait < 0.05) return "cpu";
            return "unclear";
        }

        static readonly int[] ResSteps = { 240, 360, 480, 540, 720, 1080, 1440, 2160, 2880 };

        // 2. From the last drive: one step towards what it needs. Null when the drive says nothing (too short).
        public static TuneAdvice Refine(TunePc pc, TuneRun r, Func<string, string> cur)
        {
            bool room;
            string limit = Limit(r, out room);
            if (limit == "") return null;
            var a = new TuneAdvice { Limit = limit, Room = room };
            int gt = GpuTier(pc);
            int step = StepOf(Cur(cur, "GT5_DETAIL"));
            if (step < 0) step = 1;   // Custom: about Lighter
            string aa = Cur(cur, "LD_AA");
            int lines = Lines(Cur(cur, "LD_RES_TARGET"));
            if (limit == "cpu" || limit == "both" || limit == "unclear")
            {
                if (step == 4) a.Tips.Add("tune.tip.cars");                     // 1999 is a look: left as it is
                else if (step < 3)
                {
                    int n = r.Ratio < 0.75 && step < 2 ? 2 : 1;
                    WithStep(a, pc, cur, Math.Min(3, step + n), gt, "tune.why.cpu.measured");
                }
                else a.Tips.Add("tune.tip.cars");
                if (pc.AutoDetailOk && Cur(cur, "GT5_AUTO_DETAIL") != "1") Put(a, "GT5_AUTO_DETAIL", "1", "tune.why.auto");
                if (step < 3 && a.Tips.IndexOf("tune.tip.cars") < 0 && r.Ratio < 0.75) a.Tips.Add("tune.tip.cars");
            }
            if (limit == "gpu" || (limit == "both" && step >= 3))
            {
                string w = "tune.why.gpu.measured";
                bool dlssOk = pc.DlssReady && !pc.Vulkan, fsrOk = pc.FsrReady && !pc.Vulkan;
                if (!pc.Vulkan && aa == "dlaa" && dlssOk) Put(a, "LD_AA", "dlss_q", w);
                else if (!pc.Vulkan && aa == "fsr_aa" && fsrOk) Put(a, "LD_AA", "fsr_q", w);
                else if (lines > 1080 && step < 3)
                {
                    int i = Array.IndexOf(ResSteps, lines);
                    Put(a, "LD_RES_TARGET", LinesValue(i > 0 ? ResSteps[i - 1] : 1080), w);
                }
                else if ((aa == "" || aa == "smaa") && (dlssOk || fsrOk)) Put(a, "LD_AA", dlssOk ? "dlss_q" : "fsr_q", w);
                else if (!pc.Vulkan && (aa.EndsWith("_q") || aa.EndsWith("_b")) && (aa.StartsWith("dlss") ? dlssOk : fsrOk))
                    Put(a, "LD_AA", aa.Substring(0, aa.Length - 1) + (aa.EndsWith("_q") ? "b" : "p"), w);
                else if (aa == "smaa") Put(a, "LD_AA", "", w);
                else if (Cur(cur, "LD_FRAMEGEN") == "1" && !(step >= 3 && pc.HalfRate)) Put(a, "LD_FRAMEGEN", "", "tune.why.fgoff");
                else if (step < 3) WithStep(a, pc, cur, 3, gt, w);
                else a.Tips.Add("tune.tip.res");
            }
            if (limit == "none" && room)
            {
                // From Very light up is 60 fps at 1080p: four times the drawing, only for a card that has it.
                if (step >= 1 && step <= 2 || (step == 3 && gt >= 2)) WithStep(a, pc, cur, step - 1, gt, "tune.why.more");
                else if (step == 0)
                {
                    int want = ScreenLines(pc, gt);
                    bool cardFree = r.GpuWait >= 0 && r.GpuWait < 0.05;
                    if (lines < want && cardFree && Cur(cur, "LD_RES_TARGET") != "auto") Put(a, "LD_RES_TARGET", LinesValue(want), "tune.why.res");
                    else if (aa == "" && cardFree) Put(a, "LD_AA", "smaa", "tune.why.aa");
                }
            }
            return a;
        }

        // Undo's file (GT5\..\.gt5\tune-undo.txt): a line per setting Apply may write, tab separated: its name, its value
        // before the window's first Apply, and the value Apply left.
        public static string UndoText(IEnumerable<string> keys, Func<string, string> before, Func<string, string> after, string when)
        {
            var sb = new StringBuilder("# GT5 launcher: the settings before Find my best settings, " + when + " (name, before, after)\r\n");
            foreach (string k in keys) sb.Append(k).Append('\t').Append(before(k) ?? "").Append('\t').Append(after(k) ?? "").Append("\r\n");
            return sb.ToString();
        }

        // The values before, from Undo's file (a second Apply in the same window keeps them).
        public static Dictionary<string, string> UndoBefore(IEnumerable<string> lines)
        {
            var d = new Dictionary<string, string>();
            foreach (string raw in lines)
            {
                if (raw.StartsWith("#")) continue;
                string[] f = raw.TrimEnd('\r').Split('\t');
                if (f.Length >= 2 && f[0] != "") d[f[0]] = f[1];
            }
            return d;
        }

        // What Undo puts back: each setting as it was before, except one changed since Apply (on a page here or in the
        // game's menu), which stays as it is now (kept lists those). The Detail step always goes back: the launcher then
        // works out again whether it still holds. A file with no "after" values (the first launcher with this window)
        // puts everything back.
        public static List<KeyValuePair<string, string>> UndoPlan(IEnumerable<string> lines, ICollection<string> keys,
                                                                   Func<string, string> now, List<string> kept)
        {
            var l = new List<KeyValuePair<string, string>>();
            foreach (string raw in lines)
            {
                if (raw.StartsWith("#")) continue;
                string[] f = raw.TrimEnd('\r').Split('\t');
                if (f.Length < 2 || !keys.Contains(f[0])) continue;
                if (f.Length >= 3 && f[0] != "GT5_DETAIL" && (now(f[0]) ?? "") != f[2])
                {
                    if (kept != null) kept.Add(f[0]);
                    continue;
                }
                l.Add(new KeyValuePair<string, string>(f[0], f[1]));
            }
            return l;
        }

        // The list: every suggested value that differs from what is set now, in the order of Keys.
        public static List<TuneChange> Changes(TuneAdvice a, Func<string, string> cur)
        {
            var l = new List<TuneChange>();
            if (a == null) return l;
            foreach (string k in Keys)
            {
                string to;
                if (!a.Want.TryGetValue(k, out to)) continue;
                string from = Cur(cur, k);
                if (from == to) continue;
                l.Add(new TuneChange { Key = k, From = from, To = to, Why = a.Why[k] });
            }
            return l;
        }
    }

    // The last drive's numbers from the game's own log (GT5\logs\play.err): only the stretches the game called
    // driving ([pad] ... "the game is driving" until "not driving" or "the race is paused"), the first 5-second line
    // of each left out (it holds the moments before).
    static class TuneLog
    {
        const RegexOptions I = RegexOptions.CultureInvariant;
        static readonly Regex Fps = new Regex(@"^\[fps\] (\d+(?:\.\d+)?) \(", I);
        static readonly Regex Thr = new Regex(@"^\[threads\] 5 s.*whole game (\d+) of (\d+), busiest thread: .*?(\d+)\s*$", I);
        static readonly Regex ThrHead = new Regex(@"^\[threads\] every 5 s:.*?(\d+) cores here", I);
        static readonly Regex Ft = new Regex(@"^\[frame-time\] 5 s: (\d+) presents;.*waiting for the graphics card: (\d+(?:\.\d+)?) ms a present at presents, (\d+(?:\.\d+)?) ms in (\d+) other flushes", I);
        static readonly Regex Bench = new Regex(@"^\[benchmark\] frames rendered: \d+ in (\d+(?:\.\d+)?) seconds \((\d+(?:\.\d+)?) fps\); slowest 1 %: (\d+(?:\.\d+)?) fps", I);
        static readonly Regex Gpu = new Regex(@"^\[gpu\] (.+?), \d+ MB of its own memory", I);

        static double D(string s) { return double.Parse(s, CultureInfo.InvariantCulture); }
        static double Median(List<double> l)
        {
            if (l.Count == 0) return -1;
            var c = new List<double>(l); c.Sort();
            return c.Count % 2 == 1 ? c[c.Count / 2] : (c[c.Count / 2 - 1] + c[c.Count / 2]) / 2;
        }

        public static TuneRun Read(IEnumerable<string> lines)
        {
            var r = new TuneRun();
            bool driving = false, half = false;
            int skipF = 0, skipT = 0, skipG = 0, halfN = 0;
            var fps = new List<double>(); var ratio = new List<double>(); var busy = new List<double>();
            var whole = new List<double>(); var wait = new List<double>();
            double benchS = 0, benchF = 0, benchLow = double.MaxValue;
            int cores = 0;
            foreach (string raw in lines)
            {
                if (raw.Length < 5 || raw[0] != '[') continue;
                string l = raw.TrimEnd('\r');
                Match m;
                if (l.StartsWith("[pad] t=", StringComparison.Ordinal))
                {
                    if (l.EndsWith("the game is driving", StringComparison.Ordinal)) { r.Signal = true; driving = true; skipF = skipT = skipG = 1; }
                    else if (l.EndsWith("not driving", StringComparison.Ordinal)) { r.Signal = true; driving = false; }
                    else if (l.EndsWith("the race is paused", StringComparison.Ordinal)) driving = false;
                    else if (l.EndsWith("the race runs", StringComparison.Ordinal) && r.Signal && !driving) { driving = true; skipF = skipT = skipG = 1; }
                    continue;
                }
                if (l.StartsWith("[frame-rate] ", StringComparison.Ordinal)) { half = l.Contains("30 fps"); continue; }
                if ((m = Gpu.Match(l)).Success) { r.GpuName = m.Groups[1].Value; continue; }
                if ((m = ThrHead.Match(l)).Success) { cores = int.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture); continue; }
                if ((m = Bench.Match(l)).Success)
                {
                    double s = D(m.Groups[1].Value);
                    if (l.Contains("| driving") && s >= 20)
                    {
                        benchF += D(m.Groups[2].Value) * s; benchS += s;
                        benchLow = Math.Min(benchLow, D(m.Groups[3].Value));
                    }
                    continue;
                }
                if (!driving) continue;
                if ((m = Fps.Match(l)).Success)
                {
                    if (skipF > 0) { skipF--; continue; }
                    double f = D(m.Groups[1].Value);
                    fps.Add(f); ratio.Add(f / (half ? 29.97 : 59.94));
                    if (half) halfN++;
                }
                else if ((m = Thr.Match(l)).Success)
                {
                    if (skipT > 0) { skipT--; continue; }
                    double all = D(m.Groups[2].Value);
                    if (all > 0) whole.Add(D(m.Groups[1].Value) / all);
                    busy.Add(D(m.Groups[3].Value));
                }
                else if ((m = Ft.Match(l)).Success)
                {
                    if (skipG > 0) { skipG--; continue; }
                    double n = D(m.Groups[1].Value);
                    if (n > 0) wait.Add(Math.Min(1.0, (D(m.Groups[2].Value) * n + D(m.Groups[3].Value)) / 5000.0));
                }
            }
            r.Windows = fps.Count;
            r.Cores = cores;
            r.Half = fps.Count > 0 && halfN * 2 > fps.Count;
            if (fps.Count > 0)
            {
                // The middle value, not the mean: a loading hitch or a replay's first seconds don't pull it down.
                r.Fps = Median(fps);
                r.Ratio = Median(ratio);
                var sorted = new List<double>(fps); sorted.Sort();
                var rsorted = new List<double>(ratio); rsorted.Sort();
                int k = (int)Math.Floor(0.1 * (sorted.Count - 1));
                r.Low = sorted[k]; r.LowRatio = rsorted[k];
            }
            if (benchS >= 20)
            {
                double aim = r.Half ? 29.97 : 59.94;
                r.Bench = true;
                r.Fps = benchF / benchS; r.Low = benchLow;
                r.Ratio = r.Fps / aim; r.LowRatio = r.Low / aim;
                if (r.Windows < 4) r.Windows = (int)(benchS / 5);
            }
            r.Busiest = Median(busy);
            r.Whole = Median(whole);
            r.GpuWait = Median(wait);
            return r;
        }

        // The log as it is now (the game may still be writing it).
        public static TuneRun ReadFile(string path)
        {
            try
            {
                if (!File.Exists(path)) return null;
                var lines = new List<string>();
                using (var fs = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                using (var sr = new StreamReader(fs, Encoding.UTF8))
                {
                    string l;
                    while ((l = sr.ReadLine()) != null) if (l.StartsWith("[", StringComparison.Ordinal)) lines.Add(l);
                }
                return Read(lines);
            }
            catch { return null; }
        }
    }

    // This PC's parts, read without starting anything (registry, DXGI, the display settings).
    static class TuneProbe
    {
        [ComImport, Guid("770aae78-f26f-4dba-a829-253c83d1b387"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IDXGIFactory1
        {
            void SetPrivateData(); void SetPrivateDataInterface(); void GetPrivateData(); void GetParent();
            void EnumAdapters(); void MakeWindowAssociation(); void GetWindowAssociation(); void CreateSwapChain(); void CreateSoftwareAdapter();
            [PreserveSig] int EnumAdapters1(uint index, out IDXGIAdapter1 adapter);
        }
        [ComImport, Guid("29038f61-3839-4626-91fd-086879011a05"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IDXGIAdapter1
        {
            void SetPrivateData(); void SetPrivateDataInterface(); void GetPrivateData(); void GetParent();
            void EnumOutputs(); void GetDesc(); void CheckInterfaceSupport();
            [PreserveSig] int GetDesc1(out AdapterDesc1 desc);
        }
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct AdapterDesc1
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string Description;
            public uint VendorId, DeviceId, SubSysId, Revision;
            public UIntPtr DedicatedVideoMemory, DedicatedSystemMemory, SharedSystemMemory;
            public uint LuidLow; public int LuidHigh; public uint Flags;
        }
        [DllImport("dxgi.dll")] static extern int CreateDXGIFactory1(ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out IDXGIFactory1 factory);
        [DllImport("kernel32.dll")] static extern bool IsProcessorFeaturePresent(int feature);
        [DllImport("kernel32.dll", SetLastError = true)] static extern bool GetLogicalProcessorInformationEx(int relation, IntPtr buffer, ref int length);
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct DevMode
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmDeviceName;
            public short dmSpecVersion, dmDriverVersion, dmSize, dmDriverExtra;
            public int dmFields, dmPositionX, dmPositionY, dmDisplayOrientation, dmDisplayFixedOutput;
            public short dmColor, dmDuplex, dmYResolution, dmTTOption, dmCollate;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string dmFormName;
            public short dmLogPixels;
            public int dmBitsPerPel, dmPelsWidth, dmPelsHeight, dmDisplayFlags, dmDisplayFrequency;
            public int dmICMMethod, dmICMIntent, dmMediaType, dmDitherType, dmReserved1, dmReserved2, dmPanningWidth, dmPanningHeight;
        }
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool EnumDisplaySettings(string device, int mode, ref DevMode dm);

        // monitor: PS3_MONITOR (the n of \\.\DISPLAYn), "" = the main screen.
        public static TunePc Read(string monitor)
        {
            var pc = new TunePc();
            try
            {
                using (var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0"))
                    if (k != null)
                    {
                        pc.Cpu = Regex.Replace(Convert.ToString(k.GetValue("ProcessorNameString")) ?? "", @"\s+", " ").Trim();
                        object mhz = k.GetValue("~MHz");
                        if (mhz is int) pc.Mhz = (int)mhz;
                    }
            }
            catch { }
            pc.Threads = Environment.ProcessorCount;
            pc.Cores = Cores();
            try { pc.Avx2 = IsProcessorFeaturePresent(40); } catch { pc.Avx2 = true; }   // PF_AVX2_INSTRUCTIONS_AVAILABLE
            ReadGpu(pc);
            ReadScreen(pc, monitor);
            return pc;
        }

        // Physical cores: one RelationProcessorCore record each.
        static int Cores()
        {
            int len = 0;
            try
            {
                GetLogicalProcessorInformationEx(0, IntPtr.Zero, ref len);
                if (len <= 0) return 0;
                IntPtr buf = Marshal.AllocHGlobal(len);
                try
                {
                    if (!GetLogicalProcessorInformationEx(0, buf, ref len)) return 0;
                    int n = 0, off = 0;
                    while (off + 8 <= len)
                    {
                        int size = Marshal.ReadInt32(buf, off + 4);
                        if (size <= 0) break;
                        if (Marshal.ReadInt32(buf, off) == 0) n++;
                        off += size;
                    }
                    return n;
                }
                finally { Marshal.FreeHGlobal(buf); }
            }
            catch { return 0; }
        }

        // The card with the most memory of its own (the one games run on); GT5_LAUNCHER_GPU (testing) names one.
        static void ReadGpu(TunePc pc)
        {
            string test = Environment.GetEnvironmentVariable("GT5_LAUNCHER_GPU");
            if (!string.IsNullOrEmpty(test)) { pc.Gpu = test; return; }
            try
            {
                var iid = typeof(IDXGIFactory1).GUID;
                IDXGIFactory1 f;
                if (CreateDXGIFactory1(ref iid, out f) != 0 || f == null) return;
                long best = -1;
                for (uint i = 0; i < 16; i++)
                {
                    IDXGIAdapter1 a;
                    if (f.EnumAdapters1(i, out a) != 0 || a == null) break;
                    AdapterDesc1 d;
                    if (a.GetDesc1(out d) == 0 && (d.Flags & 2) == 0 && !string.IsNullOrEmpty(d.Description) &&
                        d.Description.IndexOf("Basic Render", StringComparison.OrdinalIgnoreCase) < 0)
                    {
                        long mem = (long)d.DedicatedVideoMemory.ToUInt64();
                        if (mem > best) { best = mem; pc.Gpu = d.Description.Trim(); pc.VramMb = (int)(mem / (1024 * 1024)); }
                    }
                    Marshal.ReleaseComObject(a);
                }
                Marshal.ReleaseComObject(f);
            }
            catch { }
        }

        static void ReadScreen(TunePc pc, string monitor)
        {
            try
            {
                var s = Screens.Chosen(monitor);
                pc.ScreenW = s.W; pc.ScreenH = s.H; pc.ScreenHz = s.Hz;
            }
            catch { }
        }
    }
}
