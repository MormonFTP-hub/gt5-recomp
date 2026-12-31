// The cars the livery editor paints: the body of the car the player picked, out of the player's own disc. It is made once for each car, in
// GT5\liveries\.cars\<number>: gt5.exe writes the game's file there (race, from.txt: CarsPass.Fetch), livery_car.py makes of it what the editor
// shows (body), what the game shows (model) and car.txt, the name of the picture the game asks for on that car's paint.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // What car.txt says. No: it can't wear a livery.
    class PaintCar { public string Dir, Picture = ""; public bool No; }

    static class PaintCars
    {
        const string Made = "version 1", Of = "# Made from the game's files: ";
        public static string Root(Paths p) { return Path.Combine(p.Gt5, "liveries", ".cars"); }
        public static bool Good(string model) { return Regex.IsMatch(model ?? "", "^[0-9]{8}\\z"); }
        // The game files the lists of the cars are from: a car made from other ones (another version of the game, a mod in it) is made again.
        public static string From(Paths p)
        {
            try { string last = ""; foreach (string l in File.ReadLines(Path.Combine(p.Mods, "car_facts.txt"))) if (l.StartsWith(Of, StringComparison.Ordinal)) last = l.Substring(Of.Length).Trim(); return last; } catch { return ""; }
        }
        // null: not made yet, or from other files.
        public static PaintCar Find(Paths p, string model, string from)
        {
            if (!Good(model)) return null; string d = Path.Combine(Root(p), model);
            try
            {
                var l = File.ReadAllLines(Path.Combine(d, "car.txt")); if (l.Length < 2 || l[0] != Made || !File.Exists(Path.Combine(d, "body"))) return null; if (from != "" && File.ReadAllText(Path.Combine(d, "from.txt")).Trim() != from) return null;
                var c = new PaintCar { Dir = d, No = l[1].StartsWith("no ", StringComparison.Ordinal) }; if (c.No) return c; var m = Regex.Match(l[1], "^picture ([0-9A-F]{16})$"); if (!m.Success || !File.Exists(Path.Combine(d, "model"))) return null; c.Picture = m.Groups[1].Value; return c;
            }
            catch { return null; }
        }
        public static PaintBody Body(PaintCar c)
        {
            try { string f = Path.Combine(c.Dir, "body"); if (new FileInfo(f).Length > 24 << 20) return null; var b = PaintBody.Read(File.ReadAllBytes(f)); if (b != null) b.Code = Path.GetFileName(c.Dir); return b; } catch { return null; }
        }

        // The body of this car, on the window's thread; made first where it isn't there yet. Where that can't be done it says so, and nothing opens.
        public static void Get(Shell s, string model, string name, Action<PaintBody> then)
        {
            var A = s.A; var k = Find(A.P, model, From(A.P)); if (A.Look) { var b = k == null ? null : Body(k); then(b ?? PaintBody.Coupe()); return; }
            if (k != null) { Open(A, k, then, null); return; } if (!Good(model)) { A.Say(T.Get("le.unread")); return; } if (!A.Free()) return;
            var q = new PaintWait(); Layer l = null; bool gone = false; l = s.Sheet2(name, q, 520, -240, delegate { if (gone) return; gone = true; A.Cars.Pass.Stop(); });
            Make(A, new List<string> { model }, delegate { if (gone) return; k = Find(A.P, model, From(A.P)); if (k == null) { gone = true; s.Close(l); A.Say(T.Get("le.unread")); return; } Open(A, k, delegate (PaintBody b) { if (gone) return; gone = true; s.Close(l); then(b); }, delegate { if (gone) return; gone = true; s.Close(l); }); });
        }
        static void Open(Hub A, PaintCar k, Action<PaintBody> then, Action not)
        {
            if (k.No) { if (not != null) not(); A.Say(T.Get("le.cant")); return; }
            new Thread(delegate () { var b = Body(k); A.Later(delegate { if (b != null) { then(b); return; } try { File.Delete(Path.Combine(k.Dir, "car.txt")); } catch { } if (not != null) not(); A.Say(T.Get("le.unread")); }); }) { IsBackground = true }.Start();
        }
        // These cars, one after the other. then: whatever came of it.
        public static void Make(Hub A, List<string> models, Action then)
        {
            var need = models.FindAll(delegate (string m) { return Good(m) && !File.Exists(Path.Combine(Root(A.P), m, "race")); }); int at = 0; Action next = null;
            next = delegate
            {
                while (at < models.Count && !File.Exists(Path.Combine(Root(A.P), models[at], "race"))) at++; if (at >= models.Count) { then(); return; } string m = models[at++], race = Path.Combine(Root(A.P), m, "race");
                A.Saves.Ask("livery_car.py", new[] { m }, delegate (Answer a) { try { File.Delete(race); } catch { } next(); });
            };
            foreach (string m in models) try { string r = Path.Combine(Root(A.P), m, "race"), f = From(A.P); if (File.Exists(r) && f != "" && File.ReadAllText(Path.Combine(Root(A.P), m, "from.txt")).Trim() != f) { File.Delete(r); if (!need.Contains(m)) need.Add(m); } } catch { }
            if (need.Count == 0) { next(); return; } A.Cars.Pass.Fetch(need, next);
        }
        public static byte[] Png(BitmapSource b) { var e = new PngBitmapEncoder(); e.Frames.Add(BitmapFrame.Create(b)); using (var m = new MemoryStream()) { e.Save(m); return m.ToArray(); } }
    }

    // While a car is read from the disc: the outline of one is drawn, over and over.
    class PaintWait : FrameworkElement
    {
        static readonly Geometry Line = Geometry.Parse("M8,62 C10,51 22,46 46,43 C66,29 84,19 118,18 C150,17 168,26 188,41 C214,44 230,49 233,62 C234,69 230,72 224,72 L209,72 A23,23 0 0 0 163,72 L85,72 A23,23 0 0 0 39,72 L18,72 C10,72 7,69 8,62 Z M46,43 L188,41 M112,19 L116,42 M44,72 A18,18 0 1 0 80,72 A18,18 0 1 0 44,72 M168,72 A18,18 0 1 0 204,72 A18,18 0 1 0 168,72");
        readonly DateTime from = DateTime.UtcNow;
        public PaintWait() { Height = 170; Line.Freeze(); EventHandler tick = delegate { InvalidateVisual(); }; Loaded += delegate { CompositionTarget.Rendering -= tick; CompositionTarget.Rendering += tick; }; Unloaded += delegate { CompositionTarget.Rendering -= tick; }; }
        protected override void OnRender(DrawingContext dc)
        {
            const double Long = 330; double k = 1.55, t = Ui.Still ? 1.7 : (DateTime.UtcNow - from).TotalSeconds % 4.4, on = Math.Min(1, t / 2.4), off = Math.Max(0, (t - 3) / 1.4); on = on * on * (3 - 2 * on); off = off * off;
            dc.PushTransform(new TranslateTransform((ActualWidth - 241 * k) / 2, 4)); dc.PushTransform(new ScaleTransform(k, k)); dc.DrawGeometry(null, new Pen(Ui.Off, 1.6), Line);
            var p = new Pen(Ui.Red, 2) { StartLineCap = PenLineCap.Round, EndLineCap = PenLineCap.Round, DashCap = PenLineCap.Round }; double shown = Math.Max(0, on - off) * Long; if (shown > 0.5) { p.DashStyle = new DashStyle(new[] { shown / 2, 4 * Long / 2 }, -off * Long / 2); dc.DrawGeometry(null, p, Line); } dc.Pop(); dc.Pop();
        }
    }
}
