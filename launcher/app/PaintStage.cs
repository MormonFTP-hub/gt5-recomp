// The livery editor's stage: the car, turned and painted with the mouse. What is picked has a frame that lies on the body; it is moved over the car
// from the door to the roof, stretched at its sides, sized at its corners, turned at its knob, and it holds on to the car's middle, the axles and
// the other layers. With the keyboard and a controller Ok takes hold of it: move, size, turn, then the car itself.
using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Media.Imaging;
using System.Windows.Threading;

namespace Gt5Launcher
{
    // How far out the body is at each place of a side: frames and guides lie on it.
    class PaintDeep
    {
        const double C = 0.03; const int Nx = 240, Ny = 240; readonly float[][] m = new float[5][]; readonly PaintBody b;
        public PaintDeep(PaintBody b)
        {
            this.b = b; for (int i = 0; i < 5; i++) { m[i] = new float[Nx * Ny]; for (int k = 0; k < Nx * Ny; k++) m[i][k] = float.NaN; }
            for (int i = 0; i < b.Drawn; i++)
            {
                int v0 = b.T[3 * i], v1 = b.T[3 * i + 1], v2 = b.T[3 * i + 2]; byte t = b.M[v0]; if (t == PaintBody.Tyre || t == PaintBody.Rim || t == PaintBody.Dark) continue; v0 *= 3; v1 *= 3; v2 *= 3;
                double nx = b.N[v0] + b.N[v1] + b.N[v2], ny = b.N[v0 + 1] + b.N[v1 + 1] + b.N[v2 + 1], nz = b.N[v0 + 2] + b.N[v1 + 2] + b.N[v2 + 2];
                double ex = b.P[v1] - b.P[v0], ey = b.P[v1 + 1] - b.P[v0 + 1], ez = b.P[v1 + 2] - b.P[v0 + 2], fx = b.P[v2] - b.P[v0], fy = b.P[v2 + 1] - b.P[v0 + 1], fz = b.P[v2 + 2] - b.P[v0 + 2]; int n = Math.Min(80, 1 + (int)(Math.Sqrt(Math.Max(ex * ex + ey * ey + ez * ez, fx * fx + fy * fy + fz * fz)) / C * 1.5));
                for (int s = 0; s < 5; s++)
                {
                    var side = PaintSide.All[s]; if (nx * side.D[0] + ny * side.D[1] + nz * side.D[2] < 0.25) continue; var o = m[s];
                    for (int g = 0; g <= n; g++) for (int h = 0; h <= n - g; h++) { double p = (double)g / n, q = (double)h / n, x = b.P[v0] + p * ex + q * fx, y = b.P[v0 + 1] + p * ey + q * fy, z = b.P[v0 + 2] + p * ez + q * fz; Point a = side.On(x, y, z); int cx = (int)(a.X / C + Nx / 2.0), cy = (int)(a.Y / C + Ny / 2.0); if (cx < 0 || cy < 0 || cx >= Nx || cy >= Ny) continue; float d = (float)(x * side.D[0] + y * side.D[1] + z * side.D[2]); int at = cy * Nx + cx; if (!(o[at] >= d)) o[at] = d; }
                }
            }
            for (int s = 0; s < 5; s++) for (int k = 0; k < 26; k++) { var o = m[s]; if (k > 22) { m[s] = Smooth(o); continue; } var q = (float[])o.Clone(); for (int y = 1; y + 1 < Ny; y++) for (int x = 1; x + 1 < Nx; x++) { int at = y * Nx + x; if (!float.IsNaN(o[at])) continue; float u = 0; int c = 0; foreach (int d in new[] { -1, 1, -Nx, Nx }) if (!float.IsNaN(o[at + d])) { u += o[at + d]; c++; } if (c > 0) q[at] = u / c; } m[s] = q; }
        }
        static float[] Smooth(float[] o)
        {
            var q = (float[])o.Clone(); for (int y = 2; y + 2 < Ny; y++) for (int x = 2; x + 2 < Nx; x++) { int at = y * Nx + x; if (float.IsNaN(o[at])) continue; float u = 0; int c = 0; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { float v = o[at + j * Nx + i]; if (!float.IsNaN(v)) { u += v; c++; } } q[at] = u / c; } return q;
        }
        public double At(PaintSide s, double x, double y, double none)
        {
            int k = Array.IndexOf(PaintSide.All, s); if (k > 4) k = 0; var o = m[k]; double a = x / C + Nx / 2.0 - 0.5, b2 = y / C + Ny / 2.0 - 0.5; int i = (int)Math.Floor(a), j = (int)Math.Floor(b2); if (i < 0 || j < 0 || i + 1 >= Nx || j + 1 >= Ny) return none; double p = a - i, q = b2 - j;
            double v = (o[j * Nx + i] * (1 - p) + o[j * Nx + i + 1] * p) * (1 - q) + (o[(j + 1) * Nx + i] * (1 - p) + o[(j + 1) * Nx + i + 1] * p) * q; if (!double.IsNaN(v)) return v; float w = o[(q < 0.5 ? j : j + 1) * Nx + (p < 0.5 ? i : i + 1)]; return float.IsNaN(w) ? none : w;
        }
        public double Usual(PaintSide s) { return s.Name == "top" ? b.Hi[1] * 0.75 : s.Name == "front" ? b.Hi[2] * 0.95 : s.Name == "back" ? -b.Lo[2] * 0.95 : b.Hi[0] * 0.96; }
    }

    class PaintStage : Stop
    {
        public readonly PaintDoc D; public readonly PaintLook Eye; readonly PaintDeep deep; readonly Image pic = new Image { Stretch = Stretch.Fill }; readonly Marks marks; WriteableBitmap map; readonly DispatcherTimer fine;
        public event Action Chose = delegate { }, Moved = delegate { }, Words = delegate { }, Done = delegate { }; public Action<Color> Pipette;      // Pipette: the next click takes a colour from the car
        public int Hold; public double PadLeft, PadRight, PadBottom; public bool Quick = true; int passes; bool turned = true, waits; double scale = 1; PaintRay[] rays = new PaintRay[0]; new PaintLayer over; readonly Border chip; readonly TextBlock chipText;

        public PaintStage(PaintDoc d, PaintBody b)
        {
            D = d; Presses = false; CornerRadius = new CornerRadius(8); ClipToBounds = true; Say = T.Get("m.livery"); Eye = new PaintLook(b) { Ty = b.Height * 0.44, Tz = (b.Lo[2] + b.Hi[2]) / 2, Far = b.Length * 1.62 + 0.4 }; deep = new PaintDeep(b); marks = new Marks(this);
            chipText = Ui.Label("", 13, Ui.Text); chip = new Border { Background = Ui.Red, CornerRadius = new CornerRadius(5), Padding = new Thickness(10, 4, 10, 5), HorizontalAlignment = HorizontalAlignment.Center, VerticalAlignment = VerticalAlignment.Top, Margin = new Thickness(0, 14, 0, 0), Child = chipText, Visibility = Visibility.Collapsed, IsHitTestVisible = false };
            RenderOptions.SetBitmapScalingMode(pic, BitmapScalingMode.HighQuality); var g = new Grid { ClipToBounds = true }; g.Children.Add(pic); g.Children.Add(marks); g.Children.Add(chip); Child = g; g.SizeChanged += delegate { Again(true); };
            fine = new DispatcherTimer(DispatcherPriority.ApplicationIdle) { Interval = TimeSpan.FromMilliseconds(140) }; fine.Tick += delegate { if (passes >= 8 || does != Nothing1 || Mouse.LeftButton == MouseButtonState.Pressed) { fine.Stop(); return; } if (less > 0) { Work(true); fine.Stop(); fine.Interval = TimeSpan.FromMilliseconds(30); fine.Start(); return; } fine.Interval = TimeSpan.FromMilliseconds(15); Eye.Next(rays, passes++); Blit(); };
        }
        public PaintBody Body { get { return Eye.Body; } }

        // -- the picture --
        public void Again(bool turn)
        {
            if (turn) { turned = true; Turned(); } if (Ui.Still) { Work(); return; } if (waits) return; waits = true; Dispatcher.BeginInvoke(DispatcherPriority.Render, new Action(delegate { waits = false; Work(); }));
        }
        double Dense { get { double ppm = Math.Min(Eye.H, Eye.W * 0.62) / 2 / Math.Tan(Eye.Fov * Math.PI / 360) / Math.Max(0.6, Eye.Far - 0.8); return Math.Max(160, Math.Min(1500, ppm * 1.15)); } }
        // While the car turns, and only where a picture takes too long for that, it is drawn smaller; full size again as soon as it stands.
        static readonly double[] Less = { 1, 0.76, 0.58 }; int slow, less;
        void Work() { Work(false); }
        void Work(bool full)
        {
            double w = marks.ActualWidth, h = marks.ActualHeight; if (w < 20 || h < 20) return; var src = PresentationSource.FromVisual(this); double dpi = Ui.Zoom * (src == null ? 1 : src.CompositionTarget.TransformToDevice.M11); double most = Ui.Still ? 2.4e6 : 1.3e6; if (w * dpi * h * dpi > most) dpi = Math.Sqrt(most / w / h); if (!turned && less > 0) full = true; less = full || Ui.Still ? 0 : slow; dpi *= Less[less]; var time = System.Diagnostics.Stopwatch.StartNew(); bool all = turned;
            int pw = Math.Max(16, (int)(w * dpi)), ph = Math.Max(16, (int)(h * dpi)); scale = pw / w; if (pw != Eye.W || ph != Eye.H) { Eye.Size(pw, ph); map = null; turned = true; } Eye.Wear(D); Eye.Ox = (PadLeft - PadRight) / 2 * scale; Eye.Oy = -PadBottom / 2 * scale; rays = PaintArt.Rays(D, D.L, Dense);
            if (Ui.Still) { for (int i = 0; i < 8; i++) Eye.Next(rays, i); passes = 8; }
            else { if (turned || passes > 1) Eye.Stand(0, 0); Eye.Draw(rays, false); passes = 1; fine.Stop(); fine.Interval = TimeSpan.FromMilliseconds(140); fine.Start(); }
            turned = false; Blit(); marks.InvalidateVisual(); if (Ui.Still || full || !all || less != slow) return; double ms = time.Elapsed.TotalMilliseconds; if (ms > 40 && slow < 2) slow++; else if (slow > 0 && ms * Math.Pow(Less[slow - 1] / Less[slow], 2) < 26) slow--;
        }
        void Blit() { if (map == null) { map = new WriteableBitmap(Eye.W, Eye.H, 96, 96, PixelFormats.Bgr32, null); pic.Source = map; } map.WritePixels(new Int32Rect(0, 0, Eye.W, Eye.H), Eye.Out, Eye.W * 4, 0); }
        public BitmapSource Card(int w, int h) { return Card(D, Body, 38, w, h); }
        public static BitmapSource Card(PaintDoc d, PaintBody b, double yaw, int w, int h)
        {
            double far = Math.Max(1.42 * 16 / 9 * h / w, 1.42) * b.Length + 0.4; if ((double)w / h < 1.5) far *= 0.86; var e = new PaintLook(b) { Yaw = yaw, Pitch = 9, Far = far, Ty = b.Height * 0.46, Tz = (b.Lo[2] + b.Hi[2]) / 2 }; e.Wear(d); return e.Picture(PaintArt.Rays(d, d.L, w / 4.6), w, h, 8);
        }

        // -- the eye --
        DispatcherTimer glide; double y0, p0, y1, p1, f0, f1; DateTime since;
        public void Look(double yaw, double pitch, double far)
        {
            y0 = Eye.Yaw; p0 = Eye.Pitch; f0 = Eye.Far; y1 = y0 + PaintLayer.Around(yaw - y0); p1 = pitch; f1 = far > 0 ? far : f0; double tz = (Body.Lo[2] + Body.Hi[2]) / 2; Eye.Tx = 0; Eye.Ty = Body.Height * 0.44; Eye.Tz = tz; if (Ui.Still) { Eye.Yaw = yaw; Eye.Pitch = pitch; Eye.Far = f1; Again(true); return; }
            since = DateTime.UtcNow; if (glide == null) { glide = new DispatcherTimer(DispatcherPriority.Render) { Interval = TimeSpan.FromMilliseconds(12) }; glide.Tick += delegate { double t = Math.Min(1, (DateTime.UtcNow - since).TotalMilliseconds / 260), k = t * t * (3 - 2 * t); Eye.Yaw = y0 + (y1 - y0) * k; Eye.Pitch = p0 + (p1 - p0) * k; Eye.Far = f0 + (f1 - f0) * k; if (t >= 1) { glide.Stop(); Eye.Yaw = PaintLayer.Around(Eye.Yaw); } Again(true); }; } glide.Start();
        }
        double Whole { get { double w = marks.ActualWidth, h = marks.ActualHeight, room = w - PadLeft - PadRight; if (w < 20 || room < 20) return Body.Length * 1.62 + 0.4; double f = Math.Min(h, w * 0.62) / 2 / Math.Tan(Eye.Fov * Math.PI / 360); return Math.Max(Body.Height * f / (h - PadBottom) * 1.5, Body.Length * f / room * 1.02) + Body.Width / 2; } }
        public void Whole1() { Eye.Far = Whole * 0.93; Again(true); }
        public void See(PaintSide s) { if (s == PaintSide.Left) Look(90, 4, Whole); else if (s == PaintSide.Right) Look(-90, 4, Whole); else if (s == PaintSide.Top) Look(180, 90, Whole); else if (s == PaintSide.Front) Look(0, 8, Whole * 0.8); else if (s == PaintSide.Back) Look(180, 10, Whole * 0.8); else Look(40, 12, Whole); }
        // Turned so far that what is picked can be seen.
        public void Face(PaintLayer p) { if (p == null || p.On == "around") return; bool t; var q = Seen(p, out t); if (Facing(q) > 0.3) return; var s = p.Side; if (s == PaintSide.Left) Look(68, 8, 0); else if (s == PaintSide.Right) Look(-68, 8, 0); else if (s == PaintSide.Top) Look(q.Y > 0 ? 18 : 162, 40, 0); else if (s == PaintSide.Front) Look(22, 12, 0); else Look(158, 14, 0); }
        public void Turn(double dx, double dy) { if (glide != null) glide.Stop(); Eye.Yaw = PaintLayer.Around(Eye.Yaw - dx); Eye.Pitch = Math.Max(-4, Math.Min(90, Eye.Pitch + dy)); Again(true); }
        public void Near(double k, Point at)
        {
            double was = Eye.Far; Eye.Far = Math.Max(1.5, Math.Min(12, Eye.Far / k)); int i; double g = 1 - Eye.Far / was; if (Eye.On(at.X * scale, at.Y * scale, out i) && Eye.Mat[i] < 0x80 && g > 0) { Eye.Tx += (Eye.Gx[i] - Eye.Tx) * g; Eye.Ty += (Eye.Gy[i] - Eye.Ty) * g; Eye.Tz += (Eye.Gz[i] - Eye.Tz) * g; }
            else if (g < 0) { double t = Math.Min(1, -g * 1.6), tz = (Body.Lo[2] + Body.Hi[2]) / 2; Eye.Tx -= Eye.Tx * t; Eye.Ty += (Body.Height * 0.44 - Eye.Ty) * t; Eye.Tz += (tz - Eye.Tz) * t; } Again(true);
        }

        // -- a layer as it is seen from here: itself, or the one on the other side --
        public PaintLayer Seen(PaintLayer p, out bool twin)
        {
            twin = false; if (p.On == "around") { var q = p.Copy(); q.On = "left"; if (Eye.Eye(0) < 0) { twin = true; q = q.Twin(); } return q; } if (!p.Both) return p.Copy(); var o = p.Twin(); twin = Facing(o) > Facing(p) + 0.02; return twin ? o : p.Copy();
        }
        double Flat(PaintLayer q) { return deep.At(q.Side, q.X, q.Y, deep.Usual(q.Side)); }
        // How much it looks at the eye: 1 straight, below 0 away.
        double Facing(PaintLayer q) { var s = q.Side; Eye.Aim(); double[] m = s.At(q.X, q.Y, Flat(q)); double x = Eye.Eye(0) - m[0], y = Eye.Eye(1) - m[1], z = Eye.Eye(2) - m[2], l = Math.Sqrt(x * x + y * y + z * z); return (x * s.D[0] + y * s.D[1] + z * s.D[2]) / l; }
        static void Give(PaintLayer p, PaintLayer q, bool twin) { bool around = p.On == "around"; if (twin) { bool f = q.Flip; q = q.Twin(); q.Flip = f; } p.X = q.X; p.Y = q.Y; p.W = q.W; p.H = q.H; p.Turn = q.Turn; p.Lean = q.Lean; if (!around) p.On = q.On; }
        // A place of it on the screen: 0, 0 its middle, 1 its edge.
        bool Place(PaintLayer q, double hx, double hy, double flat, out Point at) { Point s = q.Out(hx, hy); double d = deep.At(q.Side, s.X, s.Y, flat); if (Math.Abs(d - flat) > 1.2) d = flat; double[] w = q.Side.At(s.X, s.Y, d + 0.004); bool ok = Eye.See(w[0], w[1], w[2], out at); at = new Point(at.X / scale, at.Y / scale); return ok; }
        // A point of the screen on the flat place a side has there: x and y of the side.
        bool Onto(Point at, PaintSide s, double flat, out Point p)
        {
            var o = new double[3]; var d = new double[3]; Eye.Aim(); Eye.Sight(at.X * scale, at.Y * scale, o, d); double n = d[0] * s.D[0] + d[1] * s.D[1] + d[2] * s.D[2]; p = new Point(); if (Math.Abs(n) < 0.03) return false; double t = (flat - o[0] * s.D[0] - o[1] * s.D[1] - o[2] * s.D[2]) / n; if (t < 0) return false; p = s.On(o[0] + t * d[0], o[1] + t * d[1], o[2] + t * d[2]); return true;
        }
        static readonly int[] Hx = { -1, 0, 1, 1, 1, 0, -1, -1 }, Hy = { -1, -1, -1, 0, 1, 1, 1, 0 }; const double Arm = 24;
        bool Knob(PaintLayer q, double flat, out Point k) { Point a, m; k = new Point(); if (!Place(q, 0, -1, flat, out a) || !Place(q, 0, 0, flat, out m)) return false; Vector v = a - m; if (v.Length < 1) v = new Vector(0, -1); v.Normalize(); k = a + v * Arm; return true; }

        // -- the mouse --
        const int Nothing1 = -9, Orbit = -8, Pan = -7, Moves = -2, Turns = -1; int does = Nothing1; Point from; PaintLayer start, grabbed; bool twin1, went, small; double flat1; Vector hang; Dictionary<PaintLayer, PaintLayer> before; readonly List<Guide> guides = new List<Guide>();
        class Guide { public PaintSide S; public bool Up; public double At; }
        static bool Shift { get { return (Keyboard.Modifiers & ModifierKeys.Shift) != 0; } } static bool Ctrl { get { return (Keyboard.Modifiers & ModifierKeys.Control) != 0; } } static bool Alt { get { return (Keyboard.Modifiers & ModifierKeys.Alt) != 0; } }
        // The layer under a point of the screen; what can be seen there goes before an empty corner.
        PaintLayer Under(Point at)
        {
            int i; if (!Eye.On(at.X * scale, at.Y * scale, out i) || Eye.Mat[i] != 0) return null; var t = new float[4]; float x = Eye.Gx[i], y = Eye.Gy[i], z = Eye.Gz[i];
            for (int k = D.L.Count - 1; k >= 0; k--)
            {
                var p = D.L[k]; if (p.Off || p.Locked || p.See <= 0) continue; var pic1 = PaintArt.Of(p, D, Dense);
                for (int n = 0; n < (p.Both && p.On != "around" ? 2 : 1); n++) { var r = (n == 0 ? p : p.Twin()).Ray(pic1); float u = x * r.Ux + y * r.Uy + z * r.Uz + r.U0, v = x * r.Vx + y * r.Vy + z * r.Vz + r.V0; if (u < 0 || v < 0 || u > 1 || v > 1 || !r.Round && Eye.Nx[i] * r.Dx + Eye.Ny[i] * r.Dy + Eye.Nz[i] * r.Dz < 0.14f) continue; bool thin = Math.Min(p.W, p.H) < 0.06 || p.Kind == "text"; r.Pic.At(u, v, thin ? 24 : 4, t); if (t[3] > (thin ? 12 : 60)) return p; }
            }
            return null;
        }
        int What(Point at)
        {
            var p = D.Now; if (p == null || p.Off || p.Locked) return Nothing1; bool t; var q = Seen(p, out t); if (Facing(q) < 0.08) return Nothing1; double flat = Flat(q); Point h; if (Knob(q, flat, out h) && (h - at).Length < 11) return Turns; Point c; if (!Place(q, 0, 0, flat, out c)) return Nothing1; bool tiny = false; Point a, b; if (Place(q, -1, -1, flat, out a) && Place(q, 1, 1, flat, out b)) tiny = (a - b).Length < 60;
            for (int i = 0; i < 8; i += 2) if (Place(q, Hx[i], Hy[i], flat, out h) && (h - at).Length < 9) return i; if (!tiny) for (int i = 1; i < 8; i += 2) if (Place(q, Hx[i], Hy[i], flat, out h) && (h - at).Length < 8) return i;
            Point s; if (!Onto(at, q.Side, flat, out s)) return Nothing1; Point l = q.Into(s); return Math.Abs(l.X) <= 1 && Math.Abs(l.Y) <= 1 ? Moves : Nothing1;
        }
        protected override void OnMouseLeftButtonDown(MouseButtonEventArgs e)
        {
            base.OnMouseLeftButtonDown(e); var s = Ui.Above<Shell>(this); if (s != null) s.Put(this, false); if (glide != null) glide.Stop(); Down(e.GetPosition(marks), e.ClickCount); marks.CaptureMouse(); e.Handled = true;
        }
        public void Down(Point at, int clicks)
        {
            if (Pipette != null) { var f = Pipette; Pipette = null; Cursor = null; int i; if (Eye.On(at.X * scale, at.Y * scale, out i) && Eye.Mat[i] == 0) { var c = new float[4]; PaintLook.Layers(rays, Eye.Gx[i], Eye.Gy[i], Eye.Gz[i], Eye.Nx[i], Eye.Ny[i], Eye.Nz[i], Eye.Mp[i], c, new float[4]); f(Mix(c)); } return; }
            Held(0); from = at; went = false; guides.Clear(); does = What(at); grabbed = D.Now; small = true; var hit = does == Nothing1 || does == Moves ? Under(at) : null;
            if (does == Moves && hit != null && hit != D.Now && D.L.IndexOf(hit) > D.L.IndexOf(D.Now)) does = Nothing1; if (does == Nothing1 && hit != null && D.Sel.Contains(hit) && D.Sel.Count > 1 && !Shift && !Ctrl) { grabbed = hit; does = Moves; }
            else if (does == Nothing1) { if (hit != null) { small = hit.W * hit.H < 1.2 && hit.On != "around"; D.Pick(hit, Shift || Ctrl, false); Chose(); grabbed = hit; does = small && !Shift && !Ctrl ? Moves : Orbit; went = false; } else does = Orbit; }
            if (does == Orbit) { empty = hit == null; if (hit != null) went = false; } else if (grabbed != null)
            {
                start = Seen(grabbed, out twin1); flat1 = Flat(start); before = new Dictionary<PaintLayer, PaintLayer>(); foreach (var p in D.Sel) before[p] = p.Copy(); Point s; if (does == Moves) { int i; if (Eye.On(at.X * scale, at.Y * scale, out i) && Eye.Mat[i] < 0x80) { s = start.Side.On(Eye.Gx[i], Eye.Gy[i], Eye.Gz[i]); hang = new Point(start.X, start.Y) - s; } else if (Onto(at, start.Side, flat1, out s)) hang = new Point(start.X, start.Y) - s; else hang = new Vector(); }
            }
            if (clicks == 2 && hit != null) { does = Nothing1; if (hit.Group > 0) { D.Pick(hit, false, true); Chose(); } if (hit.Kind == "text" || hit.Kind == "number") Words(); } Again(false);
        }
        bool empty;
        Color Mix(float[] c) { Func<float, byte, byte> one = delegate (float v, byte p) { double l = v + PaintLook.Lin[p] * (1 - c[3]); l = l <= 0.0031308 ? 12.92 * l : 1.055 * Math.Pow(l, 1 / 2.4) - 0.055; return (byte)Math.Max(0, Math.Min(255, Math.Round(l * 255))); }; return Color.FromRgb(one(c[0], Eye.Coat.R), one(c[1], Eye.Coat.G), one(c[2], Eye.Coat.B)); }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e); Point at = e.GetPosition(marks); if (marks.IsMouseCaptured) { Drag(at, Shift, Alt); return; } if (Pipette != null) { Cursor = Cursors.Cross; return; }
            int w = What(at); var o = w == Nothing1 ? Under(at) : null; if (o != over) { over = o; marks.InvalidateVisual(); } Cursor = w == Turns ? Cursors.Hand : w == Moves ? Cursors.SizeAll : w == Nothing1 ? (o != null ? Cursors.Hand : Cursors.Arrow) : Slant(w);
        }
        Cursor Slant(int i) { bool t; var q = Seen(D.Now, out t); double f = Flat(q); Point a, m; if (!Place(q, Hx[i], Hy[i], f, out a) || !Place(q, 0, 0, f, out m)) return Cursors.SizeAll; double d = Math.Atan2(a.Y - m.Y, a.X - m.X) * 180 / Math.PI; d = (d + 382.5) % 180; return d < 45 ? Cursors.SizeWE : d < 90 ? Cursors.SizeNWSE : d < 135 ? Cursors.SizeNS : Cursors.SizeNESW; }
        protected override void OnMouseLeave(MouseEventArgs e) { base.OnMouseLeave(e); if (over != null) { over = null; marks.InvalidateVisual(); } }
        public void Drag(Point at, bool shift, bool free)
        {
            if (does == Nothing1 || !went && (at - from).Length < 3) return; if (does == Orbit) { went = true; Turn((at.X - from.X) * 0.42, (at.Y - from.Y) * 0.32); from = at; return; }
            if (does == Pan) { went = true; double k = Eye.Far / Math.Min(Eye.H, Eye.W * 0.62) * 2 * Math.Tan(Eye.Fov * Math.PI / 360) * scale, y = Eye.Yaw * Math.PI / 180; double dx = (at.X - from.X) * k; Eye.Tx -= dx * Math.Cos(y); Eye.Tz += dx * Math.Sin(y); Eye.Ty = Math.Max(0, Math.Min(2, Eye.Ty + (at.Y - from.Y) * k)); from = at; Again(true); return; }
            if (start == null || grabbed == null) return; if (!went) { went = true; if (free && does == Moves) { D.Step(""); var l = new List<PaintLayer>(); foreach (var p in D.Sel) l.Add(p); } else D.Step(""); } guides.Clear(); var q = start.Copy();
            if (does == Moves) { Carry(at, q, shift, free); return; }
            Point s; if (!Onto(at, start.Side, flat1, out s)) return;
            if (does == Turns)
            {
                double way = start.Side.Way, t = Math.Atan2((s.X - start.X) * way, s.Y - start.Y) * 180 / Math.PI, near = Math.Round(t / 15) * 15; if (shift) t = near; else if (!free && Math.Abs(t - Math.Round(t / 45) * 45) < 2.2) t = Math.Round(t / 45) * 45; q.Turn = PaintLayer.Around(t);
            }
            else
            {
                // The opposite corner or side stays. A corner keeps the shape; with Shift it doesn't.
                int hx = Hx[does], hy = Hy[does]; Point l = start.Into(s); double w = hx == 0 ? start.W : Math.Max(0.01, (hx * l.X + 1) / 2 * start.W), h = hy == 0 ? start.H : Math.Max(0.01, (hy * l.Y + 1) / 2 * start.H);
                if (hx != 0 && hy != 0 && !shift) { double k = Math.Max(w / start.W, h / start.H); w = start.W * k; h = start.H * k; } w = Math.Min(12, w); h = Math.Min(12, h); double cx = hx == 0 ? 0 : hx * (w / start.W - 1), cy = hy == 0 ? 0 : hy * (h / start.H - 1); Point c = start.Out(cx, cy); q.W = w; q.H = h; q.X = c.X; q.Y = c.Y;
            }
            Give(grabbed, q, twin1); Again(false); Moved();
        }
        // Over the car: from the door to the bonnet or the roof it changes its side, and stays upright for who looks.
        void Carry(Point at, PaintLayer q, bool shift, bool free)
        {
            int i; Point s; var side = q.Side; bool on = Eye.On(at.X * scale, at.Y * scale, out i) && Eye.Mat[i] < 0x80 && Eye.Mat[i] != PaintBody.Tyre && Eye.Mat[i] != PaintBody.Rim; bool one = D.Sel.Count == 1;
            if (on && one && grabbed.On != "around")
            {
                double nx = Eye.Nx[i], ny = Eye.Ny[i], nz = Eye.Nz[i], here = nx * side.D[0] + ny * side.D[1] + nz * side.D[2]; var to = PaintSide.Facing(nx, ny, nz); double there = nx * to.D[0] + ny * to.D[1] + nz * to.D[2];
                if (to != side && here < 0.42 && there > 0.78) { Point u0, m; Place(q, 0, 0, Flat(q), out m); Place(q, 0, -1, Flat(q), out u0); Vector up = u0 - m; var n = q.Copy(); n.On = to.Name; Point c = to.On(Eye.Gx[i], Eye.Gy[i], Eye.Gz[i]); n.X = c.X; n.Y = c.Y; double best = -9; int turn = 0; for (int k = 0; k < 4; k++) { n.Turn = PaintLayer.Around(start.Turn + k * 90); Point a, b; Place(n, 0, 0, Flat(n), out a); Place(n, 0, -1, Flat(n), out b); Vector v = b - a; double f = v.Length < 0.01 || up.Length < 0.01 ? 0 : (v * up) / v.Length / up.Length; if (f > best + 0.01) { best = f; turn = k; } } n.Turn = PaintLayer.Around(start.Turn + turn * 90); start = n; hang = new Vector(); flat1 = Flat(n); q = n.Copy(); side = to; twin1 = twin1 && side.Flank; if (!side.Flank && Math.Abs(q.X) < 0.05) q.X = 0; }
            }
            if (on && (one || i >= 0)) s = side.On(Eye.Gx[i], Eye.Gy[i], Eye.Gz[i]); else if (!Onto(at, side, flat1, out s)) return; double x = s.X + hang.X, y = s.Y + hang.Y; if (shift) { if (Math.Abs(x - start.X) > Math.Abs(y - start.Y)) y = start.Y; else x = start.X; }
            q.X = x; q.Y = y; if (!free) Snap(q); q.X = Math.Max(-6, Math.Min(6, q.X)); q.Y = Math.Max(-6, Math.Min(6, q.Y));
            if (one) { bool wasFlank = grabbed.Side.Flank; Give(grabbed, q, twin1); if (grabbed.Both && wasFlank != grabbed.Side.Flank && !grabbed.Side.Flank && Math.Abs(grabbed.X) < 0.02) grabbed.Both = false; }
            else
            {
                double dx = (q.X - start.X) * side.Way, dy = q.Y - start.Y; double[] d = new double[3]; for (int k = 0; k < 3; k++) d[k] = dx * side.R[k] + dy * side.V[k]; if (twin1 && !side.Flank) d[0] = -d[0];
                foreach (var p in D.Sel) { PaintLayer b; if (p.Locked || !before.TryGetValue(p, out b)) continue; var z = p.Side; p.X = b.X + z.Way * (d[0] * z.R[0] + d[1] * z.R[1] + d[2] * z.R[2]); p.Y = b.Y + d[0] * z.V[0] + d[1] * z.V[1] + d[2] * z.V[2]; }
            }
            Again(false); Moved();
        }
        static void Bounds(PaintLayer q, out double x0, out double x1, out double y0, out double y1) { x0 = y0 = 1e9; x1 = y1 = -1e9; for (int i = 0; i < 8; i += 2) { Point c = q.Out(Hx[i], Hy[i]); x0 = Math.Min(x0, c.X); x1 = Math.Max(x1, c.X); y0 = Math.Min(y0, c.Y); y1 = Math.Max(y1, c.Y); } }
        void Snap(PaintLayer q)
        {
            Point a, b; var s = q.Side; double ppm = 200; double[] w0 = s.At(q.X, q.Y, flat1), w1 = s.At(q.X + 0.1, q.Y, flat1), w2 = s.At(q.X, q.Y + 0.1, flat1); if (Eye.See(w0[0], w0[1], w0[2], out a)) { if (Eye.See(w1[0], w1[1], w1[2], out b)) ppm = (b - a).Length * 10 / scale; if (Eye.See(w2[0], w2[1], w2[2], out b)) ppm = Math.Max(ppm, (b - a).Length * 10 / scale); } double near = Math.Min(0.05, 6 / Math.Max(20, ppm));
            var xs = new List<double>(); var ys = new List<double>(); var ex = new List<double>(); var ey = new List<double>(); if (!s.Flank) xs.Add(0); else { xs.Add(Body.FrontAxle); xs.Add(Body.RearAxle); xs.Add((Body.FrontAxle + Body.RearAxle) / 2); }
            foreach (var p in D.L) { if (D.Sel.Contains(p) || p.Off) continue; foreach (var o in p.Both && p.On != "around" ? new[] { p, p.Twin() } : new[] { p }) { if (o.Side != s) continue; double l, r, t, e; Bounds(o, out l, out r, out t, out e); xs.Add(o.X); ys.Add(o.Y); ex.Add(l); ex.Add(r); ey.Add(t); ey.Add(e); } }
            double x0, x1, y0, y1; Bounds(q, out x0, out x1, out y0, out y1); double g; double d = Best(new[] { q.X }, xs, near, out g); if (double.IsNaN(d)) d = Best(new[] { x0, x1 }, ex, near, out g); if (!double.IsNaN(d)) { q.X += d; guides.Add(new Guide { S = s, Up = true, At = g }); }
            d = Best(new[] { q.Y }, ys, near, out g); if (double.IsNaN(d)) d = Best(new[] { y0, y1 }, ey, near, out g); if (!double.IsNaN(d)) { q.Y += d; guides.Add(new Guide { S = s, Up = false, At = g }); }
        }
        static double Best(double[] mine, List<double> all, double near, out double at) { double b = double.NaN; at = 0; foreach (double m in mine) foreach (double v in all) if (Math.Abs(v - m) < near && (double.IsNaN(b) || Math.Abs(v - m) < Math.Abs(b))) { b = v - m; at = v; } return b; }
        protected override void OnMouseLeftButtonUp(MouseButtonEventArgs e) { base.OnMouseLeftButtonUp(e); marks.ReleaseMouseCapture(); Up(); e.Handled = true; }
        public void Up() { bool moved = went && does != Orbit && does != Pan; if (does == Orbit && !went && empty && !Shift && !Ctrl && D.Sel.Count > 0) { D.Pick(null, false, false); Chose(); } does = Nothing1; guides.Clear(); start = null; if (moved) { D.Calm(); Done(); } Again(false); }
        protected override void OnMouseDown(MouseButtonEventArgs e) { base.OnMouseDown(e); if (e.ChangedButton != MouseButton.Middle && e.ChangedButton != MouseButton.Right) return; from = e.GetPosition(marks); does = e.ChangedButton == MouseButton.Middle ? Pan : Orbit; empty = false; went = false; marks.CaptureMouse(); e.Handled = true; }
        public Action<Point> Menu = delegate { }; public Func<NavKey, bool> Goes = delegate { return false; }; public Action Turned = delegate { };
        protected override void OnMouseUp(MouseButtonEventArgs e)
        {
            base.OnMouseUp(e); if (e.ChangedButton != MouseButton.Middle && e.ChangedButton != MouseButton.Right) return; marks.ReleaseMouseCapture(); bool click = !went && e.ChangedButton == MouseButton.Right; does = Nothing1; e.Handled = true; if (!click) return; Point at = e.GetPosition(marks); var hit = Under(at); if (hit != null && !D.Sel.Contains(hit)) { D.Pick(hit, false, false); Chose(); } if (D.Sel.Count > 0) Menu(at); Again(false);
        }
        protected override void OnMouseWheel(MouseWheelEventArgs e) { base.OnMouseWheel(e); Near(Math.Pow(1.14, e.Delta / 120.0), e.GetPosition(marks)); e.Handled = true; }

        // One out of a drawer, taken with the mouse: it hangs on the pointer from here on.
        public void Take(PaintLayer p, Func<PaintLayer, PaintLayer> add, MouseEventArgs e) { Point at = e.GetPosition(marks); Set(p, at); p = add(p); if (p == null) return; Chose(); grabbed = p; start = Seen(p, out twin1); flat1 = Flat(start); hang = new Vector(); before = new Dictionary<PaintLayer, PaintLayer>(); before[p] = p.Copy(); does = Moves; went = true; from = at; marks.CaptureMouse(); Again(false); }

        // -- a new one: where the middle of the picture shows the car, upright for who looks --
        public void Set(PaintLayer p)
        {
            // Close to it: where one looks. Else a good place on the side one sees: the door, the bonnet, the nose or the tail.
            if (Eye.Far < Whole * 0.7) { Set(p, new Point((marks.ActualWidth + PadLeft - PadRight) / 2, (marks.ActualHeight - PadBottom) / 2)); return; }
            double y = PaintLayer.Around(Eye.Yaw), a = Math.Abs(y); if (Eye.Pitch > 48) { p.On = "top"; p.X = 0; p.Y = a < 110 ? Body.FrontAxle - 0.05 : Eye.Pitch > 80 ? Body.FrontAxle - 0.05 : Body.RearAxle - 0.2; p.Turn = a < 50 ? 180 : a > 130 ? 0 : y > 0 ? 90 : -90; p.Both = false; return; }
            if (a < 24) { p.On = "top"; p.X = 0; p.Y = Body.FrontAxle - 0.05; p.Turn = 180; p.Both = false; return; } if (a > 156) { p.On = "back"; p.X = 0; p.Y = Body.Height * 0.52; p.Turn = 0; p.Both = false; return; } p.On = y > 0 ? "left" : "right"; p.X = (Body.FrontAxle + Body.RearAxle) / 2; p.Y = Body.Height * 0.40; p.Turn = 0; p.Both = true;
        }
        // The foot of the window is taken by something that high: the car goes up, and away if it stood whole.
        public void Room(double bottom) { if (Math.Abs(bottom - PadBottom) < 1) return; bool whole = Eye.Far > Whole * 0.86 && Eye.Far < Whole * 1.12; double k = Eye.Far / Whole; PadBottom = bottom; if (whole) Eye.Far = Whole * k; Again(true); }
        public void Set(PaintLayer p, Point at)
        {
            int i = -1; bool on = false; for (int r = 0; r < 14 && !on; r++) for (int k = 0; k < 8 && !on; k++) { double a = k * Math.PI / 4; on = Eye.On((at.X + r * 14 * Math.Cos(a)) * scale, (at.Y + r * 14 * Math.Sin(a)) * scale, out i) && Eye.Mat[i] == 0; if (r == 0) break; }
            if (!on) { p.On = Eye.Eye(0) >= 0 ? "left" : "right"; p.X = 0.1; p.Y = Body.Height * 0.45; return; } var s = PaintSide.Facing(Eye.Nx[i], Eye.Ny[i], Eye.Nz[i]); p.On = s.Name; Point c = s.On(Eye.Gx[i], Eye.Gy[i], Eye.Gz[i]); p.X = c.X; p.Y = c.Y; if (!s.Flank && Math.Abs(p.X) < 0.22) p.X = 0;
            if (s == PaintSide.Top) { double y = PaintLayer.Around(Eye.Yaw); p.Turn = Math.Abs(y) < 50 ? 180 : Math.Abs(y) > 130 ? 0 : y > 0 ? 90 : -90; } p.Both = s.Flank;
        }

        // -- the keys --
        public void Held(int h) { Hold = h > 0 && h < 4 && D.Sel.Count == 0 ? 4 : h; chip.Visibility = Hold > 0 ? Visibility.Visible : Visibility.Collapsed; if (Hold > 0) chipText.Text = T.Get(Hold == 1 ? "le.move" : Hold == 2 ? "le.size" : Hold == 3 ? "le.turn" : "pt.car"); }
        void Each(string what, Action<PaintLayer> a) { D.Step(what); foreach (var p in D.Sel) { if (p.Locked) continue; bool t; var q = Seen(p, out t); a(q); Give(p, q, t); } Again(false); Moved(); }
        void Nudge(double right, double up) { Each("move", delegate (PaintLayer q) { q.X += q.Side.Way * right; q.Y += up; }); }
        void Grow(double w, double h) { Each("size", delegate (PaintLayer q) { q.W = Math.Max(0.01, Math.Min(12, q.W * w)); q.H = Math.Max(0.01, Math.Min(12, q.H * h)); }); }
        void Roll(double d) { Each("turn", delegate (PaintLayer q) { q.Turn = PaintLayer.Around(q.Turn + d); }); }
        public override bool On(NavKey k)
        {
            if (k == NavKey.Ok) { Held((Hold + 1) % 5); return true; } if (k == NavKey.Undo) { if (D.Sel.Count == 0) return false; D.Remove(); Chose(); return true; }
            if (k == NavKey.Prev || k == NavKey.Next) { if (D.L.Count == 0) return true; int i = D.Sel.Count == 0 ? -1 : D.L.IndexOf(D.Sel[0]); D.Pick(D.L[(i + (k == NavKey.Next ? 1 : D.L.Count - 1) + D.L.Count) % D.L.Count], false, false); Chose(); Face(D.Sel[0]); return true; } if (Hold == 0) return Goes(k); int x = k == NavKey.Left ? -1 : k == NavKey.Right ? 1 : 0, y = k == NavKey.Up ? 1 : k == NavKey.Down ? -1 : 0; if (x == 0 && y == 0) return false;
            if (Hold == 1) Nudge(x * 0.02, y * 0.02); else if (Hold == 2) { double f = x + y > 0 ? 1.04 : 1 / 1.04; Grow(f, f); } else if (Hold == 3) Roll((x - y) * 3); else Turn(-x * 6, y * 5); return true;
        }
        public bool Key(Key k, bool ctrl, bool shift)
        {
            int x = k == System.Windows.Input.Key.Left ? -1 : k == System.Windows.Input.Key.Right ? 1 : 0, y = k == System.Windows.Input.Key.Up ? 1 : k == System.Windows.Input.Key.Down ? -1 : 0; if (x == 0 && y == 0) return false; if (Hold == 4 || D.Sel.Count == 0) { if (Hold == 0) return false; Turn(-x * 5, y * 4); return true; }
            if (Hold == 0) return false; if (ctrl) { Grow(x == 0 ? 1 : x > 0 ? 1.02 : 1 / 1.02, y == 0 ? 1 : y > 0 ? 1.02 : 1 / 1.02); return true; } if (Hold == 1) { double s = shift ? 0.05 : 0.005; Nudge(x * s, y * s); return true; } if (Hold == 3) { Roll((x - y) * (shift ? 15 : 1)); return true; } double f = x + y > 0 ? (shift ? 1.1 : 1.02) : (shift ? 1 / 1.1 : 1 / 1.02); Grow(f, f); return true;
        }

        // -- the frame, its handles, the guides --
        class Marks : FrameworkElement
        {
            readonly PaintStage s; static readonly Pen Dark = P(Color.FromArgb(150, 0, 0, 0), 3.4), Light = P(Ui.CText, 1.5), Soft = P(Color.FromArgb(190, 246, 240, 228), 1.2), Hint = P(Color.FromRgb(0x4F, 0xC3, 0xF7), 1.4);
            static Pen P(Color c, double w) { var p = new Pen(new SolidColorBrush(c), w) { LineJoin = PenLineJoin.Round }; p.Freeze(); return p; }
            public Marks(PaintStage s) { this.s = s; }
            protected override void OnRender(DrawingContext dc)
            {
                dc.DrawRectangle(Brushes.Transparent, null, new Rect(RenderSize)); if (s.Eye.W == 0) return; s.Eye.Aim();
                foreach (var g in s.guides) Line1(dc, g); if (s.over != null && !s.D.Sel.Contains(s.over) && s.D.Mates(s.over).Count < 5) foreach (var m in s.D.Mates(s.over)) Frame(dc, m, Soft, false); var one = s.D.Now; if (s.D.Sel.Count < 5) foreach (var p in s.D.Sel) Frame(dc, p, one != null ? Light : Soft, p == one);      // (many frames at once would hide the car: the list shows them)
            }
            void Line1(DrawingContext dc, Guide g)
            {
                var f = new StreamGeometry(); bool open = false; using (var c = f.Open()) for (double t = -3; t <= 3; t += 0.05) { double x = g.Up ? g.At : t, y = g.Up ? t : g.At, d = s.deep.At(g.S, x, y, double.NaN); Point a; double[] w = g.S.At(x, y, d + 0.004); if (double.IsNaN(d) || !s.Eye.See(w[0], w[1], w[2], out a)) { open = false; continue; } a = new Point(a.X / s.scale, a.Y / s.scale); if (!open) { c.BeginFigure(a, false, false); open = true; } else c.LineTo(a, true, true); } dc.DrawGeometry(null, Hint, f);
            }
            void Frame(DrawingContext dc, PaintLayer p, Pen pen, bool handles)
            {
                bool t; var q = s.Seen(p, out t); if (s.Facing(q) < 0.04 || p.Off) return; double flat = s.Flat(q); var f = new StreamGeometry(); bool first = true, ok = true; const int Many = 14;
                using (var c = f.Open()) for (int e = 0; e < 4 && ok; e++) for (int i = 0; i < Many; i++) { double k = (double)i / Many * 2 - 1, hx = e == 0 ? k : e == 1 ? 1 : e == 2 ? -k : -1, hy = e == 0 ? -1 : e == 1 ? k : e == 2 ? 1 : -k; Point a; if (!s.Place(q, hx, hy, flat, out a)) { ok = false; break; } if (first) { c.BeginFigure(a, false, true); first = false; } else c.LineTo(a, true, true); }
                if (!ok) return; if (pen == Light) dc.DrawGeometry(null, Dark, f); dc.DrawGeometry(null, pen, f); if (!handles || p.Locked) return; Point top, knob; if (s.Place(q, 0, -1, flat, out top) && s.Knob(q, flat, out knob)) { dc.DrawLine(Dark, top, knob); dc.DrawLine(pen, top, knob); dc.DrawEllipse(Ui.Red, Light, knob, 6, 6); }
                Point m, n; bool tiny = s.Place(q, -1, -1, flat, out m) && s.Place(q, 1, 1, flat, out n) && (m - n).Length < 60; for (int i = 0; i < 8; i++) { if (i % 2 == 1 && tiny) continue; Point a; if (!s.Place(q, Hx[i], Hy[i], flat, out a)) continue; if (i % 2 == 0) dc.DrawRoundedRectangle(Ui.Text, Dark2, new Rect(a.X - 4.5, a.Y - 4.5, 9, 9), 2, 2); else dc.DrawEllipse(Ui.Text, Dark2, a, 3.8, 3.8); }
            }
            static readonly Pen Dark2 = P(Color.FromArgb(200, 0, 0, 0), 1);
        }
    }
}
