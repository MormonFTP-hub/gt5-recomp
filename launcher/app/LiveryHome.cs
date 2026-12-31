// The liveries' own page: each one on its car, and a new one for any car there is. A livery is a folder in GT5\liveries; one that is not worn lies
// in GT5\liveries\off (GT5TexPack leaves that out). Two kinds: layers on the car (PaintLayer.cs), and the older ones on a sheet the game has
// saved (LiveryEditor.cs), which a paint program can change too: the menu beside "New livery".
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    class Liveries
    {
        class One { public string Name, Dir, Car = ""; public bool On; public List<string> Hashes = new List<string>(); public BitmapSource Pic; public Car C; public bool Layers, Draft; public DateTime Time; public string File { get { return Path.GetFileName(Dir); } } }
        readonly Shell s; readonly Hub A; readonly StackPanel p = new StackPanel { Margin = new Thickness(4, 0, 12, 20) }; Layer l; bool closed; List<CarSheet> all; List<One> mine;
        Liveries(Shell s) { this.s = s; A = s.A; }
        public static void Open(Shell s) { new Liveries(s).Go(null, null); }

        // Which car a number in owners.txt or livery.json is: its model's (car/hq/<number>).
        public static Car Owner(Hub a, string number) { return string.IsNullOrEmpty(number) ? null : a.Cars.OfModel(number); }
        static string Root(Paths p) { return Path.Combine(p.Gt5, "liveries"); }
        // A folder for a new one: its name, as far as a folder can have it.
        public static string Room(Paths p, string name)
        {
            foreach (char c in Path.GetInvalidFileNameChars()) name = name.Replace(c, ' '); name = name.Trim(' ', '.'); if (name == "" || name.Equals("off", StringComparison.OrdinalIgnoreCase) || PaintDoc.Bad(name)) name = "Livery"; if (name.Length > 60) name = name.Substring(0, 60).Trim();
            string d = Path.Combine(Root(p), name); for (int i = 2; Directory.Exists(d) || Directory.Exists(Path.Combine(Root(p), "off", Path.GetFileName(d))); i++) d = Path.Combine(Root(p), name + " " + i); return d;
        }
        static List<One> Read(Paths p)
        {
            var o = new List<One>(); foreach (string d in PaintDraft.All(p)) { var v = PaintDoc.Read(d); if (v != null) o.Add(new One { Name = v.Title != "" ? v.Title : v.CarName, Dir = d, Layers = true, Draft = true, Car = v.Car, Time = DateTime.MaxValue }); }
            foreach (bool on in new[] { true, false })
            {
                string root = on ? Root(p) : Path.Combine(Root(p), "off");
                try
                {
                    if (Directory.Exists(root)) foreach (string d in Directory.GetDirectories(root))
                    {
                        string n = Path.GetFileName(d); if (n.StartsWith(".", StringComparison.Ordinal) || on && n.Equals("off", StringComparison.OrdinalIgnoreCase)) continue;
                        var x = new One { Name = n, Dir = d, On = on, Hashes = LivDoc.Of(d) }; string f = Path.Combine(d, "livery.json"); try { x.Time = File.GetLastWriteTimeUtc(f); } catch { }
                        x.Layers = PaintDoc.Is(d); var v = x.Layers ? PaintDoc.Read(d) : null; if (v != null) { x.Car = v.Car; if (v.Title != "") x.Name = v.Title; } else try { x.Car = ModTools.Str(ModTools.Json(PaintDoc.Json(d)), "car"); } catch { }
                        o.Add(x);
                    }
                }
                catch { }
            }
            o.Sort(delegate (One a, One b) { int n = b.Time.CompareTo(a.Time); return n != 0 ? n : string.Compare(a.Name, b.Name, StringComparison.CurrentCultureIgnoreCase); }); return o;
        }
        // The livery as it lies on its largest sheet, small. null: the game hasn't saved that texture here.
        static BitmapSource Look(One x, List<CarSheet> all)
        {
            if (x.Draft) { var d = PaintDoc.Read(x.Dir); var b = PaintBody.Coupe(); if (d == null) return null; d.Fit(new[] { b.Width, b.Height, b.Length }); return PaintStage.Card(d, b, 38, 672, 378); } if (x.Layers) return Pic(Path.Combine(x.Dir, "card.png")); CarSheet c = null; foreach (var y in all) if (x.Hashes.Contains(y.Hash) && (c == null || (long)y.W * y.H > (long)c.W * c.H)) c = y;
            if (c == null) return null; if (x.Car == "") x.Car = c.Car; try { var d = new LivDoc(x.Dir, c); d.Load(); return Look(d); } catch { return null; }
        }
        static BitmapSource Pic(string f) { try { return new FileInfo(f).Length > 20 << 20 ? null : PaintDoc.Decode(File.ReadAllBytes(f), 672, 4200000); } catch { return null; } }
        static BitmapSource Look(LivDoc d)
        {
            const int Most = 256; double k = Math.Min(1, (double)Most / Math.Max(d.Sheet.W, d.Sheet.H)); int w = Math.Max(1, (int)(d.Sheet.W * k)), h = Math.Max(1, (int)(d.Sheet.H * k)); var v = new DrawingVisual();
            using (var dc = v.RenderOpen()) { dc.DrawImage(d.Sheet.Small(), new Rect(0, 0, w, h)); dc.DrawImage(d.Render(w, h), new Rect(0, 0, w, h)); }
            var b = new RenderTargetBitmap(w, h, 96, 96, PixelFormats.Pbgra32); b.Render(v); b.Freeze(); return b;
        }

        // A livery on the car: any other one of the same car (the older kind: with the same textures) comes off.
        // The names of those ("": none), or null when a folder could not be moved.
        public static string Wear(Paths p, string dir)
        {
            string root = Root(p), off = Path.Combine(root, "off"); var me = LivDoc.Of(dir); var names = new List<string>(); var it = PaintDoc.Is(dir) ? PaintDoc.Read(dir) : null;
            try
            {
                foreach (var x in Read(p)) if (x.On && !Same(x.Dir, dir) && (it != null ? x.Layers && x.Car == it.Car : !x.Layers && x.Hashes.Exists(me.Contains))) { Move(x.Dir, off); names.Add(x.Name); }
                if (Same(Path.GetDirectoryName(dir), off)) Move(dir, root); return string.Join(", ", names.ToArray());
            }
            catch { return null; }
        }
        public static string Done(string off) { return T.Get("le.done") + (off == "" ? "" : " " + string.Format(T.Get("le.cameoff"), off)); }
        static bool Same(string a, string b) { return string.Equals(Path.GetFullPath(a).TrimEnd('\\'), Path.GetFullPath(b).TrimEnd('\\'), StringComparison.OrdinalIgnoreCase); }
        static void Move(string dir, string to) { Directory.CreateDirectory(to); string n = Path.GetFileName(dir), d = Path.Combine(to, n); int k = 2; while (Directory.Exists(d)) d = Path.Combine(to, n + " " + k++); Directory.Move(dir, d); }

        // -- the page --
        void Go(List<CarSheet> sheets, List<One> made)
        {
            A.Cars.Want(); var drop = new Border { Background = Ui.None, AllowDrop = true, Child = new Scroll(p) }; l = s.Sheet2(T.Get("mk.liveries"), drop, 1048, 640, delegate { closed = true; });
            DragEventHandler over = delegate (object o, DragEventArgs e) { e.Effects = e.Data.GetDataPresent(DataFormats.FileDrop) ? DragDropEffects.Copy : DragDropEffects.None; e.Handled = true; }; drop.DragEnter += over; drop.DragOver += over;
            drop.Drop += delegate (object o, DragEventArgs e) { e.Handled = true; var f = e.Data.GetData(DataFormats.FileDrop) as string[]; if (f != null && f.Length > 0) A.Later(delegate { PaintPost.Take(s, f[0], Come); }); }; double was = 0; p.SizeChanged += delegate { if (mine == null || mine.Count == 0 || Math.Abs(p.ActualWidth - was) < 1) return; was = p.ActualWidth; if (Ui.Still) Fill(); else A.Later(delegate { if (!closed) Fill(); }); };
            if (sheets != null) { all = sheets; mine = made; Fill(); return; }
            Again();
        }
        void Again()
        {
            var ui = SynchronizationContext.Current; string gt5 = A.P.Gt5; var paths = A.P;
            if (A.Look || ui == null) { all = CarSheet.All(gt5); mine = Read(paths); foreach (var x in mine) x.Pic = Look(x, all); Fill(); return; }
            var t = new Thread(delegate () { var a = CarSheet.All(gt5); var m = Read(paths); foreach (var x in m) x.Pic = Look(x, a); ui.Post(delegate { if (closed) return; all = a; mine = m; Fill(); }, null); }) { IsBackground = true };
            t.SetApartmentState(ApartmentState.STA); t.Start();
        }
        bool Collects { get { return A.S.Get("PS3_TEX_DUMP") == "1"; } }
        void Collect(bool on) { A.S.Set("PS3_TEX_DUMP", on ? "1" : ""); A.Save(); }

        void Fill()
        {
            int mark = Kept.Of(s, p); p.Children.Clear(); bool none = mine.Count == 0; var more = new IconBtn(Ui.Dots, T.Get("more"), 38, null) { Margin = new Thickness(8, 0, 0, 0) }; var make = new Btn(T.Get("le.new"), Look2.Main, New);
            var take = new Btn(T.Get("b.open"), Look2.Plain, null) { Margin = new Thickness(0, 0, 8, 0) }; take.Click += delegate { Rect r = Ui.Where(take, s); s.OpenMenu(new Rect(r.Right - 240, r.Top, 240, r.Height), 240, new[] { new Entry(T.Get("rm.load"), delegate { string f = Files2.One(T.Get("m.livery") + "|" + PaintPost.Files); if (f != null) PaintPost.Take(s, f, Come); }), new Entry(T.Get("rm.paste"), delegate { PaintPost.Paste(s, Come); }) }); };
            more.Click += delegate { Rect r = Ui.Where(more, s); s.OpenMenu(new Rect(r.Right - 240, r.Top, 240, r.Height), 240, new[] { new Entry(T.Get("le.program"), Program) }); };
            if (none)
            {
                p.Children.Add(new PaintShow { MaxWidth = 1000, Height = 384, Margin = new Thickness(0, 10, 0, 24) });
                var two = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Center }; two.Children.Add(take); two.Children.Add(make); two.Children.Add(more); p.Children.Add(two); s.Settle(); s.PutFirst(p); return;
            }
            var top = new DockPanel { Margin = new Thickness(0, 0, 0, 14), LastChildFill = false }; DockPanel.SetDock(more, Dock.Right); DockPanel.SetDock(make, Dock.Right); DockPanel.SetDock(take, Dock.Right); top.Children.Add(more); top.Children.Add(make); top.Children.Add(take); top.Children.Add(CarCard.Head(T.Get("le.yours"))); p.Children.Add(top);
            var w = new WrapPanel { Margin = new Thickness(0, 0, -12, 0) }; double wide = Wide(p); foreach (var x in mine) w.Children.Add(Card(x, wide)); p.Children.Add(w); s.Settle(); Kept.Back(s, p, mark);
        }

        // -- a livery of layers --
        void New() { CarBook.Open(s, T.Get("le.new"), OwnCars.Theirs, delegate (Car c) { Paint(new PaintDoc { Car = c.Model, CarName = c.Full }); }); }
        void Paint(PaintDoc d) { Paint(d, null); }
        void Paint(PaintDoc d, string draft)
        {
            PaintCars.Get(s, d.Car, d.CarName, delegate (PaintBody b)
            {
                d.Fit(new[] { b.Width, b.Height, b.Length }); d.Size = new[] { b.Width, b.Height, b.Length }; bool kept = false;
                PaintEditor e = null; e = new PaintEditor(s, d, b) { Draft = draft, Saved = delegate { kept = true; Worn(d.Dir); }, Left = delegate { if (!closed && (kept || e.Draft != draft)) Again(); } }; e.Show();
            });
        }
        // The same one for another car.
        void Over(One x)
        {
            CarBook.Open(s, T.Get("le.more"), OwnCars.Theirs, delegate (Car c)
            {
                var d = PaintDoc.Read(x.Dir); if (d == null) return; foreach (var q in d.L) if (q.Kind == "picture") d.Picture(q.What);      // (its pictures come along)
                d.Dir = null; d.Title = ""; d.Car = c.Model; d.CarName = c.Full; Paint(d);
            });
        }

        // -- on a sheet the game has saved --
        void Program()
        {
            var seen = new List<string>(); var last = new Dictionary<string, DateTime>(); bool rest = false;
            foreach (var c in all)
            {
                if (Math.Max(c.W, c.H) < 128) continue; if (c.Car == "") { rest = true; continue; }
                if (!last.ContainsKey(c.Car)) { last[c.Car] = c.Time; seen.Add(c.Car); } if (c.Time > last[c.Car]) last[c.Car] = c.Time;
            }
            seen.Sort(delegate (string a, string b) { return last[b].CompareTo(last[a]); }); if (seen.Count == 0 && !rest) { More(); return; }
            var q = new StackPanel { Margin = new Thickness(4, 0, 12, 20) }; var top = new DockPanel { Margin = new Thickness(0, 0, 0, 14), LastChildFill = false }; var more = new Btn(T.Get("le.more"), Look2.Plain, More); DockPanel.SetDock(more, Dock.Right); top.Children.Add(more); top.Children.Add(CarCard.Head(T.Get("le.seen"))); q.Children.Add(top);
            var cars = new WrapPanel { Margin = new Thickness(0, 0, -12, 0) }; q.Children.Add(cars); int n = 0; double wide = Wide(p);
            foreach (string id in seen)
            {
                if (++n > 60) break; string car = id; var c = Owner(A, id); cars.Children.Add(new CarCard(A.P, new CarGrid.Item { C = c, Name = c == null ? string.Format(T.Get("le.car"), last[id].ToString("g", CultureInfo.CurrentCulture)) : c.Full, Under = c == null ? "" : CarLook.Line(c) }, delegate { New(car); }, wide));
            }
            if (rest) q.Children.Add(new Btn(T.Get("le.rest"), Look2.Text, delegate { New(""); }) { HorizontalAlignment = HorizontalAlignment.Left });
            s.Sheet2(T.Get("le.program"), new Scroll(q), 1048, 640, null); s.PutFirst(q);
        }
        void New(string car) { s.CloseAll(); new LiverySheets(s, null) { Only = car, From = pose }.Open(); }
        Func<List<CarSheet>> pose;                     // (the pictures of the windows)
        // How a car comes into the list. The first thing to press turns the collecting on; from then on it says what is left to do.
        FrameworkElement Steps()
        {
            var q = new StackPanel { Width = 520, HorizontalAlignment = HorizontalAlignment.Center, Margin = new Thickness(0, 8, 0, 8) }; bool on = Collects;
            q.Children.Add(new LivShow { Width = 520, Height = 190 });
            for (int i = 1; i <= 3; i++)
            {
                var d = new DockPanel { Margin = new Thickness(0, i == 1 ? 24 : 12, 0, 0) }; bool done = i == 1 && on; var t0 = Ui.Bold(i.ToString(), 13, Ui.Text); t0.HorizontalAlignment = HorizontalAlignment.Center;
                var n = new Border { Width = 26, Height = 26, CornerRadius = new CornerRadius(13), Background = done ? Ui.Red : Ui.Card, Child = done ? (UIElement)Ui.Icon(Ui.Tick, Ui.Text, 1.8) : t0, Margin = new Thickness(0, 0, 14, 0) };
                DockPanel.SetDock(n, Dock.Left); d.Children.Add(n); var t = Ui.Label(T.Get("le.step" + i), 14.5, done ? Ui.Dim : Ui.Text); t.TextWrapping = TextWrapping.Wrap; d.Children.Add(t); q.Children.Add(d);
            }
            var b = new Btn(T.Get(on ? "le.stop" : "le.start"), on ? Look2.Plain : Look2.Main, null) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(40, 24, 0, 0) };
            b.Click += delegate { Collect(!on); s.Close(steps); More(); }; q.Children.Add(b);
            if (all.Count > 0) q.Children.Add(new Btn(T.Get("le.program"), Look2.Text, delegate
            {
                string name = "Livery " + DateTime.Now.ToString("yyyy-MM-dd HHmm", CultureInfo.InvariantCulture); s.CloseAll();
                A.Mods.TexPack("m.livery", delegate (bool ok) { if (ok) A.OpenFolder(Path.Combine(Root(A.P), name)); }, "livery-new", "--name", name, "--minutes", "15");
            }) { HorizontalAlignment = HorizontalAlignment.Left, Margin = new Thickness(28, 6, 0, 0) });
            return q;
        }
        Layer steps;
        void More() { steps = s.Sheet2(T.Get("le.more"), Steps(), 640, 520, null); }

        // As many cards beside each other as fit, and as wide as the row then allows.
        static double Wide(FrameworkElement p) { double w = p.ActualWidth; if (w < 300) return CarCard.W; int n = Math.Max(1, (int)((w + 12) / (212 + 12))); return Math.Floor((w - 12 * (n - 1)) / n - 0.01); }
        CarCard Card(One x, double wide)
        {
            x.C = Owner(A, x.Car); var c = new CarCard(A.P, new CarGrid.Item { C = x.C, Name = x.Name, Corner = x.Draft ? T.Get("le.draft") : x.On ? "" : T.Get("off"), Under = x.C == null ? "" : x.C.Full }, delegate { Edit(x); }, wide);
            if (x.Layers) { if (x.Pic != null) { var g = (Grid)((StackPanel)c.Child).Children[0]; g.Children.Insert(1, new Border { CornerRadius = new CornerRadius(8), IsHitTestVisible = false, Background = new ImageBrush(x.Pic) { Stretch = Stretch.UniformToFill } }); } }
            else if (x.Pic != null)
            {
                var g = (Grid)((StackPanel)c.Child).Children[0]; bool whole = x.C == null; double h = whole ? g.Height : 66;
                var i = new Border { Width = whole ? double.NaN : 66, Height = h, CornerRadius = new CornerRadius(whole ? 8 : 6), HorizontalAlignment = whole ? HorizontalAlignment.Stretch : HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Bottom, Margin = new Thickness(whole ? 0 : 8), IsHitTestVisible = false,
                    BorderBrush = Ui.Text, BorderThickness = new Thickness(whole ? 0 : 1.5), Background = new ImageBrush(x.Pic) { Stretch = Stretch.UniformToFill } }; g.Children.Insert(1, i);
            }
            c.Menu = delegate
            {
                var m = new List<Entry> { new Entry(T.Get("b.edit"), delegate { Edit(x); }) }; if (x.Draft) { m.Add(new Entry(T.Get("b.remove"), delegate { s.Ask(string.Format(T.Get("sure.remove"), x.Name), null, T.Get("b.remove"), T.Get("b.cancel"), delegate { PaintDraft.Drop(x.Dir); Again(); }, null); })); return m; }
                if (x.On) m.Add(new Entry(T.Get("le.takeoff"), delegate { if (!A.Free()) return; Try(delegate { Move(x.Dir, Path.Combine(Root(A.P), "off")); }, delegate { After(x, ""); }); })); else m.Add(new Entry(T.Get("le.puton"), delegate { if (!A.Free()) return; string off = Wear(A.P, x.Dir); if (off == null) { A.Say(T.Get("e.oops")); Again(); } else After(x, off); }));
                if (!x.Layers && x.On) m.Add(new Entry(T.Get("b.use"), delegate { if (A.Free()) Made(""); }));       // (painted in another program since)
                if (x.Layers) { m.Add(new Entry(T.Get("le.twice"), delegate { Twice(x); })); m.Add(new Entry(T.Get("le.more"), delegate { Over(x); })); }
                m.Add(new Entry(T.Get("b.share"), delegate { Share(x); })); m.Add(new Entry(T.Get("b.folder"), delegate { A.OpenFolder(x.Dir); })); m.Add(null);
                m.Add(new Entry(T.Get("b.remove"), delegate { s.Ask(string.Format(T.Get("sure.remove"), x.Name), null, T.Get("b.remove"), T.Get("b.cancel"), delegate { if (!A.Free()) return; Try(delegate { string bin = Path.Combine(A.P.Gt5, "scratch", "livery_" + DateTime.Now.Ticks); Directory.CreateDirectory(Path.GetDirectoryName(bin)); Directory.Move(x.Dir, bin); try { Directory.Delete(bin, true); } catch { } }, delegate { if (x.On) After(x, null); else Again(); }); }, null); }));
                return m;
            };
            return c;
        }
        void Try(Action a, Action then) { if (A.Look) return; try { a(); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); A.Say(T.Get("e.oops")); return; } then(); }
        void Twice(One x)
        {
            Try(delegate
            {
                string to = Room(A.P, x.File), n = Path.GetFileName(to); Directory.CreateDirectory(to);
                try
                {
                    foreach (string f in Directory.GetFiles(x.Dir)) File.Copy(f, Path.Combine(to, Path.GetFileName(f))); var d = PaintDoc.Read(to); if (d != null) { d.Title = n; d.Write(); }
                    Directory.CreateDirectory(Path.Combine(Root(A.P), "off")); Directory.Move(to, Path.Combine(Root(A.P), "off", n));
                }
                catch { try { Directory.Delete(to, true); } catch { } throw; }      // (no half copy)
            }, Again);
        }
        void Edit(One x)
        {
            if (x.Layers) { var d = x.Draft ? PaintDraft.Open(x.Dir) : PaintDoc.Read(x.Dir); if (d == null) { A.Say(T.Get("e.oops")); return; } if (d.CarName == "" && x.C != null) d.CarName = x.C.Full; Paint(d, x.Draft ? x.Dir : null); return; }
            s.CloseAll(); new LiverySheets(s, x.Dir) { From = pose }.Open(); }
        // A livery was saved: on the car, unless it lay beside it. What it takes the place of comes off.
        void Worn(string dir)
        {
            if (A.Look || dir == null || Same(Path.GetDirectoryName(dir), Path.Combine(Root(A.P), "off"))) return; string off = Wear(A.P, dir); PaintWorn.Make(A, delegate { A.Say(off == null ? T.Get("e.oops") : Done(off)); });
        }
        // One came onto its car or off it. off: null when there is nothing to say.
        void After(One x, string off) { if (!x.Layers) { Made(off ?? ""); return; } Again(); PaintWorn.Make(A, delegate { if (off != null) A.Say(Done(off)); }); }
        // Into the game, or out of it.
        void Made(string off) { if (A.Look) return; s.CloseAll(); A.Mods.TexPack("m.livery", delegate (bool ok) { if (ok) A.Say(Done(off)); }, "livery-make"); }
        // One from somebody else: beside the cars first, and on its car as soon as that is there.
        public static void Come(Shell s, PaintDoc d, Action again)
        {
            var A = s.A; if (A.Look) return; string dir;
            try { dir = Room(A.P, d.Title); d.Title = Path.GetFileName(dir); dir = Path.Combine(Root(A.P), "off", d.Title); d.Dir = dir; d.Write(); Shown(d, PaintBody.Coupe()); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); A.Say(T.Get("e.oops")); return; }
            again(); PaintCars.Get(s, d.Car, d.CarName, delegate (PaintBody b)
            {
                d.Fit(new[] { b.Width, b.Height, b.Length }); d.Size = new[] { b.Width, b.Height, b.Length }; string off;
                try { d.Write(); Shown(d, b); off = Wear(A.P, dir); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); off = null; } again(); if (off == null) { A.Say(T.Get("e.oops")); return; } PaintWorn.Make(A, delegate { A.Say(Done(off)); });
            });
        }
        static void Shown(PaintDoc d, PaintBody b) { File.WriteAllBytes(Path.Combine(d.Dir, "card.png"), PaintCars.Png(PaintStage.Card(d, b, 38, 672, 378))); }
        void Come(PaintDoc d) { Come(s, d, delegate { if (!closed) Again(); }); }
        void Share(One x)
        {
            if (x.Layers) { var d = PaintDoc.Read(x.Dir); if (d == null) { A.Say(T.Get("e.oops")); return; } if (x.C != null) d.CarName = x.C.Full; PaintPost.Give(s, d); return; }
            if (!x.On) { A.Say(T.Get("le.first")); return; }        // (the tool looks for it among the worn ones)
            string z = Files2.Save("Zip|*.zip", x.Name + ".zip"); if (z == null) return; s.CloseAll(); A.Mods.TexPack("m.livery", delegate (bool ok) { if (ok) Files2.Show(z); }, "livery-zip", "--name", x.Name, "--out", z);
        }

        // For the pictures of the windows: made-up sheets of real cars, and made-up liveries on the made-up car.
        static void Pose(Liveries w, List<Car> cars, List<One> of)
        {
            var b = PaintBody.Coupe(); if (b == null) return; int n = 0; var names = new[] { "Night run", "Sunday club", "Team Coupe 46", "Forest stage", "Little racer" };
            foreach (int k in new[] { 9, 2, 4, 1, 10 }) { if (n >= cars.Count) break; var c = PaintDesigns.Colours(k, 0); var d = new PaintDoc { Coat = Ui.Rgb(c[0]), Painted = true }; foreach (var q in PaintDesigns.Of(k, b, c, (n * 13 + 7).ToString())) d.L.Add(q); of.Insert(n, new One { Name = names[n], Dir = "", Layers = true, Car = cars[(n + 2) % cars.Count].Model, On = n != 1, Draft = n == 0, Pic = PaintStage.Card(d, b, 38, 672, 378) }); n++; }
        }
        public static void Show(Shell s, Action<string> shot, Func<int, int, string, int, CarSheet> sheet)
        {
            var A = s.A; var none = new Liveries(s); none.Go(new List<CarSheet>(), new List<One>()); shot("livery_none"); none.More(); shot("livery_steps"); s.CloseAll();
            var cars = new List<Car>(); foreach (string k in new[] { "r34_gtr_v2_nur_02_std", "_500_f_68", "beat_91", "supra_rz_97", "impreza_22b_98", "f40_92", "mini_cooper_s_07" }) { var c = A.Cars.Of(k); if (c != null && c.Model != "") cars.Add(c); } if (cars.Count == 0) return;
            var sheets = new List<CarSheet>(); foreach (var c in cars) { sheets.Add(sheet(1024, 1024, c.Model, 0x9FB3C8)); sheets.Add(sheet(512, 256, c.Model, 0x8C9099)); var i = sheet(256, 256, c.Model, 0x565B66); i.Part = "interior"; sheets.Add(i); }
            var of = new List<One>(); int n = 0; foreach (string name in new[] { "Night run", "Rallye 77", "Little racer" }) { if (n >= cars.Count) break; var d = new LivDoc(null, sheets[n * 3]); d.Ready(LivDesign.All[n * 2], LivDesign.Pairs[n], (n * 13 + 7).ToString()); of.Add(new One { Name = name, Dir = "", Car = cars[n].Model, On = n != 2, Pic = Look(d) }); n++; }
            var w = new Liveries(s) { pose = delegate { return sheets; } }; Pose(w, cars, of); w.Go(sheets, of); shot("livery"); w.Program(); shot("livery_sheets"); if (cars.Count > 1) { w.New(cars[1].Model); shot("livery_which"); var one = Shots.Find<Stop>(s.Over, 0); } s.CloseAll();
            var doc = new LivDoc(null, sheets[0]); var e = new LiveryEditor(s, doc, null); e.Show(); shot("livery_new"); doc.Ready("flames", LivDesign.Pairs[0], "27"); e.Board.Choose(doc.Pieces[0]); e.Fill(); shot("livery_design"); s.CloseAll(); PaintPost.Show(s, shot);
        }
    }

    // The made-up car in a few of the ready designs, for the page that has no livery yet.
    class PaintShow : FrameworkElement
    {
        static readonly BitmapSource[] made = new BitmapSource[3]; static bool on; static event Action Come = delegate { };
        static readonly int[][] What = { new[] { 4, 0, 27, 34 }, new[] { 9, 0, 8, -62 }, new[] { 2, 0, 46, 148 } };      // the design, its colours, the number, from where
        public PaintShow() { if (Ui.Still) Make(); Action come = InvalidateVisual; Loaded += delegate { Come -= come; Come += come; Make(); }; Unloaded += delegate { Come -= come; }; }
        void Make()
        {
            if (on) return; on = true; if (Ui.Still) { for (int i = 0; i < made.Length; i++) made[i] = One(i); InvalidateVisual(); return; }
            var ui = SynchronizationContext.Current; var t = new Thread(delegate () { for (int i = 0; i < made.Length; i++) { try { made[i] = One(i); } catch { } if (ui != null) ui.Post(delegate { Come(); }, null); } }) { IsBackground = true, Priority = ThreadPriority.BelowNormal }; t.SetApartmentState(ApartmentState.STA); t.Start();
        }
        // One large, two small ones beside it.
        static Rect Place(int i, double w, double h) { double big = Math.Round(w * 0.665), small = (h - 12) / 2; return i == 0 ? new Rect(0, 0, big, h) : new Rect(big + 12, i == 1 ? 0 : small + 12, w - big - 12, small); }
        static BitmapSource One(int i)
        {
            var b = PaintBody.Coupe(); if (b == null) return null; var w = What[i]; var c = PaintDesigns.Colours(w[0], w[1]); var d = new PaintDoc { Coat = Ui.Rgb(c[0]), Painted = true }; foreach (var p in PaintDesigns.Of(w[0], b, c, w[2].ToString())) d.L.Add(p);
            var r = Place(i, 980, 384); return PaintStage.Card(d, b, w[3], (int)(r.Width * 1.5), (int)(r.Height * 1.5));
        }
        protected override void OnRender(DrawingContext dc)
        {
            if (ActualWidth < 200) return; for (int i = 0; i < made.Length; i++) { var r = Place(i, ActualWidth, ActualHeight); dc.PushClip(new RectangleGeometry(r, 10, 10)); dc.DrawRectangle(CarLook.Floor, null, r); if (made[i] != null) dc.DrawImage(made[i], r); dc.Pop(); }
        }
    }

    // A strip of designs, for the page that has no car yet.
    class LivShow : FrameworkElement
    {
        protected override void OnRender(DrawingContext dc)
        {
            const int Many = 4; double w = (Width - 12 * (Many - 1)) / Many;
            for (int i = 0; i < Many; i++)
            {
                var r = new Rect(i * (w + 12), 0, w, Height); int[] c = LivDesign.Pairs[new[] { 3, 1, 0, 5 }[i]]; dc.PushClip(new RectangleGeometry(r, 8, 8)); dc.DrawRectangle(new SolidColorBrush(Ui.Rgb(new[] { 0x2A2F39, 0x323845, 0x20242C, 0x2A2F39 }[i])), null, r);
                new LivPiece { Kind = "design", What = new[] { "zigzag", "twin", "flames", "shards" }[i], X = r.X + w / 2, Y = Height / 2, W = Height, H = w, Turn = 90, Colour = Ui.Rgb(c[0]), Second = Ui.Rgb(c[1]) }.Draw(dc, null);
                new LivPiece { Kind = "number", What = "disc", Text = new[] { "7", "23", "46", "90" }[i], X = r.X + w / 2, Y = Height / 2, W = 62, H = 62, Second = Ui.Rgb(0x111318) }.Draw(dc, null); dc.Pop();
            }
        }
    }
}
