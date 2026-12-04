// GT5 Course Maker: a track editor for the Gran Turismo 5 PC recompilation.
// Built on your PC by coursemaker\build-coursemaker.ps1 with the C# compiler that comes with Windows
// (.NET Framework 4), so nothing prebuilt is downloaded. C# 5 only: that is what that compiler takes.
//
//   GT5CourseMaker.exe [track.gt5track]     open the editor (with that track)
//   --game <folder>                         the GT5 folder (with hdd0 in it), when it isn't next to the program
//   --screenshot <folder>                   pictures of the window in a few states, as PNG, then exit
//   --selftest <file>                       checks of the game's files, the road editing and the preview, written to <file>
//   --write-test                            with --selftest: also replace and add tracks in the --game folder (a copy!)
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;

[assembly: AssemblyTitle("GT5 Course Maker")]
[assembly: AssemblyProduct("Gran Turismo 5 PC recompilation")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace Gt5CourseMaker
{
    static class Program
    {
        public const string Version = "1.0";
        public static bool Screenshot;
        [DllImport("user32.dll")] static extern bool SetProcessDpiAwarenessContext(IntPtr value);

        [STAThread]
        static void Main(string[] args)
        {
            // As the launcher: DPI-unaware with GDI scaling, so the whole window follows the screen's scaling with sharp text.
            try { SetProcessDpiAwarenessContext(new IntPtr(-5)); } catch { }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Thread.CurrentThread.CurrentCulture = System.Globalization.CultureInfo.CurrentCulture;

            string open = null, game = null, shots = null, selftest = null;
            for (int i = 0; i < args.Length; i++)
            {
                string a = args[i];
                if (a == "--game" && i + 1 < args.Length) game = args[++i];
                else if (a == "--screenshot" && i + 1 < args.Length) shots = args[++i];
                else if (a == "--selftest" && i + 1 < args.Length) selftest = args[++i];
                else if (a == "--write-test") SelfTest.WriteToo = true;
                else if (!a.StartsWith("--")) open = a;
            }
            GameStore.Find(game);
            S.LoadLanguage(GameStore.Gt5Dir);

            if (selftest != null) { File.WriteAllText(selftest, SelfTest.Run(), new UTF8Encoding(false)); return; }
            if (shots != null)
            {
                Screenshot = true;
                var f = new MainForm(null);
                f.StartPosition = FormStartPosition.Manual; f.Location = new System.Drawing.Point(-6000, -6000);
                f.Size = new System.Drawing.Size(1360, 860);
                f.Show(); Application.DoEvents();
                f.SaveScreenshots(shots);
                f.Close();
                return;
            }

            Application.SetUnhandledExceptionMode(UnhandledExceptionMode.CatchException);
            Application.ThreadException += delegate(object s, ThreadExceptionEventArgs e)
            {
                try { CalmBox.Problem(Form.ActiveForm, string.Format(S.Get("err.general"), e.Exception.Message)); } catch { }
            };
            Application.Run(new MainForm(open));
        }
    }

    // The checks behind --selftest: plain text, one line each.
    static class SelfTest
    {
        public static bool WriteToo;
        static StringBuilder o;
        static int fails;
        static void Line(string what, bool ok) { if (!ok) fails++; o.Append(ok ? "ok    " : "FAIL  ").Append(what).Append("\r\n"); }
        static void Info(string what) { o.Append("info  ").Append(what).Append("\r\n"); }

        static bool Same(byte[] a, byte[] b)
        {
            if (a.Length != b.Length) return false;
            for (int i = 0; i < a.Length; i++) if (a[i] != b[i]) return false;
            return true;
        }
        static double RowGap(float[] a, float[] b)
        {
            double m = 0;
            for (int k = 0; k < 15; k++) m = Math.Max(m, Math.Abs(a[k] - b[k]));
            return m;
        }
        static double Across(float[] r) { double dx = r[9] - r[3], dz = r[11] - r[5]; return Math.Sqrt(dx * dx + dz * dz); }

        public static string Run()
        {
            o = new StringBuilder(); fails = 0;
            var inv = System.Globalization.CultureInfo.InvariantCulture;

            // The game's tracks: read, and written back unchanged, give the very same bytes; then the road tools on them.
            int seen = 0;
            foreach (var f in GameStore.Folders())
                foreach (var t in GameStore.Tracks(f))
                {
                    seen++;
                    string name = f.TitleId + "/" + t.Name;
                    try
                    {
                        string diff = PwyFormat.RoundTrip(t.Pwy);
                        Line(name + ": read and written back byte for byte" + (diff == null ? "" : " (" + diff + ")"), diff == null);
                        var p = PwyFormat.Read(t.Pwy);
                        var g = Generator.Build(p);
                        var st = g.Stats;
                        Info(string.Format(inv, "{0}: \"{1}\", {2} rows, {3} segments, {4} zones, {5} sections; length {6:0.0} m, {7} corners, longest straight {8:0.0} m, height difference {9:0.00} m, steepest {10:0.0} %, {11} checks",
                                           name, p.Title, p.Road.N, p.Road.Segments.Count, p.Road.Zones.Count, p.Sections.Count, st.Length, st.Corners, st.LongestStraight, st.HeightDiff, st.MaxGrade * 100, g.Issues.Count));
                        Info(string.Format(inv, "{0}: start {1:0.0} m, goal {2:0.0} m, road time {3:x8}, settings time {4:x8}, kind {5}, seed {6}, length type {7}, lengthy {8}",
                                           name, p.Road.StartDistance, p.Road.GoalDistance, p.Road.DateTime, p.StartDateTime, p.Circuit ? "circuit" : "point to point", p.Seed, p.LengthType, p.Lengthy));
                        Line(name + ": the length the file states matches its rows (" + p.Road.Length.ToString("0.0", inv) + " m)",
                             Math.Abs(p.Road.Cumulative()[p.Road.N - 1] - p.Road.Length) < 1.0);

                        // The project file keeps the road: written, read back, and turned into the game's bytes again.
                        string j1 = p.ToJson(st);
                        var p2 = TrackProject.FromJson(j1);
                        Line(name + ": project file with the road written and read back unchanged", p2.ToJson(st) == j1);
                        Line(name + ": the game file made from the project file is the same", Same(PwyFormat.BuildPlain(p), PwyFormat.BuildPlain(p2)));

                        // A pull of nothing leaves the road where it was.
                        int at = p.Road.N / 3;
                        var still = RoadEdit.Pull(p.Road, at, 0, 0, 250);
                        double worst = 0;
                        for (int i = 0; i < p.Road.N; i++) worst = Math.Max(worst, RowGap(p.Road.Rows[i], still.Rows[i]));
                        Line(string.Format(inv, "{0}: a pull of 0 m moves no point more than {1:0.000} m", name, worst), worst < 0.25);

                        // A real pull: the grabbed row moves, the far side doesn't, the road keeps its width, the loop stays closed.
                        float[] keep = (float[])p.Road.Rows[at].Clone();
                        var pulled = RoadEdit.Pull(p.Road, at, 60, -25, 250);
                        int far = (at + p.Road.N / 2) % p.Road.N;
                        double moved = Math.Sqrt(Math.Pow(pulled.Rows[at][6] - keep[6], 2) + Math.Pow(pulled.Rows[at][8] - keep[8], 2));
                        Line(string.Format(inv, "{0}: pull 65 m at row {1}: that row moved {2:0.0} m, the far side {3:0.000} m", name, at, moved, RowGap(pulled.Rows[far], p.Road.Rows[far])),
                             Math.Abs(moved - 65) < 1 && RowGap(pulled.Rows[far], p.Road.Rows[far]) < 1e-6);
                        Line(name + ": the original road is untouched by the pull", RowGap(p.Road.Rows[at], keep) == 0);
                        Line(string.Format(inv, "{0}: road width kept ({1:0.00} m before, {2:0.00} m after)", name, Across(keep), Across(pulled.Rows[at])),
                             Math.Abs(Across(keep) - Across(pulled.Rows[at])) < 0.05);
                        if (pulled.Closed) Line(name + ": the loop's last row is still its first", RowGap(pulled.Rows[0], pulled.Rows[pulled.N - 1]) == 0);
                        double L1 = pulled.Cumulative()[pulled.N - 1];
                        Line(string.Format(inv, "{0}: new length {1:0.0} m (was {2:0.0}), stored as {3:0.0}", name, L1, p.Road.Length, pulled.Length), Math.Abs(L1 - pulled.Length) < 0.01);
                        bool inside = pulled.StartDistance >= 0 && pulled.StartDistance <= pulled.Length + 1;
                        foreach (var b in pulled.SectionBounds) if (b < 0 || b > pulled.Length + 1) inside = false;
                        foreach (var z in pulled.Zones) if (z.Start > z.End + 0.01) inside = false;
                        Line(name + ": start, section boundaries and zones moved along with the road", inside);

                        // Pulled, written to the game's format and read back.
                        var q = p.Clone(); q.Road = pulled;
                        var back = PwyFormat.Parse(PwyFormat.BuildPlain(q));
                        Line(name + ": the pulled road written and read back", back.Road.N == pulled.N && RowGap(back.Road.Rows[at], pulled.Rows[at]) == 0 && back.Road.Length == pulled.Length);

                        // Lift and smooth.
                        var lifted = RoadEdit.Lift(p.Road, at, 8, 300);
                        Line(string.Format(inv, "{0}: lift 8 m: the row rose {1:0.00} m, its banking kept", name, lifted.Rows[at][7] - keep[7]),
                             Math.Abs(lifted.Rows[at][7] - keep[7] - 8) < 0.01 && Math.Abs((lifted.Rows[at][1] - lifted.Rows[at][13]) - (keep[1] - keep[13])) < 0.001);
                        var smooth = p.Road;
                        for (int k = 0; k < 20; k++) smooth = RoadEdit.Smooth(smooth, at, 200, 0.5);
                        Line(name + ": smoothing 20 times keeps every point a number", Finite(smooth));
                        // The game's rules (FORMAT.md): the track as stored, and after each kind of edit.
                        foreach (var pair in new[] { new KeyValuePair<string, StoredRoad>("as stored", p.Road), new KeyValuePair<string, StoredRoad>("pulled", pulled),
                                                     new KeyValuePair<string, StoredRoad>("lifted", lifted), new KeyValuePair<string, StoredRoad>("smoothed", smooth) })
                        {
                            var rb = RoadEdit.Check(RoadEdit.ForSave(pair.Value, p));
                            Line(name + ": the game's rules hold, " + pair.Key + (rb.Count == 0 ? "" : " (" + string.Join(" ", rb) + ")"), rb.Count == 0);
                        }

                        // The zip the install's helper takes.
                        string zip = Path.Combine(Path.GetTempPath(), "gt5cm-selftest-" + Guid.NewGuid().ToString("N") + ".zip");
                        try
                        {
                            TrackZip.Write(zip, p, g);
                            var z = TrackZip.Read(zip);
                            Line(name + ": the shared zip holds the same track", Same(PwyFormat.BuildPlain(z), PwyFormat.BuildPlain(p)));
                        }
                        finally { try { File.Delete(zip); } catch { } }
                    }
                    catch (Exception ex) { Line(name + ": " + ex.GetType().Name + " " + ex.Message, false); }
                }
            if (seen == 0) Info("no game tracks found (start with --game <GT5 folder>)");
            if (WriteToo) WriteTests();

            // A project without a road, written and read back.
            var pp = TrackProject.NewDefault(12345);
            pp.Title = "Test \"quotes\" \\ and \u00e9"; pp.Theme = "toscana"; pp.Circuit = false; pp.Weather = 2; pp.StartMinutes = 17 * 60 + 45;
            string a1 = pp.ToJson(null), a2 = TrackProject.FromJson(a1).ToJson(null);
            Line("project file: written and read back unchanged", a1 == a2);
            Line("project file: the time of day survives (17:45)", TrackProject.FromJson(a1).StartMinutes == 17 * 60 + 45);

            // The preview: the same seed gives the same track; lengths are what was asked; loops close; roads made from it.
            var ga = Generator.Build(TrackProject.NewDefault(99));
            var gb = Generator.Build(TrackProject.NewDefault(99));
            Line("preview: the same seed gives the same track", ga.N == gb.N && ga.Length == gb.Length && ga.Stats.Corners == gb.Stats.Corners);
            int runs = 0, bad = 0, crossing = 0, roadsBad = 0, worstSeed = 0; double worstErr = 0, worstRoad = 0;
            var sw = Stopwatch.StartNew();
            for (uint seed = 1; seed <= 300; seed++)
                foreach (bool circuit in new[] { true, false })
                {
                    var r = new Rng(seed * 31 + (circuit ? 1u : 2u));
                    var q = TrackProject.NewDefault(seed);
                    q.Circuit = circuit;
                    q.LengthType = (int)(r.Next() * Limits.LengthTypes); q.Lengthy = Math.Round(r.Next(), 2);
                    int n = Limits.MinSections + (int)(r.Next() * (Limits.MaxSections - Limits.MinSections + 1));
                    q.Sections.Clear();
                    for (int k = 0; k < n; k++) q.Sections.Add(new SectionParam { Curvy = r.Next(), Sharpness = r.Next(), Width = r.Next(), Bank = r.Next() });
                    q.Theme = Scenery.All[(int)(r.Next() * Scenery.All.Length)].Code;
                    runs++;
                    try
                    {
                        var g = Generator.Build(q);
                        double want = q.PreviewKm * 1000, err = Math.Abs(g.Length - want) / want;
                        if (err > worstErr) { worstErr = err; worstSeed = (int)seed; }
                        if (circuit && Math.Abs(g.X[g.N - 1] - g.X[0]) + Math.Abs(g.Y[g.N - 1] - g.Y[0]) > 0.5) bad++;
                        foreach (var iss in g.Issues) if (iss.Text == S.Get("chk.cross")) { crossing++; break; }
                        foreach (var c in g.Corners) if (double.IsNaN(c.X) || double.IsNaN(c.Radius)) bad++;
                        for (int i = 0; i < g.N; i++) if (double.IsNaN(g.X[i]) || double.IsNaN(g.Z[i])) { bad++; break; }
                        if (seed % 10 == 0)
                        {
                            // A road made from this preview: rows in order, the loop closed, the same length, the game's bytes and back.
                            var road = RoadEdit.FromPreview(g, q);
                            var qr = q.Clone(); qr.Road = RoadEdit.ForSave(road, q);
                            var g2 = Generator.Build(qr);
                            double rerr = Math.Abs(g2.Length - g.Length) / g.Length;
                            worstRoad = Math.Max(worstRoad, rerr);
                            bool ok = Finite(road) && rerr < 0.02 && (!road.Closed || RowGap(road.Rows[0], road.Rows[road.N - 1]) == 0)
                                      && qr.Road.SectionBounds.Count == q.Sections.Count - 1;
                            var back = PwyFormat.Parse(PwyFormat.BuildPlain(qr));
                            ok = ok && back.Road.N == qr.Road.N && back.Sections.Count == q.Sections.Count && back.Circuit == q.Circuit && back.Seed == q.Seed;
                            var rules = RoadEdit.Check(qr.Road);
                            if (rules.Count > 0) { ok = false; o.Append("      seed ").Append(seed).Append(": ").Append(string.Join(" ", rules)).Append("\r\n"); }
                            if (!ok) { roadsBad++; o.Append("      seed ").Append(seed).Append(circuit ? " circuit" : " point to point").Append(": road made from the preview is off\r\n"); }
                        }
                    }
                    catch (Exception ex) { bad++; o.Append("      seed ").Append(seed).Append(": ").Append(ex.GetType().Name).Append(' ').Append(ex.Message).Append("\r\n"); }
                }
            Line(string.Format(inv, "preview: {0} random tracks built, {1} broken, {2:0.0} ms each", runs, bad, sw.Elapsed.TotalMilliseconds / runs), bad == 0);
            Line(string.Format(inv, "preview: lengths within {0:0.00} % of the asked length (worst seed {1})", worstErr * 100, worstSeed), worstErr < 0.01);
            Line(string.Format(inv, "preview: roads made from 60 previews (the game's rules included), {0} off, lengths within {1:0.00} %", roadsBad, worstRoad * 100), roadsBad == 0);
            Info(string.Format("preview: {0} of {1} random tracks cross themselves", crossing, runs));
            o.Append(fails == 0 ? "all checks passed\r\n" : fails + " checks failed\r\n");
            return o.ToString();
        }

        // Saving into the game: over a track, and into a new place (with the install's helper). Only on a copy.
        static void WriteTests()
        {
            var folders = GameStore.Folders();
            if (folders.Count == 0) { Info("write: no game folder"); return; }
            var f = folders[0];
            var tracks = GameStore.Tracks(f);
            Info("write: track helper " + (CourseHelper.Available ? "found" : "not found"));
            string said;
            foreach (var t in tracks)
            {
                try
                {
                    var p = PwyFormat.Read(t.Pwy);
                    p.Title = p.Title + " (edited)";
                    p.Road = RoadEdit.Pull(p.Road, p.Road.N / 3, 60, -25, 250);
                    var outP = GameSave.ForGame(p, Generator.Build(p), f, t.Pwy);
                    int listed; string backups;
                    GameSave.Replace(outP, f, t.Slot, out listed, out backups);
                    var back = PwyFormat.Read(t.Pwy);
                    Line("write: " + t.Name + " replaced and read back the same", Same(PwyFormat.BuildPlain(back), PwyFormat.BuildPlain(outP)));
                    Line("write: a copy of the old " + t.Name + " kept", backups != null && Directory.GetFiles(backups, t.Name + "-*.pwy").Length > 0);
                    Line("write: both pictures written", File.Exists(GameStore.ThumbPath(f, t.Slot, "L")) && File.Exists(GameStore.ThumbPath(f, t.Slot, "M")));
                    if (listed == 0) Info("write: " + t.Name + " has no entry in this save's track list");
                    else if (CourseHelper.Available) Line("write: its entry in the game's track list brought up to date", listed == 1);
                    Line("write: no stray copies left in the course folder", Directory.GetFiles(f.CourseDir, "*.backup-*").Length == 0);
                }
                catch (Exception ex) { Line("write: replacing " + t.Name + ": " + ex.GetType().Name + " " + ex.Message, false); }
            }
            if (CourseHelper.Available)
            {
                try
                {
                    var q = TrackProject.NewDefault(777); q.Title = "Course Maker test"; q.Author = "selftest";
                    var outQ = GameSave.ForGame(q, Generator.Build(q), f, null);
                    int slot = GameSave.AddNew(outQ, f, out said);
                    Info("write: helper said: " + said.Replace("\r", "").Replace("\n", " / "));
                    Line("write: a new track added as course" + slot.ToString("0000"), slot > 0 && File.Exists(GameStore.PwyPath(f, slot)));
                    if (slot > 0)
                    {
                        var nb = PwyFormat.Read(GameStore.PwyPath(f, slot));
                        Line("write: the new track reads back the same", Same(PwyFormat.BuildPlain(nb), PwyFormat.BuildPlain(outQ)));
                    }
                }
                catch (Exception ex) { Line("write: adding a track: " + ex.GetType().Name + " " + ex.Message, false); }
                CourseHelper.Run(f, out said, "list");
                Info("write: the game's track list now: " + said.Replace("\r", "").Replace("\n", " / "));
            }
        }

        static bool Finite(StoredRoad r)
        {
            foreach (var row in r.Rows) foreach (var v in row) if (float.IsNaN(v) || float.IsInfinity(v)) return false;
            return true;
        }
    }
}
