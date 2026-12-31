// A livery of layers. A layer is a slide projector: it shines from one side of the car (left, right, top, front, back) or from both through
// everything (around), at a place in metres from the car's middle and the ground, so it is the same on every car. A livery is a folder in
// GT5\liveries with livery.json (these layers) and the player's own pictures beside it; nothing of the game's is in it.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // A side of the car: towards who looks at it, his right and up; Way: x of a layer grows to his right (1) or left (-1).
    class PaintSide
    {
        public readonly string Name; public readonly double[] D, R, V; public readonly int Way;
        PaintSide(string n, double[] d, double[] r, double[] v, int way) { Name = n; D = d; R = r; V = v; Way = way; }
        public static readonly PaintSide Left = new PaintSide("left", new double[] { 1, 0, 0 }, new double[] { 0, 0, -1 }, new double[] { 0, 1, 0 }, -1), Right = new PaintSide("right", new double[] { -1, 0, 0 }, new double[] { 0, 0, 1 }, new double[] { 0, 1, 0 }, 1),
            Top = new PaintSide("top", new double[] { 0, 1, 0 }, new double[] { -1, 0, 0 }, new double[] { 0, 0, 1 }, 1), Front = new PaintSide("front", new double[] { 0, 0, 1 }, new double[] { 1, 0, 0 }, new double[] { 0, 1, 0 }, -1),
            Back = new PaintSide("back", new double[] { 0, 0, -1 }, new double[] { -1, 0, 0 }, new double[] { 0, 1, 0 }, 1), Around = new PaintSide("around", new double[] { 1, 0, 0 }, new double[] { 0, 0, -1 }, new double[] { 0, 1, 0 }, -1);
        public static readonly PaintSide[] All = { Left, Right, Top, Front, Back, Around };
        public static PaintSide Of(string n) { foreach (var s in All) if (s.Name == n) return s; return Left; }
        public bool Flank { get { return this == Left || this == Right; } }
        public PaintSide Other { get { return this == Left ? Right : this == Right ? Left : this; } }
        // The place of a point of the car on it: x and y of a layer.
        public Point On(double x, double y, double z) { return new Point(Way * (x * R[0] + y * R[1] + z * R[2]), x * V[0] + y * V[1] + z * V[2]); }
        // The other way round, at a distance towards who looks.
        public double[] At(double x, double y, double deep) { var o = new double[3]; for (int i = 0; i < 3; i++) o[i] = Way * x * R[i] + y * V[i] + deep * D[i]; return o; }
        // The side a surface belongs to.
        public static PaintSide Facing(double nx, double ny, double nz)
        {
            double ax = Math.Abs(nx), az = Math.Abs(nz); if (ny > 0.62 && ny > ax * 0.9) return Top; if (ax >= az) return nx > 0 ? Left : Right; return nz > 0 ? Front : Back;
        }
    }

    class PaintLayer
    {
        public string Kind = "shape", What = "box", On = "left", Text = "", Font = "", Name = "", Fade = "";      // Fade: "", along, across, round
        public double X, Y, W = 0.4, H = 0.4, Turn, Lean, Edge, See = 1;                                           // Edge: the outline, a part of the shorter side
        public Color A = Colors.White, B = Color.FromRgb(0x11, 0x13, 0x18), Line = Color.FromRgb(0x11, 0x13, 0x18);
        public bool Both, Flip, Locked, Off, Cut; public int Group;
        public static readonly string[] Kinds = { "shape", "stripe", "pattern", "sticker", "number", "text", "picture" };

        public int Letters { get { return Kind == "number" ? 4 : 60; } }      // as many as its words can have
        public PaintLayer Copy() { return (PaintLayer)MemberwiseClone(); }
        public PaintSide Side { get { return PaintSide.Of(On); } }
        public bool Reads { get { return Kind == "text" || Kind == "number" || Kind == "picture" || Kind == "sticker"; } }      // on the other side it isn't mirrored
        public Dictionary<string, object> Out()
        {
            var d = new Dictionary<string, object> { { "kind", Kind }, { "what", What }, { "on", On }, { "x", R(X) }, { "y", R(Y) }, { "w", R(W) }, { "h", R(H) } }; if (Turn != 0) d["turn"] = R(Turn); if (Lean != 0) d["lean"] = R(Lean);
            if (Kind != "picture") { d["colour"] = Hex(A); d["second"] = Hex(B); } if (Edge > 0) { d["edge"] = R(Edge); d["line"] = Hex(Line); } if (See < 1) d["see"] = R(See); if (Fade != "") d["fade"] = Fade;
            if (Font != "") d["font"] = Font; if (Text != "") d["text"] = Text; if (Name != "") d["name"] = Name; if (Both) d["both"] = true; if (Flip) d["flip"] = true; if (Locked) d["locked"] = true; if (Off) d["off"] = true; if (Cut) d["cut"] = true; if (Group > 0) d["group"] = Group; return d;
        }
        // null: nothing that could be drawn. What isn't known is left out, what is too much is made less.
        public static PaintLayer In(Dictionary<string, object> d)
        {
            var p = new PaintLayer { Kind = ModTools.Str(d, "kind"), What = Word(d, "what"), On = ModTools.Str(d, "on"), Text = Line1(ModTools.Str(d, "text"), 80), Font = Line1(ModTools.Str(d, "font"), 60), Name = Line1(ModTools.Str(d, "name"), 60), Fade = ModTools.Str(d, "fade"),
                X = N(d, "x", 0, -6, 6), Y = N(d, "y", 0.6, -6, 6), W = N(d, "w", 0.4, 0.005, 12), H = N(d, "h", 0.4, 0.005, 12), Turn = Around(N(d, "turn", 0, -1e5, 1e5)), Lean = N(d, "lean", 0, -70, 70), Edge = N(d, "edge", 0, 0, 0.5), See = N(d, "see", 1, 0, 1),
                Both = ModTools.True(d, "both"), Flip = ModTools.True(d, "flip"), Locked = ModTools.True(d, "locked"), Off = ModTools.True(d, "off"), Cut = ModTools.True(d, "cut"), Group = (int)N(d, "group", 0, 0, 100000) };
            if (Array.IndexOf(Kinds, p.Kind) < 0) return null; if (PaintSide.Of(p.On).Name != p.On) p.On = "left"; if (p.Fade != "along" && p.Fade != "across" && p.Fade != "round") p.Fade = "";
            Color c; if (Hex(ModTools.Str(d, "colour"), out c)) p.A = c; if (Hex(ModTools.Str(d, "second"), out c)) p.B = c; if (Hex(ModTools.Str(d, "line"), out c)) p.Line = c;
            if (p.Text.Length > p.Letters) p.Text = p.Text.Substring(0, p.Letters); if (!PaintArt.Has(p.Font)) p.Font = ""; if (p.Kind == "picture" && !PaintDoc.Good(p.What)) return null; return p;
        }
        static string Word(Dictionary<string, object> d, string k) { string s = ModTools.Str(d, k); return s.Length > 80 ? "" : s; }
        static string Line1(string s, int most) { s = Regex.Replace(s, "[\0-\x1f\x7f\u200e\u200f\u202a-\u202e\u2066-\u2069]+", " "); return s.Length > most ? s.Substring(0, most) : s; }
        static double R(double v) { return Math.Round(v, 4); }
        static double N(Dictionary<string, object> d, string k, double def, double lo, double hi) { double v; return double.TryParse(ModTools.Str(d, k), NumberStyles.Float, CultureInfo.InvariantCulture, out v) && !double.IsNaN(v) ? Math.Max(lo, Math.Min(hi, v)) : def; }
        public static double Around(double t) { t %= 360; if (t > 180) t -= 360; if (t <= -180) t += 360; return t; }
        // #RRGGBB; "none": nothing there (a fade that goes out).
        public static string Hex(Color c) { return c.A == 0 ? "none" : "#" + c.R.ToString("X2") + c.G.ToString("X2") + c.B.ToString("X2"); }
        public static bool Hex(string s, out Color c)
        {
            int v; c = Colors.White; s = (s ?? "").Trim().TrimStart('#'); if (s.Equals("none", StringComparison.OrdinalIgnoreCase)) { c = Color.FromArgb(0, 255, 255, 255); return true; } if (s.Length == 3) s = "" + s[0] + s[0] + s[1] + s[1] + s[2] + s[2];
            if (s.Length != 6 || !int.TryParse(s, NumberStyles.AllowHexSpecifier, CultureInfo.InvariantCulture, out v)) return false; c = Ui.Rgb(v); return true;
        }

        // -- where it is --
        // A place in it (0, 0 its middle, 1 a half of its width or height, y down) on its side: x and y of the side.
        public Point Out(double hx, double hy)
        {
            double cx = hx * W / 2, cy = hy * H / 2, t = Turn * Math.PI / 180; cx -= Math.Tan(Lean * Math.PI / 180) * cy; double qx = cx * Math.Cos(t) - cy * Math.Sin(t), qy = cx * Math.Sin(t) + cy * Math.Cos(t); return new Point(X + Side.Way * qx, Y - qy);
        }
        // And back, in halves of its size.
        public Point Into(Point p)
        {
            double qx = (p.X - X) * Side.Way, qy = -(p.Y - Y), t = Turn * Math.PI / 180, cx = qx * Math.Cos(t) + qy * Math.Sin(t), cy = -qx * Math.Sin(t) + qy * Math.Cos(t); cx += Math.Tan(Lean * Math.PI / 180) * cy; return new Point(cx * 2 / W, cy * 2 / H);
        }
        // The same on the other side of the car, where it would be a layer of its own.
        public PaintLayer Twin()
        {
            var p = Copy(); p.On = Side.Other.Name; if (!Side.Flank) p.X = -X; p.Turn = Around(-Turn); p.Lean = -Lean; if (!Reads) p.Flip = !Flip; return p;
        }
        public PaintRay Ray(PaintPic pic)
        {
            var s = Side; double t = Turn * Math.PI / 180, c = Math.Cos(t), n = Math.Sin(t), k = Math.Tan(Lean * Math.PI / 180); var r = new PaintRay { Pic = pic, See = (float)See, Cut = Cut, Round = On == "around", Dx = (float)s.D[0], Dy = (float)s.D[1], Dz = (float)s.D[2], Dense = (float)(pic.W[0] / W) };
            var u = new double[3]; var v = new double[3]; double[] mid = s.At(X, Y, 0); double u0 = 0.5, v0 = 0.5;
            for (int i = 0; i < 3; i++) { double qx = s.R[i], qy = -s.V[i], lx = c * qx + n * qy, ly = -n * qx + c * qy; u[i] = (lx + k * ly) / W; v[i] = ly / H; u0 -= u[i] * mid[i]; v0 -= v[i] * mid[i]; } if (Flip) { for (int i = 0; i < 3; i++) u[i] = -u[i]; u0 = 1 - u0; }
            r.Ux = (float)u[0]; r.Uy = (float)u[1]; r.Uz = (float)u[2]; r.U0 = (float)u0; r.Vx = (float)v[0]; r.Vy = (float)v[1]; r.Vz = (float)v[2]; r.V0 = (float)v0; return r;
        }
    }

    // A livery being made: its layers, the last one on top, what is picked, and every step there was.
    class PaintDoc
    {
        public string Dir, Title = "", Author = "", Car = "", CarName = ""; public double[] Size = { 1.65, 1.26, 4.08 }; public Color Coat = Own; public bool Painted; public static readonly Color Own = Color.FromRgb(0xE4, 0xE6, 0xE8);      // Painted: in that colour all over; else the car keeps its own paint
        public readonly List<PaintLayer> L = new List<PaintLayer>(), Sel = new List<PaintLayer>(); public bool Changed;
        readonly List<string> back = new List<string>(), forth = new List<string>(); string last = ""; DateTime at;
        readonly Dictionary<string, BitmapSource> pics = new Dictionary<string, BitmapSource>(StringComparer.OrdinalIgnoreCase);
        public const int Most = 300, Side = 2048; public const long Points = 32000000;      // layers; its pictures: points along a side, points of all of them (they are held at once: 128 MB)

        // -- the text of it --
        public string Text()
        {
            var l = new List<object>(); foreach (var p in L) l.Add(p.Out());
            var d = new Dictionary<string, object> { { "livery", 2 }, { "title", Title }, { "author", Author }, { "car", Car }, { "carname", CarName }, { "size", new object[] { Size[0], Size[1], Size[2] } }, { "layers", l } }; if (Painted) d["paint"] = PaintLayer.Hex(Coat); return ModFile.Json(d, 0) + "\n";
        }
        // False: it isn't a livery of layers.
        public bool Take(string text)
        {
            Dictionary<string, object> d; try { d = ModFile.Read(text); } catch { return false; } object o; if (d == null || !d.TryGetValue("livery", out o) || ModTools.Str(d, "livery") != "2") return false;
            Title = Plain(ModTools.Str(d, "title"), 60); Author = Plain(ModTools.Str(d, "author"), 40); Car = Regex.IsMatch(ModTools.Str(d, "car"), "^[0-9A-Fa-f]{1,8}\\z") ? ModTools.Str(d, "car") : ""; CarName = Plain(ModTools.Str(d, "carname"), 80); Color c; Painted = PaintLayer.Hex(ModTools.Str(d, "paint"), out c) && c.A > 0; Coat = Painted ? c : Own;
            var z = d.TryGetValue("size", out o) ? o as System.Collections.IList : null; if (z != null && z.Count == 3) for (int i = 0; i < 3; i++) { double v; if (z[i] != null && double.TryParse(Convert.ToString(z[i], CultureInfo.InvariantCulture), NumberStyles.Float, CultureInfo.InvariantCulture, out v) && v > 0.3 && v < 12) Size[i] = v; }
            L.Clear(); Sel.Clear(); var all = ModTools.Rows(d, "layers"); if (all.Count > Most) return false; foreach (var x in all) { var p = PaintLayer.In(x); if (p != null) L.Add(p); } return true;
        }
        static string Plain(string s, int most) { s = Regex.Replace(s, "[\0-\x1f\x7f\u200e\u200f\u202a-\u202e\u2066-\u2069]+", " ").Trim(); return s.Length > most ? s.Substring(0, most) : s; }
        // livery.json; "": there is none, or it is far larger than one can be.
        public static string Json(string dir) { try { string f = Path.Combine(dir, "livery.json"); return new FileInfo(f).Length > 4 << 20 ? "" : File.ReadAllText(f); } catch { return ""; } }
        public static bool Is(string dir) { return Regex.IsMatch(Json(dir), "\"livery\"\\s*:\\s*2\\b"); }
        // null: it can't be read, or it is more than this can hold: too many layers, a picture that is too large, too many pictures.
        public static PaintDoc Read(string dir) { try { var d = new PaintDoc { Dir = dir }; return d.Take(Json(dir)) && d.Fits() ? d : null; } catch { return null; } }

        // -- the steps --
        // Before something changes. The same word again within a moment is one step (a slider, a key that is held).
        public void Step(string what)
        {
            var now = DateTime.UtcNow; bool same = what != "" && what == last && (now - at).TotalMilliseconds < 900; last = what; at = now; if (same) return; back.Add(State()); forth.Clear(); Changed = true;
        }
        string State() { var l = new List<object>(); foreach (var p in L) l.Add(p.Out()); var s = new List<object>(); foreach (var p in Sel) s.Add(L.IndexOf(p)); return ModFile.Json(new Dictionary<string, object> { { "layers", l }, { "sel", s }, { "paint", Painted ? PaintLayer.Hex(Coat) : "" } }, 0); }
        void State(string t)
        {
            var d = ModFile.Read(t); L.Clear(); Sel.Clear(); foreach (var x in ModTools.Rows(d, "layers")) { var p = PaintLayer.In(x); if (p != null) L.Add(p); } Color c; Painted = PaintLayer.Hex(ModTools.Str(d, "paint"), out c); Coat = Painted ? c : Own;
            object o; var s = d.TryGetValue("sel", out o) ? o as System.Collections.IList : null; if (s != null) foreach (object i in s) { int k = Convert.ToInt32(i, CultureInfo.InvariantCulture); if (k >= 0 && k < L.Count) Sel.Add(L[k]); } last = ""; Changed = true;
        }
        public bool CanBack { get { return back.Count > 0; } } public bool CanForth { get { return forth.Count > 0; } } public int Steps { get { return back.Count; } }
        public bool Back() { if (back.Count == 0) return false; forth.Add(State()); State(back[back.Count - 1]); back.RemoveAt(back.Count - 1); return true; }
        public bool Forth() { if (forth.Count == 0) return false; back.Add(State()); State(forth[forth.Count - 1]); forth.RemoveAt(forth.Count - 1); return true; }
        public void Calm() { last = ""; }

        // -- the picked ones --
        public PaintLayer Now { get { return Sel.Count == 1 ? Sel[0] : null; } }
        public List<PaintLayer> Mates(PaintLayer p) { return p.Group == 0 ? new List<PaintLayer> { p } : L.FindAll(delegate (PaintLayer q) { return q.Group == p.Group; }); }
        public void Pick(PaintLayer p, bool more, bool alone)
        {
            if (p == null) { if (!more) Sel.Clear(); return; } var all = alone ? new List<PaintLayer> { p } : Mates(p); if (!more) { Sel.Clear(); Sel.AddRange(all); return; }
            if (Sel.Contains(p)) Sel.RemoveAll(all.Contains); else foreach (var q in all) if (!Sel.Contains(q)) Sel.Add(q); Sort();
        }
        void Sort() { Sel.Sort(delegate (PaintLayer a, PaintLayer b) { return L.IndexOf(a).CompareTo(L.IndexOf(b)); }); }
        public PaintLayer Add(PaintLayer p) { Step(""); if (L.Count >= Most) return null; int at1 = Sel.Count > 0 ? L.IndexOf(Sel[Sel.Count - 1]) + 1 : L.Count; L.Insert(at1, p); Sel.Clear(); Sel.Add(p); return p; }
        public void Add(IList<PaintLayer> many, bool under)
        {
            Step(""); if (L.Count + many.Count > Most) return; int g = many.Count > 1 ? Free() : 0; foreach (var p in many) p.Group = g; if (under) L.InsertRange(0, many); else L.AddRange(many); Sel.Clear(); Sel.AddRange(many);
        }
        int Free() { int g = 0; foreach (var p in L) g = Math.Max(g, p.Group); return g + 1; }
        public void Remove() { if (Sel.Count == 0) return; Step(""); L.RemoveAll(Sel.Contains); Sel.Clear(); }
        // Copies, a little beside the ones they are of.
        public void Twice(IList<PaintLayer> of, double beside)
        {
            if (of.Count == 0 || L.Count + of.Count > Most) return; Step(""); var made = new List<PaintLayer>(); var groups = new Dictionary<int, int>(); foreach (var p in of) { var q = p.Copy(); q.X += beside; q.Y -= beside; q.Locked = false; int g; if (p.Group > 0) { if (!groups.TryGetValue(p.Group, out g)) groups[p.Group] = g = Free() + groups.Count; q.Group = g; } made.Add(q); }
            int at1 = 0; foreach (var p in of) at1 = Math.Max(at1, L.IndexOf(p) + 1); if (at1 == 0) at1 = L.Count; L.InsertRange(at1, made); Sel.Clear(); Sel.AddRange(made);
        }
        public void Bind() { if (Sel.Count < 2) return; Step(""); int g = Free(); int top = 0; foreach (var p in Sel) { p.Group = g; top = Math.Max(top, L.IndexOf(p)); } var s = new List<PaintLayer>(Sel); var above = L.GetRange(top + 1, L.Count - top - 1); L.RemoveAll(delegate (PaintLayer q) { return s.Contains(q) || above.Contains(q); }); L.AddRange(s); L.AddRange(above); }
        public void Unbind() { Step(""); foreach (var p in Sel) p.Group = 0; }
        // One place up or down; over a group in one go.
        public void Order(int way)
        {
            if (Sel.Count == 0) return; Sort(); var s = new List<PaintLayer>(Sel); int lo = L.IndexOf(s[0]), hi = L.IndexOf(s[s.Count - 1]); var rest = L.FindAll(delegate (PaintLayer q) { return !s.Contains(q); }); int at1;
            if (way > 0) { var next = hi + 1 < L.Count ? L[hi + 1] : null; if (next == null) at1 = rest.Count; else { var m = Mates(next); at1 = rest.IndexOf(m[m.Count - 1]) + 1; } } else { var next = lo > 0 ? L[lo - 1] : null; at1 = next == null ? 0 : rest.IndexOf(Mates(next)[0]); }
            Step("order"); rest.InsertRange(Math.Max(0, at1), s); L.Clear(); L.AddRange(rest);
        }
        // The picked ones to a place of the list (counted from the lowest one, before they are taken out).
        public void Drop(int to)
        {
            if (Sel.Count == 0) return; Sort(); var s = new List<PaintLayer>(Sel); int less = 0; for (int i = 0; i < to && i < L.Count; i++) if (s.Contains(L[i])) less++; Step(""); L.RemoveAll(s.Contains); L.InsertRange(Math.Max(0, Math.Min(L.Count, to - less)), s);
        }

        // -- the player's own pictures: beside livery.json, by name --
        public static bool Good(string file) { return Regex.IsMatch(file ?? "", @"^[A-Za-z0-9][A-Za-z0-9_-]{0,39}\.png\z") && !Bad(file); }
        // The names Windows keeps for itself.
        public static bool Bad(string name) { return Regex.IsMatch(name ?? "", @"^\s*(con|prn|aux|nul|com\d|lpt\d)\s*(\.|$)", RegexOptions.IgnoreCase); }
        public BitmapSource Picture(string file)
        {
            BitmapSource b; if (pics.TryGetValue(file, out b)) return b; if (Dir == null || !Good(file)) return null; try { b = Png(File.ReadAllBytes(Path.Combine(Dir, file))); } catch { b = null; } pics[file] = b; return b;
        }
        // Its pictures as their files say they are, before one of them is opened.
        bool Fits()
        {
            long all = 0; var seen = new HashSet<string>(StringComparer.OrdinalIgnoreCase); foreach (var p in L) if (p.Kind == "picture" && seen.Add(p.What)) { string f = Path.Combine(Dir, p.What); int w, h; if (!File.Exists(f)) continue; var head = new byte[24]; using (var s = File.OpenRead(f)) if (s.Length > 40 << 20) return false; else s.Read(head, 0, 24); if (!Measure(head, out w, out h)) continue; if (w > Side || h > Side) return false; all += (long)w * h; if (all > Points) return false; } return true;
        }
        // How large a PNG says it is. False: it isn't one.
        public static bool Measure(byte[] f, out int w, out int h)
        {
            w = h = 0; if (f.Length < 24 || f[0] != 0x89 || f[1] != 'P' || f[2] != 'N' || f[3] != 'G' || f[12] != 'I' || f[13] != 'H' || f[14] != 'D' || f[15] != 'R' || (f[16] | f[20]) > 127) return false; w = f[16] << 24 | f[17] << 16 | f[18] << 8 | f[19]; h = f[20] << 24 | f[21] << 16 | f[22] << 8 | f[23]; return w > 0 && h > 0;
        }
        public static BitmapSource Png(byte[] f)
        {
            int w, h; if (!Measure(f, out w, out h) || w > Side || h > Side) return null; using (var m = new MemoryStream(f)) { BitmapSource b = new PngBitmapDecoder(m, BitmapCreateOptions.IgnoreColorProfile, BitmapCacheOption.OnLoad).Frames[0]; var o = new WriteableBitmap(new FormatConvertedBitmap(b, PixelFormats.Pbgra32, null, 0)); o.Freeze(); return o; }
        }
        public Dictionary<string, BitmapSource> Pictures { get { return pics; } }
        // Any picture, not larger than that on its longer side.
        public static BitmapSource Decode(byte[] data, int most) { return Decode(data, most, 80000000L); }
        public static BitmapSource Decode(byte[] data, int most, long points)
        {
            BitmapSource b; using (var m = new MemoryStream(data)) { var f = BitmapFrame.Create(m, BitmapCreateOptions.IgnoreColorProfile | BitmapCreateOptions.DelayCreation, BitmapCacheOption.None); if ((long)f.PixelWidth * f.PixelHeight > points) return null; }
            using (var m = new MemoryStream(data)) b = BitmapFrame.Create(m, BitmapCreateOptions.IgnoreColorProfile, BitmapCacheOption.OnLoad); double k = (double)most / Math.Max(b.PixelWidth, b.PixelHeight); if (k < 1) b = new TransformedBitmap(b, new ScaleTransform(k, k));
            b = new FormatConvertedBitmap(b, PixelFormats.Pbgra32, null, 0); var w = new WriteableBitmap(b); w.Freeze(); return w;
        }
        // A picture of the player's comes in. Its name here, or null.
        public string Bring(string path)
        {
            try
            {
                if (new FileInfo(path).Length > 60 << 20) return null; var b = Decode(File.ReadAllBytes(path), Side); if (b == null) return null; b = Trim(b); b = Room(b); if (b == null) return null; string n = Regex.Replace(Path.GetFileNameWithoutExtension(path).Normalize(NormalizationForm.FormD), "[^A-Za-z0-9_-]+", "").Trim('-', '_'); if (n.Length > 24) n = n.Substring(0, 24); if (n == "" || !Good(n + ".png")) n = "picture";
                string f = n + ".png"; for (int i = 2; f.Equals("card.png", StringComparison.OrdinalIgnoreCase) || pics.ContainsKey(f) || Dir != null && File.Exists(Path.Combine(Dir, f)); i++) f = n + "-" + i + ".png"; pics[f] = b; return f;
            }
            catch { return null; }
        }
        // As large as there is room for beside the others: a livery that is saved can be opened again.
        BitmapSource Room(BitmapSource b)
        {
            long left = Points; foreach (var p in L) if (p.Kind == "picture") Picture(p.What); foreach (var q in pics.Values) if (q != null) left -= (long)q.PixelWidth * q.PixelHeight; long n = (long)b.PixelWidth * b.PixelHeight; if (n <= left) return b; if (left < 65536) return null;
            double k = Math.Sqrt((double)left / n) * 0.98; if (Math.Min(b.PixelWidth, b.PixelHeight) * k < 2) return null; var o = new WriteableBitmap(new TransformedBitmap(b, new ScaleTransform(k, k))); if ((long)o.PixelWidth * o.PixelHeight > left) return null; o.Freeze(); return o;
        }
        // Without the clear border around it.
        static BitmapSource Trim(BitmapSource b)
        {
            int w = b.PixelWidth, h = b.PixelHeight; var p = new int[w * h]; b.CopyPixels(p, w * 4, 0); int x0 = w, x1 = -1, y0 = h, y1 = -1; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) if (((uint)p[y * w + x] >> 24) > 8) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
            if (x1 < x0 || x0 == 0 && y0 == 0 && x1 == w - 1 && y1 == h - 1) return b; int nw = x1 - x0 + 1, nh = y1 - y0 + 1; var q = new int[nw * nh]; for (int y = 0; y < nh; y++) Array.Copy(p, (y + y0) * w + x0, q, y * nw, nw); var o = BitmapSource.Create(nw, nh, 96, 96, PixelFormats.Pbgra32, null, q, nw * 4); o.Freeze(); return o;
        }
        public void Write()
        {
            Directory.CreateDirectory(Dir); var used = new HashSet<string>(StringComparer.OrdinalIgnoreCase); foreach (var p in L) if (p.Kind == "picture") used.Add(p.What);
            foreach (string f in used) { string to = Path.Combine(Dir, f); BitmapSource b; if (File.Exists(to) || !pics.TryGetValue(f, out b) || b == null) continue; var e = new PngBitmapEncoder(); e.Frames.Add(BitmapFrame.Create(b)); using (var m = new MemoryStream()) { e.Save(m); Settings.WriteWhole(to, m.ToArray()); } }
            Settings.WriteWhole(Path.Combine(Dir, "livery.json"), Text()); foreach (string f in Directory.GetFiles(Dir, "*.png")) { string n = Path.GetFileName(f); if (Good(n) && n != "card.png" && pics.ContainsKey(n) && !used.Contains(n)) try { File.Delete(f); } catch { } } Changed = false;
        }
        // The same livery on a body of another size.
        public void Fit(double[] to)
        {
            double kx = to[0] / Size[0], ky = to[1] / Size[1], kz = to[2] / Size[2]; if (Math.Abs(kx - 1) + Math.Abs(ky - 1) + Math.Abs(kz - 1) < 0.003) return;
            foreach (var p in L) { var s = p.Side; double a = s.Flank || s == PaintSide.Around ? kz : kx, b = s == PaintSide.Top ? kz : ky, one = Math.Sqrt(a * b); p.X *= a; p.Y *= b; if (p.Reads) { p.W *= one; p.H *= one; } else { double t = Math.Abs(Math.Sin(p.Turn * Math.PI / 180)); p.W *= a + (b - a) * t; p.H *= b + (a - b) * t; } } Size = (double[])to.Clone();
        }
    }

    // A livery that isn't saved yet, kept while it is being painted: when the launcher is closed over it, or the PC goes off, it is on the Liveries
    // page the next time. One folder each in GT5\liveries\.drafts, with the name of the livery it is of in of.txt.
    static class PaintDraft
    {
        static string Root(Paths p) { return Path.Combine(p.Gt5, "liveries", ".drafts"); }
        public static string Room(Paths p) { return Path.Combine(Root(p), DateTime.UtcNow.Ticks.ToString(CultureInfo.InvariantCulture)); }
        public static List<string> All(Paths p) { var o = new List<string>(); try { if (Directory.Exists(Root(p))) foreach (string d in Directory.GetDirectories(Root(p))) if (File.Exists(Path.Combine(d, "livery.json"))) o.Add(d); } catch { } return o; }
        public static void Keep(string dir, PaintDoc d)
        {
            var o = new PaintDoc { Dir = dir }; if (!o.Take(d.Text())) return; foreach (var q in o.L) if (q.Kind == "picture") { var b = d.Picture(q.What); if (b != null) o.Pictures[q.What] = b; } o.Write(); File.WriteAllText(Path.Combine(dir, "of.txt"), d.Dir ?? "");
        }
        // Ready to be painted on.
        public static PaintDoc Open(string dir)
        {
            var d = PaintDoc.Read(dir); if (d == null) return null; foreach (var q in d.L) if (q.Kind == "picture") d.Picture(q.What); string of = ""; try { of = File.ReadAllText(Path.Combine(dir, "of.txt")).Trim(); } catch { } string home = Path.GetDirectoryName(Path.GetDirectoryName(Path.GetFullPath(dir))); bool ours = false; try { ours = of != "" && Path.GetFullPath(of).StartsWith(home + "\\", StringComparison.OrdinalIgnoreCase) && File.Exists(Path.Combine(of, "livery.json")); } catch { } d.Dir = ours ? of : null; d.Changed = true; return d;
        }
        public static void Drop(string dir) { if (dir == null) return; try { if (!Directory.Exists(dir)) return; foreach (string f in Directory.GetFiles(dir)) File.Delete(f); Directory.Delete(dir); } catch { } }
    }
}
