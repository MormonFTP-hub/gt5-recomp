// Liveries given away and taken in (what travels: PaintShare.cs). The card: photographs of the car on cream paper, its name and its paints below;
// the same card is what is sent, and what is shown before a livery is taken in. It is drawn here both times, the sender's picture is never opened.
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
    static class PaintPost
    {
        public const int W = 1200, H = 675;
        static readonly Rect Large = new Rect(20, 20, 772, 514), Upper = new Rect(804, 20, 376, 251), Lower = new Rect(804, 283, 376, 251);

        // The livery on a body of another size than its own; the one that is given stays as it is.
        static PaintDoc On(PaintDoc d, PaintBody b) { var o = new PaintDoc { Dir = d.Dir }; o.Take(d.Text()); foreach (var x in d.Pictures) o.Pictures[x.Key] = x.Value; o.Fit(new[] { b.Width, b.Height, b.Length }); return o; }
        public static BitmapSource[] Photos(PaintDoc d, PaintBody b)
        {
            d = On(d, b); var e = new PaintLook(b) { Ty = b.Height * 0.46, Tz = (b.Lo[2] + b.Hi[2]) / 2 }; e.Wear(d); var rays = PaintArt.Rays(d, d.L, 260);
            Func<Rect, double, double, double, BitmapSource> shot = delegate (Rect r, double yaw, double pitch, double low)
            {
                // Seen small first: where the car then is says how far away, and how far beside its middle, it fills the picture.
                int w = (int)r.Width, h = (int)r.Height, sw = w / 4, sh = h / 4; e.Yaw = yaw; e.Pitch = pitch; e.Far = 1.7 * b.Length; e.Ox = e.Oy = 0;
                for (int i = 0; i < 3; i++)
                {
                    e.Picture(new PaintRay[0], sw, sh, 1); int x0 = sw, x1 = 0, y0 = sh, y1 = 0; for (int y = 0; y < sh; y++) for (int x = 0; x < sw; x++) if (e.Mat[y * sw + x] < 0x80) { x0 = Math.Min(x0, x); x1 = Math.Max(x1, x); y0 = Math.Min(y0, y); y1 = Math.Max(y1, y); } if (x1 <= x0 || y1 <= y0) break;
                    e.Ox += sw / 2.0 - (x0 + x1) / 2.0; e.Oy += sh * low - (y0 + y1) / 2.0; if (i < 2) { double k = Math.Max((x1 - x0) / (0.88 * sw), (y1 - y0) / (0.76 * sh)); e.Far *= k; e.Ox /= k; e.Oy /= k; }
                }
                e.Ox *= (double)w / sw; e.Oy *= (double)h / sh; return e.Picture(rays, w, h, 8);
            };
            return new[] { shot(Large, 40, 9, 0.5), shot(Upper, -142, 12, 0.5), shot(Lower, 62, 46, 0.5) };
        }
        public static BitmapSource Card(BitmapSource[] photos, PaintDoc d)
        {
            var v = new DrawingVisual(); RenderOptions.SetBitmapScalingMode(v, BitmapScalingMode.HighQuality);
            using (var c = v.RenderOpen())
            {
                c.DrawRectangle(Paper.Cream, null, new Rect(0, 0, W, H)); var at = new[] { Large, Upper, Lower }; for (int i = 0; i < 3; i++) c.DrawImage(photos[i], at[i]);
                double x = 1188; foreach (var p in Paints(d)) { x -= 46; var b = new SolidColorBrush(p); c.DrawRoundedRectangle(b, new Pen(new SolidColorBrush(Color.FromArgb(70, 28, 25, 23)), 1), new Rect(x + 0.5, 560.5, 38, 38), 3, 3); }
                string who = d.CarName; if (d.Author != "") who += (who == "" ? "" : "   \u00B7   ") + d.Author; Say(c, d.Title == "" ? d.CarName : d.Title, 22, 543, 60, x - 60, true, false); Say(c, who, 23, 617, 24, 800, false, false); Say(c, "GT5 Recomp   \u00B7   " + T.Get("le.inside"), 1180, 619, 21, 340, false, true);
            }
            var o = new RenderTargetBitmap(W, H, 96, 96, PixelFormats.Pbgra32); o.Render(v); o.Freeze(); return o;
        }
        // One line; smaller until it fits.
        static void Say(DrawingContext c, string s, double x, double y, double size, double room, bool loud, bool right)
        {
            if (s == "") return; FormattedText t = null; double k = size; for (int i = 0; i < 12; i++, k *= 0.94) { t = Words(s, k, loud); if (t.WidthIncludingTrailingWhitespace <= room) break; } if (t.WidthIncludingTrailingWhitespace > room) { t.MaxTextWidth = room; t.MaxLineCount = 1; t.Trimming = TextTrimming.CharacterEllipsis; }
            double under = Words(s, size, loud).Baseline - t.Baseline; c.DrawText(t, new Point(right ? x - t.Width : x, y + under));
        }
        static FormattedText Words(string s, double size, bool loud) { return new FormattedText(s, CultureInfo.CurrentCulture, FlowDirection.LeftToRight, loud ? new Typeface(Ui.Sign, FontStyles.Normal, FontWeights.Bold, FontStretches.Condensed) : new Typeface(Ui.Sign, FontStyles.Normal, FontWeights.SemiBold, FontStretches.SemiCondensed), size, Paper.Ink, null, TextFormattingMode.Ideal, 1); }
        // The paints that cover most of it, at most six; the last one first.
        static List<Color> Paints(PaintDoc d)
        {
            var o = new List<KeyValuePair<Color, double>>(); Action<Color, double> add = delegate (Color c, double much)
            {
                if (c.A < 128) return; c.A = 255; for (int i = 0; i < o.Count; i++) { var k = o[i].Key; if (Math.Abs(k.R - c.R) + Math.Abs(k.G - c.G) + Math.Abs(k.B - c.B) < 48) { o[i] = new KeyValuePair<Color, double>(k, o[i].Value + much); return; } } o.Add(new KeyValuePair<Color, double>(c, much));
            };
            if (d.Painted) add(d.Coat, 1e6); foreach (var p in d.L) { if (p.Off || p.Kind == "picture") continue; double a = Math.Min(12, p.W * p.H) * p.See; add(p.A, a); if (p.Fade != "" || p.Kind == "number" && p.What != "none" || p.Kind == "sticker" || p.Kind == "pattern") add(p.B, a / 3); }
            o.Sort(delegate (KeyValuePair<Color, double> a, KeyValuePair<Color, double> b) { return b.Value.CompareTo(a.Value); }); if (o.Count > 6) o.RemoveRange(6, o.Count - 6); var l = o.ConvertAll(delegate (KeyValuePair<Color, double> k) { return k.Key; }); l.Reverse(); return l;
        }
        static PaintBody Body(Hub A, string model) { var k = PaintCars.Find(A.P, model, A.Look ? "" : PaintCars.From(A.P)); var b = k == null || k.No ? null : PaintCars.Body(k); return b ?? PaintBody.Coupe(); }

        // Something that takes a moment, beside the window; then: on the window's thread. A PaintBad says its own line.
        static void Aside(Shell s, string title, Action work, Action<Grid, Layer> then)
        {
            var A = s.A; var g = new Grid(); g.Children.Add(new Nothing("...", null)); bool open = true; var l = s.Sheet2(title, g, 860, 612, delegate { open = false; });
            Action<string> end = delegate (string bad) { if (!open) return; g.Children.Clear(); if (bad != "") { s.Close(l); A.Say(T.Get(bad)); return; } then(g, l); s.Settle(); s.PutFirst(g); };
            Func<string> run = delegate { try { work(); return ""; } catch (PaintBad e) { return e.Message; } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); return "e.oops"; } };
            if (A.Look || Ui.Still) { end(run()); return; } var t = new Thread(delegate () { string bad = run(); A.Later(delegate { end(bad); }); }) { IsBackground = true }; t.SetApartmentState(ApartmentState.STA); t.Start();
        }
        static DockPanel Around(Image see, params FrameworkElement[] foot)
        {
            RenderOptions.SetBitmapScalingMode(see, BitmapScalingMode.HighQuality); var g = new DockPanel { Margin = new Thickness(4, 4, 12, 4) }; var f = new DockPanel { LastChildFill = false, Margin = new Thickness(0, 18, 0, 0) }; for (int i = foot.Length - 1; i >= 0; i--) { DockPanel.SetDock(foot[i], i == 0 && foot.Length > 1 ? Dock.Left : Dock.Right); if (i > 0) foot[i].Margin = new Thickness(10, 0, 0, 0); f.Children.Add(foot[i]); }
            DockPanel.SetDock(f, Dock.Bottom); g.Children.Add(f); g.Children.Add(new Border { CornerRadius = new CornerRadius(8), ClipToBounds = true, Child = see, HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Top }); return g;
        }

        // -- given away --
        public static void Give(Shell s, PaintDoc d)
        {
            var A = s.A; BitmapSource[] photos = null; List<KeyValuePair<string, byte[]>> small = null; if (d.Author == "") d.Author = A.S.Get("PS3_USER_NAME").Trim();
            Aside(s, T.Get("b.share"), delegate { photos = Photos(d, Body(A, d.Car)); small = PaintShare.Small(d); }, delegate (Grid g, Layer l)
            {
                var see = new Image { Stretch = Stretch.Uniform, Source = Card(photos, d) }; string code = PaintShare.Code(PaintShare.Pack(d, small));
                var name = new Field(d.Author, T.Get("on.name"), 24) { Width = 210, Say = T.Get("on.name") }; name.Typed += delegate (string t) { d.Author = t.Trim(); see.Source = Card(photos, d); };
                Action<Action> safe = delegate (Action a) { if (A.Look && !A.Writes) return; try { a(); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); s.Say(T.Get("e.oops")); } };
                var file = new Btn(T.Get("le.s.file"), Look2.Plain, delegate { string f = Files2.Save(T.Get("m.livery") + "|*" + PaintShare.End, Named(d) + PaintShare.End); if (f != null) safe(delegate { File.WriteAllBytes(f, PaintShare.Pack(d, small)); Files2.Show(f); }); });
                var pic = new Btn(T.Get("le.s.pic"), Look2.Main, delegate
                {
                    safe(delegate
                    {
                        string to = A.S.Get("GT5_SHOT_DIR").Trim(), dir = Path.Combine(A.P.Gt5, to == "" ? "screenshots" : to, "cards"), n = Named(d), f = Path.Combine(dir, n + ".png"); Directory.CreateDirectory(dir); for (int i = 2; File.Exists(f); i++) f = Path.Combine(dir, n + " " + i + ".png");
                        File.WriteAllBytes(f, PaintShare.Into(PaintCars.Png(Card(photos, d)), PaintShare.Pack(d, small))); Files2.Show(f);
                    });
                });
                var copy = new Btn(T.Get("rm.code"), Look2.Plain, delegate { string c = PaintShare.Code(PaintShare.Pack(d, small)); if (c != "" && Outside.Copy(c)) s.Say(T.Get("copied")); });
                g.Children.Add(code == "" ? Around(see, name, file, pic) : Around(see, name, copy, file, pic));
            });
        }
        static string Named(PaintDoc d) { string n = d.Title == "" ? d.CarName : d.Title; foreach (char c in Path.GetInvalidFileNameChars()) n = n.Replace(c, ' '); n = n.Trim(' ', '.'); return n == "" || PaintDoc.Bad(n) ? "Livery" : n; }

        // For the pictures of the windows.
        public static void Show(Shell s, Action<string> shot)
        {
            string model = Environment.GetEnvironmentVariable("GT5_LAUNCHER_CAR") ?? ""; var b = Body(s.A, model); if (b == null) return; var c = PaintDesigns.Colours(4, 0); var d = new PaintDoc { Title = "Team Coupe 46", Author = "Marta", Car = model, CarName = "Coupe", Coat = Ui.Rgb(c[0]), Painted = true, Size = new[] { b.Width, b.Height, b.Length } }; foreach (var q in PaintDesigns.Of(4, b, c, "46")) d.L.Add(q);
            Give(s, d); shot("livery_share"); s.CloseAll(); byte[] pack = PaintShare.Pack(d, PaintShare.Small(d)); Take(s, delegate { return PaintShare.Open(pack); }, delegate { }); shot("livery_open"); s.CloseAll();
        }

        // -- taken in: it is shown first. then: it is there. --
        public const string Files = "*.png;*" + PaintShare.End;
        public static bool Ours(string file) { return file.EndsWith(PaintShare.End, StringComparison.OrdinalIgnoreCase) || file.EndsWith(".png", StringComparison.OrdinalIgnoreCase); }
        public static void Take(Shell s, string file, Action<PaintDoc> then) { Take(s, delegate { return PaintShare.File1(file); }, then); }
        public static void Add(Shell s, string file) { Take(s, file, delegate (PaintDoc d) { Liveries.Come(s, d, delegate { }); }); }
        public static void Paste(Shell s, Action<PaintDoc> then) { string t = Outside.Paste(); Take(s, delegate { return PaintShare.Words(t); }, then); }
        static void Take(Shell s, Func<PaintDoc> from, Action<PaintDoc> then)
        {
            var A = s.A; PaintDoc d = null; BitmapSource card = null;
            Aside(s, T.Get("m.livery"), delegate { d = from(); var c = A.Cars.OfModel(d.Car); if (c != null) d.CarName = c.Full; card = Card(Photos(d, Body(A, d.Car)), d); }, delegate (Grid g, Layer l)
            {
                g.Children.Add(Around(new Image { Stretch = Stretch.Uniform, Source = card }, new Btn(T.Get("b.add"), Look2.Main, delegate { s.Close(l); then(d); })));
            });
        }
    }
}
