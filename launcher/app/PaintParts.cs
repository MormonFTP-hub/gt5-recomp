// The small controls of the livery editor: a bar that is a slider, swatches with a palette and a field of all colours, a number that is dragged or
// typed, the lines of the list of layers, the tiles, and the little car that turns the large one.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    static class PaintIcons
    {
        public const string Eye = "M1.5,8 C4,3.8 12,3.8 14.5,8 C12,12.2 4,12.2 1.5,8 Z M10,8 A2,2 0 1 1 6,8 A2,2 0 1 1 10,8", Shut = "M1.5,8 C4,3.8 12,3.8 14.5,8 C12,12.2 4,12.2 1.5,8 Z M3,13.5 L13,2.5",
            Lock = "M3.5,7.5 L12.5,7.5 L12.5,14 L3.5,14 Z M5.5,7.5 L5.5,5 A2.5,2.5 0 0 1 10.5,5 L10.5,7.5", Free = "M3.5,7.5 L12.5,7.5 L12.5,14 L3.5,14 Z M5.5,7.5 L5.5,4 A2.5,2.5 0 0 1 10.4,3.4",
            Twice = "M5.5,5.5 L13.5,5.5 L13.5,13.5 L5.5,13.5 Z M10.5,5.5 L10.5,2.5 L2.5,2.5 L2.5,10.5 L5.5,10.5", Both = "M8,2 L8,14 M5.5,4.5 L1.5,8 L5.5,11.5 Z M10.5,4.5 L14.5,8 L10.5,11.5 Z", Flip = "M2,8 L14,8 M5,5 L2,8 L5,11 M11,5 L14,8 L11,11",
            Bin = "M3,4.5 L13,4.5 M6.3,4.3 L6.3,2.6 L9.7,2.6 L9.7,4.3 M4.4,4.7 L5,13.5 L11,13.5 L11.6,4.7", Tie = "M2.5,5.5 L2.5,2.5 L5.5,2.5 M10.5,2.5 L13.5,2.5 L13.5,5.5 M13.5,10.5 L13.5,13.5 L10.5,13.5 M5.5,13.5 L2.5,13.5 L2.5,10.5 M5.5,5.5 L10.5,5.5 L10.5,10.5 L5.5,10.5 Z",
            Cut = "M4.5,11.5 A1.9,1.9 0 1 1 4.49,11.5 M11.5,11.5 A1.9,1.9 0 1 1 11.49,11.5 M4.9,11.6 L11,2.5 M11.1,11.6 L5,2.5", Pipette = "M3,13 L3.6,10.4 L9,5 L11,7 L5.6,12.4 Z M8.2,4.2 L11.8,7.8 M10,5.8 L12.2,3.6 A1,1 0 0 0 10.6,2.2 L9,4.8",
            Back = "M6,3.6 L2.8,6.8 L6,10 M3,6.8 L10,6.8 A3,3 0 0 1 10,12.8 L7,12.8", Forth = "M10,3.6 L13.2,6.8 L10,10 M13,6.8 L6,6.8 A3,3 0 0 0 6,12.8 L9,12.8", Ruler = "M2,10.5 L10.5,2 L14,5.5 L5.5,14 Z M5,7.5 L6.6,9.1 M7.2,5.3 L9.6,7.7 M9.4,3.1 L11,4.7";
    }

    // A bar that fills: its name at the left, its number at the right.
    class PaintBar : Stop
    {
        readonly double lo, hi, step; double v; readonly Func<double, string> say; readonly TextBlock num; readonly Border fill; public event Action<double> Changed = delegate { };
        public PaintBar(string name, double lo, double hi, double step, double v, Func<double, string> say)
        {
            this.lo = lo; this.hi = hi; this.step = step; this.v = v; this.say = say; Say = name; Presses = false; Height = 29; Background = Ui.Hot; Cursor = Cursors.SizeWE; Margin = new Thickness(0, 0, 0, 5); fill = new Border { Background = Ui.Off, HorizontalAlignment = HorizontalAlignment.Left, CornerRadius = new CornerRadius(4.5) };
            num = Ui.Label("", 12.5, Ui.Text); num.HorizontalAlignment = HorizontalAlignment.Right; num.Margin = new Thickness(0, 0, 10, 1); var t = Ui.Label(name, 12.5, Ui.Text); t.Margin = new Thickness(10, 0, 60, 1); var g = new Grid(); g.Children.Add(fill); g.Children.Add(t); g.Children.Add(num); Child = g; g.SizeChanged += delegate { Show(); }; Show();
            g.Background = Ui.None; g.MouseLeftButtonDown += delegate (object s, MouseButtonEventArgs e) { var sh = Ui.Above<Shell>(this); if (sh != null) sh.Put(this, false); g.CaptureMouse(); At(e.GetPosition(g).X / g.ActualWidth); e.Handled = true; }; g.MouseMove += delegate (object s, MouseEventArgs e) { if (g.IsMouseCaptured) At(e.GetPosition(g).X / g.ActualWidth); }; g.MouseLeftButtonUp += delegate { g.ReleaseMouseCapture(); };
        }
        public double Now { get { return v; } set { v = Math.Max(lo, Math.Min(hi, value)); Show(); } }
        void At(double k) { To(lo + (hi - lo) * Math.Max(0, Math.Min(1, k))); }
        void To(double x) { x = Math.Max(lo, Math.Min(hi, Math.Round(x / step) * step)); if (Math.Abs(x - v) < step / 100) return; v = x; Show(); Changed(v); }
        void Show() { num.Text = say(v); var g = (Grid)Child; if (g.ActualWidth > 0) fill.Width = Math.Max(0, (v - lo) / (hi - lo) * g.ActualWidth); }
        protected override void Look() { base.Look(); if (fill != null) fill.Background = over || mark ? Ui.Red : Ui.Off; }
        public override bool On(NavKey k) { if (k != NavKey.Left && k != NavKey.Right) return false; To(v + (k == NavKey.Right ? step : -step)); return true; }
    }

    // A letter and a number: dragged to the side, clicked to type, left and right.
    class PaintNumber : Stop
    {
        readonly TextBlock text; readonly double step; double v; readonly string unit; TextBox box; bool drags; double from, was; public event Action<double> Changed = delegate { };
        public PaintNumber(string letter, string name, double v, double step, string unit)
        {
            this.v = v; this.step = step; this.unit = unit; Say = name; ToolTip = name; Presses = false; Height = 27; Background = Ui.Hot; Cursor = Cursors.SizeWE; Margin = new Thickness(0, 0, 4, 4); var l = Ui.Label(letter, 12, Ui.Dim); l.Margin = new Thickness(8, 0, 0, 1); text = Ui.Label("", 12.5, Ui.Text); text.HorizontalAlignment = HorizontalAlignment.Right; text.Margin = new Thickness(0, 0, 8, 1);
            var g = new Grid { Background = Ui.None }; g.Children.Add(l); g.Children.Add(text); Child = g; Show();
            g.MouseLeftButtonDown += delegate (object s, MouseButtonEventArgs e) { if (box != null) return; var sh = Ui.Above<Shell>(this); if (sh != null) sh.Put(this, false); from = e.GetPosition(null).X; was = this.v; drags = false; g.CaptureMouse(); e.Handled = true; };
            g.MouseMove += delegate (object s, MouseEventArgs e) { if (!g.IsMouseCaptured) return; double d = e.GetPosition(null).X - from; if (!drags && Math.Abs(d) < 3) return; drags = true; To(was + Math.Round(d / 2) * this.step); }; g.MouseLeftButtonUp += delegate { if (!g.IsMouseCaptured) return; g.ReleaseMouseCapture(); if (!drags) Type(); };
        }
        public double Now { get { return v; } set { v = value; Show(); } }
        void Show() { text.Text = v.ToString("0.#", CultureInfo.CurrentCulture) + unit; }
        void To(double x) { x = Math.Round(x * 10) / 10; if (x == v) return; v = x; Show(); Changed(v); Show(); }
        void Type()
        {
            if (box != null) return; var g = (Grid)Child; box = new TextBox { Text = v.ToString("0.#", CultureInfo.CurrentCulture), Background = Ui.Bg, Foreground = Ui.Text, CaretBrush = Ui.Text, SelectionBrush = Ui.Red, BorderThickness = new Thickness(0), FontSize = 12.5, VerticalContentAlignment = VerticalAlignment.Center, HorizontalContentAlignment = HorizontalAlignment.Right, Padding = new Thickness(0, 0, 6, 0), MaxLength = 8 }; g.Children.Add(box);
            box.LostKeyboardFocus += delegate { End(true); }; box.PreviewKeyDown += delegate (object s, KeyEventArgs e) { if (e.Key != Key.Enter && e.Key != Key.Escape) return; e.Handled = true; End(e.Key == Key.Enter); Focus(); }; Dispatcher.BeginInvoke(new Action(delegate { if (box != null) { box.Focus(); box.SelectAll(); } }));
        }
        void End(bool take) { if (box == null) return; var b = box; box = null; ((Grid)Child).Children.Remove(b); double x; if (take && (double.TryParse(b.Text, NumberStyles.Float, CultureInfo.CurrentCulture, out x) || double.TryParse(b.Text, NumberStyles.Float, CultureInfo.InvariantCulture, out x))) To(x); }
        protected override void Look() { base.Look(); Background = over || mark ? Ui.Off : Ui.Hot; }
        public override bool On(NavKey k) { if (k == NavKey.Ok) Type(); else if (k == NavKey.Left) To(v - step); else if (k == NavKey.Right) To(v + step); else return false; return true; }
    }

    // One of two or three colours of a layer, the one being changed larger.
    class PaintSwatch : Stop
    {
        readonly Border dot; bool on; Color c;
        public PaintSwatch(string name, Color c, Action pick) { Say = name; ToolTip = name; Cursor = Cursors.Hand; Width = 46; Height = 34; Margin = new Thickness(0, 0, 5, 0); Click += pick; dot = new Border { CornerRadius = new CornerRadius(5), Margin = new Thickness(3) }; Child = dot; Colour = c; }
        public Color Colour { get { return c; } set { c = value; dot.Background = Back(c); } }
        public bool Active { set { on = value; Look(); } }
        protected override void Look() { base.Look(); if (!mark) BorderBrush = on ? Ui.Red : over ? Ui.Off : Ui.None; }
        // The colour, or the squares that stand for none.
        public static Brush Back(Color c)
        {
            if (c.A > 0) return new SolidColorBrush(c); var d = new DrawingGroup(); using (var dc = d.Open()) { dc.DrawRectangle(Ui.Text, null, new Rect(0, 0, 10, 10)); dc.DrawRectangle(Ui.Knob, null, new Rect(0, 0, 5, 5)); dc.DrawRectangle(Ui.Knob, null, new Rect(5, 5, 5, 5)); } return new DrawingBrush(d) { TileMode = TileMode.Tile, Viewport = new Rect(0, 0, 10, 10), ViewportUnits = BrushMappingMode.Absolute };
        }
    }

    // A square of twenty-four, then all of them: light and strong in the field, the hue below.
    class PaintColours : StackPanel
    {
        static readonly int[] C = { 0xFFFFFF, 0xC4C9D1, 0x7C828D, 0x3D424C, 0x111318, 0xF1E4C3, 0xC8A877, 0x8A5A32, 0x8C1119, 0xE1222B, 0xF26B1D, 0xF7A81B, 0xFFDD2E, 0xB5DC3A, 0x3FA84A, 0x175C33, 0x19A79C, 0x7FD0F2, 0x2B8FE3, 0x1D4FC4, 0x14245C, 0x6B3FC0, 0xF05FA6, 0xB04CD0 };
        readonly Board board; readonly All all; Color now; double hue; bool none; public event Action<Color> Changed = delegate { };
        public PaintColours(Color c, bool none) { this.none = none; board = new Board(this); all = new All(this); Children.Add(board); Children.Add(all); Now = c; }
        public Color Now { get { return now; } set { now = value; double h, s, v; Hsv(value, out h, out s, out v); if (s > 0.02 && v > 0.02) hue = h; board.InvalidateVisual(); all.Again(); } }
        void Take(Color c) { Now = c; Changed(c); }
        int Many { get { return C.Length + (none ? 1 : 0); } }
        Color Of(int i) { return i < C.Length ? Ui.Rgb(C[i]) : Color.FromArgb(0, 255, 255, 255); }
        public static void Hsv(Color c, out double h, out double s, out double v) { double r = c.R / 255.0, g = c.G / 255.0, b = c.B / 255.0, hi = Math.Max(r, Math.Max(g, b)), lo = Math.Min(r, Math.Min(g, b)), d = hi - lo; v = hi; s = hi <= 0 ? 0 : d / hi; h = d <= 0 ? 0 : hi == r ? ((g - b) / d + 6) % 6 : hi == g ? (b - r) / d + 2 : (r - g) / d + 4; h /= 6; }
        public static Color Rgb(double h, double s, double v) { h = (h - Math.Floor(h)) * 6; int i = (int)h; double f = h - i, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), r = i == 0 || i == 5 ? v : i == 1 ? q : i == 4 ? t : p, g = i == 1 || i == 2 ? v : i == 0 ? t : i == 3 ? q : p, b = i == 3 || i == 4 ? v : i == 2 ? t : i == 5 ? q : p; return Color.FromRgb((byte)Math.Round(r * 255), (byte)Math.Round(g * 255), (byte)Math.Round(b * 255)); }

        class Board : Stop
        {
            readonly PaintColours p; int at = -1; readonly int cols = 8; public Board(PaintColours p) { this.p = p; Presses = false; Say = T.Get("le.colour"); Cursor = Cursors.Hand; BorderThickness = new Thickness(0); Margin = new Thickness(0, 0, 0, 7); Width = 220; Height = 26.5 * ((p.Many + cols - 1) / cols); }
            int Now { get { for (int i = 0; i < p.Many; i++) if (p.Of(i) == p.now || p.Of(i).A == 0 && p.now.A == 0) return i; return -1; } }
            Rect Cell(int i) { double w = Width / cols; return new Rect(i % cols * w + 1.5, i / cols * 26.5 + 1.5, w - 3, 23.5); }
            protected override void OnRender(DrawingContext dc) { dc.DrawRectangle(Ui.None, null, new Rect(RenderSize)); int now = Now; for (int i = 0; i < p.Many; i++) { var r = Cell(i); dc.DrawRoundedRectangle(PaintSwatch.Back(p.Of(i)), null, r, 4, 4); if (i == now) dc.DrawRoundedRectangle(null, new Pen(Ui.Bg, 4), r, 4, 4); if (i == now || i == at && (over || mark)) { r.Inflate(0.5, 0.5); dc.DrawRoundedRectangle(null, new Pen(Ui.Text, 2), r, 4, 4); } } }
            int Hit(Point q) { for (int i = 0; i < p.Many; i++) if (Cell(i).Contains(q)) return i; return -1; }
            protected override void Look() { InvalidateVisual(); }
            protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); int i = Hit(e.GetPosition(this)); if (i != at) { at = i; InvalidateVisual(); } }
            protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); int i = Hit(e.GetPosition(this)); if (i >= 0) p.Take(p.Of(i)); e.Handled = true; }
            public override bool On(NavKey k) { int n = Now, to = k == NavKey.Left ? n - 1 : k == NavKey.Right ? n + 1 : k == NavKey.Up ? n - cols : k == NavKey.Down ? n + cols : -1; if (n < 0 && (k == NavKey.Left || k == NavKey.Right)) to = 0; if (k == NavKey.Ok) { p.all.Type(); return true; } if (to < 0 || to >= p.Many || (k == NavKey.Down || k == NavKey.Up) && n < 0) return k == NavKey.Left || k == NavKey.Right; at = to; p.Take(p.Of(to)); return true; }
        }
        class All : Stop
        {
            readonly PaintColours p; readonly Image field = new Image { Stretch = Stretch.Fill }, bar = new Image { Stretch = Stretch.Fill, Height = 14, VerticalAlignment = VerticalAlignment.Bottom }; readonly Pins pins; static BitmapSource rainbow; int grabbed;
            public All(PaintColours p)
            {
                this.p = p; Presses = false; Say = T.Get("le.colour"); Cursor = Cursors.Cross; Width = 220; Height = 100; BorderThickness = new Thickness(0); Margin = new Thickness(0, 0, 0, 8); if (rainbow == null) { var q = new int[96]; for (int i = 0; i < 96; i++) { var c = Rgb(i / 96.0, 1, 1); q[i] = 255 << 24 | c.R << 16 | c.G << 8 | c.B; } rainbow = BitmapSource.Create(96, 1, 96, 96, PixelFormats.Bgr32, null, q, 384); rainbow.Freeze(); }
                bar.Source = rainbow; field.Margin = new Thickness(0, 0, 0, 20); field.Height = 80; field.VerticalAlignment = VerticalAlignment.Top; pins = new Pins(p); var g = new Grid { Background = Ui.None, Clip = new RectangleGeometry(new Rect(0, 0, 220, 100), 4, 4) }; g.Children.Add(field); g.Children.Add(bar); g.Children.Add(pins); Child = g;
            }
            double shown = -1;
            public void Again() { if (Math.Abs(shown - p.hue) > 0.001) { shown = p.hue; const int W = 44, H = 20; var q = new int[W * H]; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { var c = Rgb(p.hue, x / (W - 1.0), 1 - y / (H - 1.0)); q[y * W + x] = 255 << 24 | c.R << 16 | c.G << 8 | c.B; } var b = BitmapSource.Create(W, H, 96, 96, PixelFormats.Bgr32, null, q, W * 4); b.Freeze(); field.Source = b; } pins.InvalidateVisual(); }
            protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e) { base.OnMouseLeftButtonDown(e); if (e.ClickCount == 2) { Type(); return; } grabbed = e.GetPosition(this).Y > 83 ? 2 : 1; CaptureMouse(); At(e.GetPosition(this)); e.Handled = true; }
            protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); if (grabbed > 0 && IsMouseCaptured) At(e.GetPosition(this)); }
            protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); grabbed = 0; ReleaseMouseCapture(); e.Handled = true; }
            void At(Point q) { double x = Math.Max(0, Math.Min(1, q.X / 220)), h, s, v; Hsv(p.now.A == 0 ? Colors.White : p.now, out h, out s, out v); if (grabbed == 2) { p.hue = Math.Min(0.9999, x); if (s < 0.05) s = 0.85; if (v < 0.05) v = 0.9; } else { s = x; v = 1 - Math.Max(0, Math.Min(1, q.Y / 80)); } double keep = p.hue; var c = Rgb(p.hue, s, v); p.now = c; p.hue = keep; p.board.InvalidateVisual(); Again(); p.Changed(c); }
            public void Type() { var s = Ui.Above<Shell>(this); if (s != null) Sheets.Type(s, T.Get("le.colour"), PaintLayer.Hex(p.now), "#E1222B", 7, T.Get("ok"), delegate (string t) { Color c; if (!PaintLayer.Hex(t, out c)) return false; p.Take(c); return true; }); }
            protected override void Look() { if (pins != null) { pins.Mark = mark; pins.InvalidateVisual(); } }
            public override bool On(NavKey k) { if (k == NavKey.Ok) { Type(); return true; } if (k != NavKey.Left && k != NavKey.Right) return false; double h, s, v; Hsv(p.now.A == 0 ? Colors.White : p.now, out h, out s, out v); if (s < 0.05) s = 0.85; if (v < 0.05) v = 0.9; double to = p.hue + (k == NavKey.Right ? 0.02 : -0.02); to -= Math.Floor(to); var c = Rgb(to, s, v); p.now = c; p.hue = to; p.board.InvalidateVisual(); Again(); p.Changed(c); return true; }
        }
        class Pins : FrameworkElement
        {
            readonly PaintColours p; public bool Mark; public Pins(PaintColours p) { this.p = p; IsHitTestVisible = false; }
            protected override void OnRender(DrawingContext dc) { double h, s, v; Hsv(p.now, out h, out s, out v); if (p.now.A > 0) { var at = new Point(Math.Max(7, Math.Min(213, s * 220)), Math.Max(7, Math.Min(73, (1 - v) * 80))); dc.DrawEllipse(new SolidColorBrush(p.now), new Pen(Ui.Bg, 4), at, 6, 6); dc.DrawEllipse(null, new Pen(Ui.Text, 2), at, 6, 6); } double x = Math.Max(3, Math.Min(217, p.hue * 220)); dc.DrawRoundedRectangle(null, new Pen(Ui.Bg, 4), new Rect(x - 3, 87, 6, 12), 2, 2); dc.DrawRoundedRectangle(null, new Pen(Ui.Text, 2), new Rect(x - 3, 87, 6, 12), 2, 2); if (Mark) dc.DrawRoundedRectangle(null, new Pen(Ui.Text, 2), new Rect(1, 1, 218, 98), 4, 4); }
        }
    }

    // A drawing that can be pressed, or taken onto the car with the mouse.
    class PaintTile : Stop
    {
        public Action<MouseEventArgs> Drags; Point from; readonly Brush back; public bool Chosen;
        public PaintTile(ImageSource pic, string say, double w, double h, double air, Brush back, Action a)
        {
            Say = say; Cursor = Cursors.Hand; Width = w; Height = h; Margin = new Thickness(0, 0, 5, 5); this.back = back; Click += a; var i = new Image { Source = pic, Stretch = Stretch.Uniform, Margin = new Thickness(air) }; RenderOptions.SetBitmapScalingMode(i, BitmapScalingMode.HighQuality); Child = i; Look();
        }
        protected override void Look() { base.Look(); Background = over || mark ? (back == null ? Ui.Off : Ui.Text) : back ?? Ui.Hot; if (Chosen && !mark) BorderBrush = Ui.Red; }
        protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e) { from = e.GetPosition(this); base.OnMouseLeftButtonDown(e); }
        protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); if (down && Drags != null && e.LeftButton == MouseButtonState.Pressed && (e.GetPosition(this) - from).Length > 8) { down = false; Drags(e); } }
        protected override void OnMouseLeave(MouseEventArgs e) { bool was = down; base.OnMouseLeave(e); if (was && Drags != null && e.LeftButton == MouseButtonState.Pressed) Drags(e); }
    }

    // One of the things to add, at the foot: a drawing over its word.
    class PaintKind : Stop
    {
        bool on; public bool Active { set { if (on != value) { on = value; Look(); } } }
        public PaintKind(string word, ImageSource pic, Action a)
        {
            Say = word; Cursor = Cursors.Hand; Width = 74; Height = 62; Click += a; CornerRadius = new CornerRadius(8); var i = new Image { Source = pic, Width = 48, Height = 30, Stretch = Stretch.Uniform }; var t = Ui.Label(word, 11.5, Ui.Text); t.HorizontalAlignment = HorizontalAlignment.Center; t.Margin = new Thickness(0, 4, 0, 0); var p = new StackPanel { VerticalAlignment = VerticalAlignment.Center }; p.Children.Add(i); p.Children.Add(t); Child = p;
        }
        protected override void Look() { base.Look(); Background = on ? Ui.Red : over || mark ? Ui.Hot : Ui.None; }
    }

    // A line of the list of layers: one, or a group that is closed.
    class PaintRow : Stop
    {
        public PaintLayer P; public bool Whole, Quiet; bool chosen; public bool Chosen { get { return chosen; } set { chosen = value; Look(); } } public int Lo, Hi; public Action<bool, bool> Picks = delegate { }; public Action Menu = delegate { }, Twice = delegate { }; public Func<int, bool> Moves; public Action<PaintRow, MouseEventArgs, int> Drags = delegate { }; Point from; bool drags; readonly IconBtn eye, key; readonly bool off, locked;
        public PaintRow(string name, ImageSource pic, Brush back, bool off, bool locked, double inset, Action see, Action hold, Action opens, bool open)
        {
            this.off = off; this.locked = locked; Say = name; Cursor = Cursors.Hand; Height = 36; Presses = false; Padding = new Thickness(4 + inset, 0, 0, 0); Margin = new Thickness(0, 0, 0, 1); var d = new DockPanel(); var i = new Border { Width = 42, Height = 28, CornerRadius = new CornerRadius(4), Background = back ?? Ui.Off, Margin = new Thickness(0, 0, 8, 0), Child = new Image { Source = pic, Stretch = Stretch.Uniform, Margin = new Thickness(opens == null ? 3 : 0) }, ClipToBounds = true }; DockPanel.SetDock(i, Dock.Left); d.Children.Add(i);
            if (see != null) { eye = new IconBtn(off ? PaintIcons.Shut : PaintIcons.Eye, T.Get(off ? "pt.show" : "pt.hide"), 26, see) { CanStop = false }; DockPanel.SetDock(eye, Dock.Right); d.Children.Add(eye); key = new IconBtn(locked ? PaintIcons.Lock : PaintIcons.Free, T.Get(locked ? "pt.free" : "pt.lock"), 24, hold) { CanStop = false }; DockPanel.SetDock(key, Dock.Right); d.Children.Add(key); }
            if (opens != null) { var o = new IconBtn(open ? Ui.Down : Ui.Right, name, 22, opens) { CanStop = false }; DockPanel.SetDock(o, Dock.Left); d.Children.Insert(0, o); }
            d.Children.Add(Ui.Label(name, 13, off ? Ui.Dim : Ui.Text)); Child = d; Look();
        }
        protected override void Look() { base.Look(); Background = Chosen ? Ui.Off : over || mark ? Ui.Hot : Ui.None; if (!mark) BorderBrush = Chosen && !Quiet ? Ui.Red : Ui.None; if (eye == null) return; eye.Visibility = off || over || mark ? Visibility.Visible : Visibility.Hidden; key.Visibility = locked || over || mark ? Visibility.Visible : Visibility.Hidden; }
        protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e) { base.OnMouseLeftButtonDown(e); from = e.GetPosition(null); drags = false; CaptureMouse(); e.Handled = true; if (e.ClickCount == 2) Twice(); }
        protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); if (!IsMouseCaptured) return; if (!drags && (e.GetPosition(null) - from).Length < 6) return; drags = true; Drags(this, e, 1); }
        protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); if (!IsMouseCaptured) return; ReleaseMouseCapture(); e.Handled = true; if (drags) { drags = false; Drags(this, e, 2); return; } Picks((Keyboard.Modifiers & ModifierKeys.Control) != 0, (Keyboard.Modifiers & ModifierKeys.Shift) != 0); }
        protected override void OnMouseRightButtonUp(MouseButtonEventArgs e) { base.OnMouseRightButtonUp(e); e.Handled = true; if (!Chosen) Picks(false, false); Menu(); }
        public override bool On(NavKey k) { if (k == NavKey.Ok) { Picks(false, false); return true; } if (k == NavKey.Right && P != null) { if (!Chosen) Picks(false, false); Menu(); return true; } if ((k == NavKey.Prev || k == NavKey.Next) && Moves != null) return Moves(k == NavKey.Prev ? 1 : -1); return false; }
    }

    // The car from above, small: it lies as one looks at the large one; a click on a side goes there.
    class PaintTurn : Stop
    {
        readonly PaintStage s; int at = -1, near = -1; static readonly PaintSide[] Ring = { PaintSide.Front, PaintSide.Left, PaintSide.Back, PaintSide.Right, PaintSide.Top };
        public PaintTurn(PaintStage s) { this.s = s; Presses = false; Say = T.Get("pt.car"); Width = 92; Height = 92; CornerRadius = new CornerRadius(46); Cursor = Cursors.Hand; BorderThickness = new Thickness(0); }
        protected override void Look() { InvalidateVisual(); }
        int Hit(Point p)
        {
            double a = (180 + s.Eye.Yaw) * Math.PI / 180, x = p.X - 46, y = p.Y - 46, u = x * Math.Cos(a) + y * Math.Sin(a), v = -x * Math.Sin(a) + y * Math.Cos(a); if (Math.Sqrt(x * x + y * y) > 46) return -1; if (Math.Abs(u) < 10 && Math.Abs(v) < 15) return 4; if (Math.Abs(v) > Math.Abs(u) * 1.7) return v < 0 ? 0 : 2; return u < 0 ? 1 : 3;
        }
        protected override void OnRender(DrawingContext dc)
        {
            dc.DrawEllipse(Ui.Glass, mark ? new Pen(Ui.Text, 1.5) : null, new Point(46, 46), 45, 45); dc.PushTransform(new RotateTransform(180 - s.Eye.Yaw, 46, 46)); int hot = over ? near : mark ? at : -1;
            dc.DrawRoundedRectangle(Ui.Text, null, new Rect(31, 14, 30, 64), 9, 11); var glass = Ui.Bg; dc.DrawGeometry(hot == 4 ? Ui.Red : glass, null, Geometry.Parse("M34,38 C38,34 54,34 58,38 L56,44 L36,44 Z M36.5,60 L55.5,60 L57.5,66 C54,69 38,69 34.5,66 Z")); if (hot == 4) dc.DrawRoundedRectangle(Ui.Red, null, new Rect(36, 44, 20, 17), 2, 2);
            dc.DrawGeometry(Ui.Off, null, Geometry.Parse("M27.5,24 L31,24 L31,34 L27.5,34 Z M61,24 L64.5,24 L64.5,34 L61,34 Z M27.5,58 L31,58 L31,68 L27.5,68 Z M61,58 L64.5,58 L64.5,68 L61,68 Z")); string[] arc = { "M33,10 C40,5.5 52,5.5 59,10", "M24,22 L24,70", "M33,82 C40,86.5 52,86.5 59,82", "M68,22 L68,70" }; if (hot >= 0 && hot < 4) dc.DrawGeometry(null, new Pen(Ui.Red, 4) { StartLineCap = PenLineCap.Round, EndLineCap = PenLineCap.Round }, Geometry.Parse(arc[hot])); dc.DrawGeometry(Ui.Red, null, Geometry.Parse("M36,18 L41,15.6 L41,18.6 L36,21 Z M56,18 L51,15.6 L51,18.6 L56,21 Z")); dc.Pop();
        }
        protected override void OnMouseMove(MouseEventArgs e) { base.OnMouseMove(e); int h = Hit(e.GetPosition(this)); if (h != near) { near = h; InvalidateVisual(); } }
        protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); int h = Hit(e.GetPosition(this)); e.Handled = true; if (h >= 0) s.See(Ring[h]); }
        public override bool On(NavKey k) { if (k == NavKey.Ok) { at = (at + 1) % 5; s.See(Ring[at]); InvalidateVisual(); return true; } if (k != NavKey.Left && k != NavKey.Right) return false; at = at < 0 || at > 3 ? 0 : (at + (k == NavKey.Right ? 1 : 3)) % 4; s.See(Ring[at]); InvalidateVisual(); return true; }
    }
}
