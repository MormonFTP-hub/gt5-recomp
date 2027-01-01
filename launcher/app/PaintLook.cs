// The livery editor's car as a picture, drawn by the processor. First what stands where (a place, a normal, a material for every point of the
// screen), then the layers on it, straight from where they shine from: they are as sharp as the screen. Turning the car makes both, moving a
// layer only the second. The unwrapped picture for the game (PaintBake) goes through the same Layers(): what is seen is what is made.
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // A layer's own picture with smaller and smaller ones of itself.
    class PaintPic
    {
        public readonly List<int[]> Px = new List<int[]>(); public readonly List<int> W = new List<int>(), H = new List<int>(); public bool Empty;
        public PaintPic(BitmapSource b)
        {
            if (b.Format != PixelFormats.Pbgra32) b = new FormatConvertedBitmap(b, PixelFormats.Pbgra32, null, 0); int w = b.PixelWidth, h = b.PixelHeight; var p = new int[w * h]; b.CopyPixels(p, w * 4, 0); Take(p, w, h);
        }
        public PaintPic(int[] p, int w, int h) { Take(p, w, h); }
        public long Size { get { long n = 0; foreach (var p in Px) n += p.Length; return n; } }
        void Take(int[] p, int w, int h)
        {
            Px.Add(p); W.Add(w); H.Add(h); Empty = !Array.Exists(p, delegate (int v) { return v != 0; });
            while (w > 1 || h > 1)
            {
                int nw = Math.Max(1, (w + 1) / 2), nh = Math.Max(1, (h + 1) / 2); var q = new int[nw * nh]; var from = p; int fw = w, fh = h;
                Action<int> row = delegate (int y)
                {
                    int y0 = Math.Min(fh - 1, 2 * y) * fw, y1 = Math.Min(fh - 1, 2 * y + 1) * fw;
                    for (int x = 0; x < nw; x++)
                    {
                        int x0 = Math.Min(fw - 1, 2 * x), x1 = Math.Min(fw - 1, 2 * x + 1); uint a = (uint)from[y0 + x0], b = (uint)from[y0 + x1], c = (uint)from[y1 + x0], d = (uint)from[y1 + x1];
                        uint rb = (a & 0xFF00FF) + (b & 0xFF00FF) + (c & 0xFF00FF) + (d & 0xFF00FF) + 0x20002, ag = ((a >> 8) & 0xFF00FF) + ((b >> 8) & 0xFF00FF) + ((c >> 8) & 0xFF00FF) + ((d >> 8) & 0xFF00FF) + 0x20002;
                        q[y * nw + x] = (int)(((rb >> 2) & 0xFF00FF) | (((ag >> 2) & 0xFF00FF) << 8));
                    }
                };
                if (nh > 128) Parallel.For(0, nh, row); else for (int y = 0; y < nh; y++) row(y);
                p = q; w = nw; h = nh; Px.Add(p); W.Add(w); H.Add(h);
            }
        }
        // Only how much, 0 to 255.
        public float There(float u, float v, float k)
        {
            int m = 0; while (k > 1.5f && m + 1 < Px.Count) { k *= 0.5f; m++; } var p = Px[m]; int w = W[m], h = H[m]; float x = u * w - 0.5f, y = v * h - 0.5f; int xi = (int)Math.Floor(x), yi = (int)Math.Floor(y); float fx = x - xi, fy = y - yi; int x1 = Math.Min(w - 1, xi + 1), y1 = Math.Min(h - 1, yi + 1); xi = Math.Max(0, xi); yi = Math.Max(0, yi);
            float a = (uint)p[yi * w + xi] >> 24, b = (uint)p[yi * w + x1] >> 24, c = (uint)p[y1 * w + xi] >> 24, d = (uint)p[y1 * w + x1] >> 24; return (a + (b - a) * fx) * (1 - fy) + (c + (d - c) * fx) * fy;
        }
        // At u, v (0 to 1), of the size for k texels of the largest one to a point. Into c: blue, green, red, how much; as on a screen, times how much.
        public void At(float u, float v, float k, float[] c)
        {
            int m = 0; while (k > 1.5f && m + 1 < Px.Count) { k *= 0.5f; m++; } var p = Px[m]; int w = W[m], h = H[m];
            float x = u * w - 0.5f, y = v * h - 0.5f; int xi = (int)Math.Floor(x), yi = (int)Math.Floor(y); float fx = x - xi, fy = y - yi; int x1 = xi + 1, y1 = yi + 1;
            if (xi < 0) xi = 0; if (yi < 0) yi = 0; if (x1 >= w) x1 = w - 1; if (y1 >= h) y1 = h - 1; if (xi > x1) xi = x1; if (yi > y1) yi = y1;
            int a = p[yi * w + xi], b = p[yi * w + x1], d = p[y1 * w + xi], e = p[y1 * w + x1]; if (a == b && a == d && a == e) { c[0] = a & 255; c[1] = (a >> 8) & 255; c[2] = (a >> 16) & 255; c[3] = (a >> 24) & 255; return; }
            float wa = (1 - fx) * (1 - fy), wb = fx * (1 - fy), wd = (1 - fx) * fy, we = fx * fy;
            c[0] = (a & 255) * wa + (b & 255) * wb + (d & 255) * wd + (e & 255) * we; c[1] = ((a >> 8) & 255) * wa + ((b >> 8) & 255) * wb + ((d >> 8) & 255) * wd + ((e >> 8) & 255) * we;
            c[2] = ((a >> 16) & 255) * wa + ((b >> 16) & 255) * wb + ((d >> 16) & 255) * wd + ((e >> 16) & 255) * we; c[3] = ((a >> 24) & 255) * wa + ((b >> 24) & 255) * wb + ((d >> 24) & 255) * wd + ((e >> 24) & 255) * we;
        }
    }

    // A layer ready to shine: where a place of the car lies in its picture. One on both sides is two of these.
    class PaintRay
    {
        public PaintPic Pic; public float See = 1; public bool Cut;
        public float Ux, Uy, Uz, U0, Vx, Vy, Vz, V0;          // 0 to 1 inside
        public float Dx, Dy, Dz; public bool Round;           // where it shines from; Round: from both sides, through everything
        public float Dense;                                   // texels of its picture to a metre
    }

    class PaintLook
    {
        public PaintBody Body; public int W, H; public double Yaw = 40, Pitch = 12, Far = 7.2, Tx, Ty = 0.55, Tz, Fov = 24, Ox, Oy; public Color Coat = Color.FromRgb(0xD8, 0xDA, 0xDC); public bool Bare;      // Bare: in the colour and the print it left the factory with
        public void Wear(PaintDoc d) { Bare = !d.Painted; Coat = Bare ? Body.Own : d.Coat; }
        int[] id, id2; float[] iz, b1, b2, iz2, c1, c2; public float[] Gx, Gy, Gz, Nx, Ny, Nz, Mp; public byte[] Mat; int[] own; float[] lit, shine; float[] sx, sy, si, sy2; public int[] Out; int[] sum; int sums;
        double ex, ey, ez, rx, ry, rz, ux, uy, uz, fx, fy, fz, F; float[] shade; const int Sw = 96, Sh = 160; const float Sc = 0.05f;
        public static readonly float[] Lin = Table(); static readonly byte[] Scr = Back();
        static float[] Table() { var t = new float[256]; for (int i = 0; i < 256; i++) { double c = i / 255.0; t[i] = (float)(c <= 0.04045 ? c / 12.92 : Math.Pow((c + 0.055) / 1.055, 2.4)); } return t; }
        static byte[] Back()       // light to screen, with a soft shoulder for what is brighter than white
        {
            var t = new byte[8193]; for (int i = 0; i <= 8192; i++) { double c = i / 2048.0; if (c > 0.72) c = 0.72 + 0.28 * (1 - Math.Exp(-(c - 0.72) / 0.28)); c = c <= 0.0031308 ? 12.92 * c : 1.055 * Math.Pow(c, 1 / 2.4) - 0.055; t[i] = (byte)Math.Max(0, Math.Min(255, Math.Round(255 * c))); } return t;
        }
        static byte Screen(float c) { return Scr[c <= 0 ? 0 : c >= 4 ? 8192 : (int)(c * 2048)]; }
        public static float Linear(float b255) { if (b255 <= 0) return 0; if (b255 >= 255) return 1; int i = (int)b255; float f = b255 - i; return Lin[i] + (Lin[Math.Min(255, i + 1)] - Lin[i]) * f; }

        public PaintLook(PaintBody b) { Body = b; Floor(); }
        public void Size(int w, int h)
        {
            if (w == W && h == H) return; W = w; H = h; sums = 0; int n = w * h; if (id != null && n <= id.Length) return; id = new int[n]; id2 = new int[n]; iz = new float[n]; b1 = new float[n]; b2 = new float[n]; iz2 = new float[n]; c1 = new float[n]; c2 = new float[n]; Gx = new float[n]; Gy = new float[n]; Gz = new float[n]; Nx = new float[n]; Ny = new float[n]; Nz = new float[n]; Mp = new float[n];
            Mat = new byte[n]; own = new int[n]; lit = new float[n]; shine = new float[n]; Out = new int[n]; sum = new int[3 * n];
        }

        // -- the shadow under the car: what stands over each place, the lower the darker, blurred --
        void Floor()
        {
            var o = new float[Sw * Sh]; var B = Body;
            for (int i = 0; i < B.Drawn; i++)
            {
                int a = 3 * B.T[3 * i], b = 3 * B.T[3 * i + 1], c = 3 * B.T[3 * i + 2]; double ax = B.P[a], ay = B.P[a + 1], az = B.P[a + 2], bx = B.P[b] - ax, by = B.P[b + 1] - ay, bz = B.P[b + 2] - az, cx = B.P[c] - ax, cy = B.P[c + 1] - ay, cz = B.P[c + 2] - az;
                int n = Math.Min(50, 1 + (int)(Math.Sqrt(Math.Max(bx * bx + bz * bz, cx * cx + cz * cz)) / Sc * 1.4));
                for (int s = 0; s <= n; s++) for (int t = 0; t <= n - s; t++)
                {
                    double g = (double)s / n, h = (double)t / n, y = ay + g * by + h * cy; int x = (int)((ax + g * bx + h * cx) / Sc + Sw / 2.0), z = (int)((az + g * bz + h * cz) / Sc + Sh / 2.0); if (x < 0 || z < 0 || x >= Sw || z >= Sh) continue; float v = (float)Math.Exp(-1.6 * Math.Max(0, y)); if (v > o[z * Sw + x]) o[z * Sw + x] = v;
                }
            }
            for (int k = 0; k < 4; k++) { int r = k < 2 ? 3 : 1; var q = new float[o.Length]; for (int z = 0; z < Sh; z++) for (int x = 0; x < Sw; x++) { float s = 0; int n = 0; for (int d = -r; d <= r; d++) { int c = k % 2 == 0 ? x + d : x, e = k % 2 == 0 ? z : z + d; n++; if (c >= 0 && e >= 0 && c < Sw && e < Sh) s += o[e * Sw + c]; } q[z * Sw + x] = s / n; } o = q; }
            shade = o;
        }
        float Shade(double x, double z)
        {
            double a = x / Sc + Sw / 2.0 - 0.5, b = z / Sc + Sh / 2.0 - 0.5; int i = (int)Math.Floor(a), j = (int)Math.Floor(b); if (i < 0 || j < 0 || i + 1 >= Sw || j + 1 >= Sh) return 0; float p = (float)(a - i), q = (float)(b - j);
            return (shade[j * Sw + i] * (1 - p) + shade[j * Sw + i + 1] * p) * (1 - q) + (shade[(j + 1) * Sw + i] * (1 - p) + shade[(j + 1) * Sw + i + 1] * p) * q;
        }

        // -- where things are --
        public void Aim()
        {
            double y = Yaw * Math.PI / 180, p = Pitch * Math.PI / 180; fx = -Math.Cos(p) * Math.Sin(y); fy = -Math.Sin(p); fz = -Math.Cos(p) * Math.Cos(y); ex = Tx - Far * fx; ey = Ty - Far * fy; ez = Tz - Far * fz;
            if (Math.Abs(Pitch) > 89.9) { rx = Math.Cos(y); ry = 0; rz = -Math.Sin(y); } else { rx = fy * 0 - fz * 1; ry = 0; rz = fx * 1 - fy * 0; double l = Math.Sqrt(rx * rx + rz * rz); rx /= l; rz /= l; }
            ux = ry * fz - rz * fy; uy = rz * fx - rx * fz; uz = rx * fy - ry * fx; F = Math.Min(H, W * 0.62) / 2 / Math.Tan(Fov * Math.PI / 360);
        }
        // A place of the car on the screen. False: behind the eye.
        public bool See(double x, double y, double z, out Point at)
        {
            double a = x - ex, b = y - ey, c = z - ez, d = a * fx + b * fy + c * fz; at = new Point(); if (d < 0.05) return false; at = new Point(W / 2.0 + Ox + F * (a * rx + b * ry + c * rz) / d, H / 2.0 + Oy - F * (a * ux + b * uy + c * uz) / d); return true;
        }
        // The line of sight through a point of the screen: from o, along d.
        public void Sight(double x, double y, double[] o, double[] d)
        {
            double a = (x - W / 2.0 - Ox) / F, b = -(y - H / 2.0 - Oy) / F; o[0] = ex; o[1] = ey; o[2] = ez; d[0] = fx + a * rx + b * ux; d[1] = fy + a * ry + b * uy; d[2] = fz + a * rz + b * uz; double l = Math.Sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]); d[0] /= l; d[1] /= l; d[2] /= l;
        }
        public double Eye(int i) { return i == 0 ? ex : i == 1 ? ey : ez; }

        // -- first: what stands where. jx, jy: a part of a point to the side (for smooth edges) --
        public void Stand(double jx, double jy)
        {
            Aim(); var B = Body; int nv = B.Corners; if (sx == null || sx.Length != nv) { sx = new float[nv]; sy = new float[nv]; si = new float[nv]; sy2 = new float[nv]; }
            double mx = W / 2.0 + Ox + jx, my = H / 2.0 + Oy + jy; var P = B.P; var T = B.T;
            Parallel.For(0, (nv + 4095) / 4096, delegate (int k)
            {
                for (int i = k * 4096; i < Math.Min(nv, k * 4096 + 4096); i++)
                {
                    double a = P[3 * i] - ex, b = P[3 * i + 1] - ey, c = P[3 * i + 2] - ez, d = a * fx + b * fy + c * fz; if (d < 0.08) { si[i] = 0; continue; } double r = 1 / d, u = a * rx + c * rz, v = a * ux + b * uy + c * uz, m = v - 2 * P[3 * i + 1] * uy;
                    si[i] = (float)r; sx[i] = (float)(mx + F * u * r); sy[i] = (float)(my - F * v * r); double d2 = d - 2 * P[3 * i + 1] * fy; sy2[i] = d2 < 0.08 ? float.NaN : (float)(my - F * m / d2);
                }
            });
            int bands = Math.Max(1, (H + 31) / 32);
            int size = W * H; Array.Clear(iz, 0, size); Array.Clear(iz2, 0, size); for (int i = 0; i < size; i++) id[i] = id2[i] = -1;
            if (strips == null || strips.Length < bands) { strips = new int[bands][]; under = new int[bands][]; } many = new int[bands]; low = new int[bands]; Sort(bands);
            Parallel.For(0, bands, delegate (int k) { int y0 = k * 32, y1 = Math.Min(H, y0 + 32); Fill(k, y0, y1); Rest(k, y0, y1); });
        }
        // The triangles that touch each strip of the picture: of the car, and of the car upside down in the floor.
        int[][] strips, under; int[] many, low;
        void Sort(int bands)
        {
            var T = Body.T; int n = Body.Drawn, parts = Math.Max(1, Math.Min(16, Environment.ProcessorCount)); var P = Body.P; var a1 = new List<int>[parts, bands]; var a2 = new List<int>[parts, bands];
            Parallel.For(0, parts, delegate (int p)
            {
                for (int k = 0; k < bands; k++) { a1[p, k] = new List<int>(n / parts / 8 + 16); a2[p, k] = new List<int>(n / parts / 8 + 16); }
                for (int i = (int)((long)n * p / parts), end = (int)((long)n * (p + 1) / parts); i < end; i++)
                {
                    int a = T[3 * i], b = T[3 * i + 1], c = T[3 * i + 2]; if (si[a] == 0 || si[b] == 0 || si[c] == 0) continue; float xa = sx[a], xb = sx[b], xc = sx[c]; float ya = sy[a], yb = sy[b], yc = sy[c], lo = Math.Min(ya, Math.Min(yb, yc)), hi = Math.Max(ya, Math.Max(yb, yc));
                    if (Math.Max(xa, Math.Max(xb, xc)) >= 0 && Math.Min(xa, Math.Min(xb, xc)) <= W) Put(a1, p, i, lo, hi, bands);
                    if (P[3 * a + 1] > 1.0f) continue; ya = sy2[a]; yb = sy2[b]; yc = sy2[c]; if (float.IsNaN(ya) || float.IsNaN(yb) || float.IsNaN(yc)) continue; Put(a2, p, i, Math.Min(ya, Math.Min(yb, yc)), Math.Max(ya, Math.Max(yb, yc)), bands);
                }
            });
            Parallel.For(0, bands, delegate (int k) { many[k] = Join(a1, k, parts, ref strips[k]); low[k] = Join(a2, k, parts, ref under[k]); });
        }
        // (a strip has the points whose middles lie between its lines; what lies between two of them touches none)
        void Put(List<int>[,] o, int p, int i, float lo, float hi, int bands) { if (!(hi >= 0.5f) || !(lo <= H)) return; int y0 = lo <= 0.5f ? 0 : (int)Math.Ceiling(lo - 0.5f), y1 = hi >= H ? H - 1 : (int)Math.Floor(hi - 0.5f); if (y1 < y0) return; for (int k = y0 / 32; k <= y1 / 32 && k < bands; k++) o[p, k].Add(i); }
        static int Join(List<int>[,] of, int k, int parts, ref int[] o) { int n = 0; for (int p = 0; p < parts; p++) n += of[p, k].Count; if (o == null || o.Length < n) o = new int[n + n / 4 + 64]; n = 0; for (int p = 0; p < parts; p++) { of[p, k].CopyTo(o, n); n += of[p, k].Count; } return n; }
        void Fill(int strip, int y0, int y1)
        {
            var T = Body.T; int n = many[strip]; var M = Body.M; var S = Body.Stuff; var L = strips[strip];
            for (int j = 0; j < n; j++)
            {
                int i = L[j];
                int a = T[3 * i], b = T[3 * i + 1], c = T[3 * i + 2]; float ia = si[a], ib = si[b], ic = si[c]; if (ia == 0 || ib == 0 || ic == 0) continue;
                float ya = sy[a], yb = sy[b], yc = sy[c], lo = ya < yb ? ya : yb, hi = ya > yb ? ya : yb; if (yc < lo) lo = yc; if (yc > hi) hi = yc; if (hi < y0 || lo > y1) continue;
                One(i, sx[a], ya, ia, sx[b], yb, ib, sx[c], yc, ic, y0, y1, lo, hi, iz, id, b1, b2, M[a] >= PaintBody.Kinds && S[M[a] - PaintBody.Kinds].Cut);
            }
        }
        // The car upside down in the floor, only where there is nothing yet.
        void Mirror(int strip, int y0, int y1)
        {
            var T = Body.T; int n = low[strip]; var L = under[strip];
            for (int j = 0; j < n; j++)
            {
                int i = L[j];
                int a = T[3 * i], b = T[3 * i + 1], c = T[3 * i + 2]; if (Body.P[3 * a + 1] > 1.0f) continue; float ia = si[a], ib = si[b], ic = si[c]; if (ia == 0 || ib == 0 || ic == 0) continue;
                float ya = sy2[a], yb = sy2[b], yc = sy2[c]; if (float.IsNaN(ya) || float.IsNaN(yb) || float.IsNaN(yc)) continue; float lo = Math.Min(ya, Math.Min(yb, yc)), hi = Math.Max(ya, Math.Max(yb, yc)); if (hi < y0 || lo > y1) continue;
                double e = 2 * fy; ia = (float)(1 / (1 / ia - Body.P[3 * a + 1] * e)); ib = (float)(1 / (1 / ib - Body.P[3 * b + 1] * e)); ic = (float)(1 / (1 / ic - Body.P[3 * c + 1] * e));
                float xa = Side(a, ia), xb = Side(b, ib), xc = Side(c, ic); One(i, xa, ya, ia, xb, yb, ib, xc, yc, ic, y0, y1, lo, hi, iz2, id2, c1, c2, false);
            }
        }
        const float On1 = 1.001f;                    // what is printed on a thing lies a little nearer than the thing
        float Side(int v, float i) { double m = W / 2.0 + Ox; return (float)(m + (sx[v] - m) * i / si[v]); }
        void One(int i, float ax, float ay, float ia, float bx, float by, float ib, float cx, float cy, float ic, int y0, int y1, float lo, float hi, float[] near, int[] who, float[] w1, float[] w2, bool cut)
        {
            float grain = cut ? Grain(Body.Stuff[Body.M[Body.T[3 * i]] - PaintBody.Kinds], Body.T[3 * i], Body.T[3 * i + 1], Body.T[3 * i + 2], false) : 1;
            float area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay); if (area > -1e-6f && area < 1e-6f) return; float q = 1 / area;
            float le = ax < bx ? ax : bx, ri = ax > bx ? ax : bx; if (cx < le) le = cx; if (cx > ri) ri = cx; if (ri < 0 || le > W) return;
            int xs = Math.Max(0, (int)Math.Ceiling(le - 0.5f)), xe = Math.Min(W - 1, (int)Math.Floor(ri - 0.5f)), ys = Math.Max(y0, (int)Math.Ceiling(lo - 0.5f)), ye = Math.Min(y1 - 1, (int)Math.Floor(hi - 0.5f));
            float d1x = (cy - ay) * q, d1y = -(cx - ax) * q, d2x = -(by - ay) * q, d2y = (bx - ax) * q;
            for (int y = ys; y <= ye; y++)
            {
                float py = y + 0.5f - ay, px = xs + 0.5f - ax, g = px * d1x + py * d1y, h = px * d2x + py * d2y; int at = y * W + xs;
                for (int x = xs; x <= xe; x++, at++, g += d1x, h += d2x)
                {
                    if (g < -1e-5f || h < -1e-5f || g + h > 1.00001f) continue; float z = ia + g * (ib - ia) + h * (ic - ia), e = cut ? z * On1 : z; if (e <= near[at] || cut && Hole(i, g, h, ia, ib, ic, z, grain)) continue; near[at] = e; who[at] = i; w1[at] = g; w2[at] = h;
                }
            }
        }

        // -- the car's own pictures --
        bool Hole(int i, float g, float h, float ia, float ib, float ic, float z, float k)
        {
            var T = Body.T; var V = Body.V; int a = 2 * T[3 * i], b = 2 * T[3 * i + 1], c = 2 * T[3 * i + 2]; float q0 = (1 - g - h) * ia / z, q1 = g * ib / z, q2 = h * ic / z, u = V[a] * q0 + V[b] * q1 + V[c] * q2, v = V[a + 1] * q0 + V[b + 1] * q1 + V[c + 1] * q2;
            var s = Body.Stuff[Body.M[a / 2] - PaintBody.Kinds]; return s.Pic.There(s.Across(u), s.Down(v), k) < 118;
        }
        // Its colour at a place of a triangle. k: points of the picture to one of the screen.
        int Print(PaintStuff s, int a, int b, int c, float q0, float q1, float q2, float k, float[] t)
        {
            if (s.Pic == null || s.Net) return s.Rgb; var V = Body.V; float u = V[2 * a] * q0 + V[2 * b] * q1 + V[2 * c] * q2, v = V[2 * a + 1] * q0 + V[2 * b + 1] * q1 + V[2 * c + 1] * q2; s.Pic.At(s.Across(u), s.Down(v), k, t); float e = t[3] < 1 ? 0 : 255 / t[3];
            return Math.Min(255, (int)(t[2] * e + 0.5f)) << 16 | Math.Min(255, (int)(t[1] * e + 0.5f)) << 8 | Math.Min(255, (int)(t[0] * e + 0.5f));
        }
        float Grain(PaintStuff s, int a, int b, int c, bool under)
        {
            if (s.Pic == null) return 1; var V = Body.V; var y = under ? sy2 : sy; double p = Math.Abs((V[2 * b] - V[2 * a]) * (V[2 * c + 1] - V[2 * a + 1]) - (V[2 * c] - V[2 * a]) * (V[2 * b + 1] - V[2 * a + 1])) * s.Pic.W[0] * s.Pic.H[0], q = Math.Abs((sx[b] - sx[a]) * (y[c] - y[a]) - (sx[c] - sx[a]) * (y[b] - y[a])); return q < 1e-3 || double.IsNaN(q) ? 8 : (float)Math.Min(64, Math.Sqrt(p / q));
        }

        // -- a studio: a dark floor, a light wall behind, two long lamps above, one at the front --
        static float Soft(double v, double edge, double wide) { double t = (edge - Math.Abs(v)) / wide + 0.5; return t <= 0 ? 0 : t >= 1 ? 1 : (float)(t * t * (3 - 2 * t)); }
        static readonly double[] Sky = Bright();
        static double[] Bright() { var o = new double[2049]; for (int i = 0; i <= 2048; i++) { double y = i / 1024.0 - 1; o[i] = y < 0 ? 0.035 + 0.05 * Math.Exp(8 * y) : 0.085 + 0.20 * Math.Exp(-7 * y) + 0.05 * y; } return o; }
        static float Env(double x, double y, double z)
        {
            double yt = (y + 1) * 1024; int yi = yt <= 0 ? 0 : yt >= 2047 ? 2047 : (int)yt; double v = Sky[yi] + (Sky[yi + 1] - Sky[yi]) * Math.Min(1, yt - yi);
            if (y > 0.05) { double h = 2.6 / y, a = x * h, b = z * h; v += 3.4 * Soft(Math.Abs(a) - 1.55, 0.36, 0.22) * Soft(b, 3.6, 0.8) + 0.55 * Soft(a, 0.5, 0.5) * Soft(b, 2.6, 1.0); }
            return (float)v;
        }
        static readonly float[] Alb = { 0, 0.012f, 0.020f, 0.30f, 0.42f, 0.24f, 0.013f, 0.15f, 0.006f }, Glo = { 1, 1.25f, 0.20f, 3.2f, 1.3f, 1.2f, 0.10f, 1.9f, 0, 0.35f, 1.1f, 2.6f }, Base = { 0.045f, 0.05f, 0.02f, 0.45f, 0.10f, 0.06f, 0.015f, 0.20f, 0, 0.02f, 0.045f, 0.35f };      // the last three: the car's own things, dull, shining, like a mirror
        // The floor and the wall at every fourth point: they change slowly. far: how clearly the floor shows a reflection there.
        void Ground(int y0, int rows, int nx, float[] c, float[] f)
        {
            var o = new double[3]; var d = new double[3];
            for (int j = 0, at = 0; j < rows; j++) for (int i = 0; i < nx; i++, at++)
            {
                Sight(4 * i + 0.5, y0 + 4 * j + 0.5, o, d); double back = 0.030 + 0.030 * Math.Exp(-6 * Math.Abs(d[1])), v = back, far = 0;
                if (d[1] < -1e-4)
                {
                    double k = -o[1] / d[1], px = o[0] + k * d[0], pz = o[2] + k * d[2], r = Math.Sqrt(px * px * 0.55 + pz * pz * 0.3), glow = 0.085 * Math.Exp(-r * r * 0.16) + 0.034, s = Shade(px, pz); far = Math.Max(0, Math.Min(1, Math.Exp(-(k - Far) * 0.11))); glow *= 1 - 0.94 * Math.Min(1, s * 1.35); v = back + (glow - back) * far;
                }
                c[at] = (float)v; f[at] = (float)far;
            }
        }
        void Rest(int strip, int y0, int y1)
        {
            Mirror(strip, y0, y1); int nx4 = (W + 3) / 4 + 1, rows = (y1 - y0 + 3) / 4 + 1; var gc = new float[nx4 * rows]; var gf = new float[nx4 * rows]; Ground(y0, rows, nx4, gc, gf); int was = -1; float grain = 1; var tx = new float[4]; var B = Body; var P = B.P; var N = B.N; var T = B.T; double lx1 = 0.45, ly1 = 0.80, lz1 = 0.40, lx2 = -0.62, ly2 = 0.45, lz2 = -0.64;
            for (int y = y0; y < y1; y++) for (int x = 0; x < W; x++)
            {
                int at = y * W + x; int t = id[at]; bool under = false; float g, h, z; double fl = 0;
                if (t < 0)
                {
                    int yy = y - y0, cell = (yy >> 2) * nx4 + (x >> 2); float u = (x & 3) * 0.25f, w = (yy & 3) * 0.25f, u1 = 1 - u, w1 = 1 - w; float c = (gc[cell] * u1 + gc[cell + 1] * u) * w1 + (gc[cell + nx4] * u1 + gc[cell + nx4 + 1] * u) * w; fl = (gf[cell] * u1 + gf[cell + 1] * u) * w1 + (gf[cell + nx4] * u1 + gf[cell + nx4 + 1] * u) * w;
                    if ((t = id2[at]) < 0 || fl <= 0) { Mat[at] = 255; lit[at] = c; shine[at] = 0; continue; }
                    under = true; g = c1[at]; h = c2[at]; z = iz2[at]; fl *= 0.32; shine[at] = c;
                }
                else { g = b1[at]; h = b2[at]; z = iz[at]; int k = B.M[T[3 * t]] - PaintBody.Kinds; if (k >= 0 && B.Stuff[k].Cut) z /= On1; }
                int v0 = T[3 * t], v1 = T[3 * t + 1], v2 = T[3 * t + 2]; float i0 = si[v0], i1 = si[v1], i2 = si[v2]; if (under) { double e = 2 * fy; i0 = (float)(1 / (1 / i0 - P[3 * v0 + 1] * e)); i1 = (float)(1 / (1 / i1 - P[3 * v1 + 1] * e)); i2 = (float)(1 / (1 / i2 - P[3 * v2 + 1] * e)); }
                float q0 = (1 - g - h) * i0 / z, q1 = g * i1 / z, q2 = h * i2 / z; v0 *= 3; v1 *= 3; v2 *= 3;
                float gx = P[v0] * q0 + P[v1] * q1 + P[v2] * q2, gy = P[v0 + 1] * q0 + P[v1 + 1] * q1 + P[v2 + 1] * q2, gz = P[v0 + 2] * q0 + P[v1 + 2] * q1 + P[v2 + 2] * q2, nx = N[v0] * q0 + N[v1] * q1 + N[v2] * q2, ny = N[v0 + 1] * q0 + N[v1 + 1] * q1 + N[v2 + 1] * q2, nz = N[v0 + 2] * q0 + N[v1 + 2] * q1 + N[v2 + 2] * q2;
                float l = (float)Math.Sqrt(nx * nx + ny * ny + nz * nz); if (l < 1e-6f) l = 1; nx /= l; ny /= l; nz /= l; float air = B.Air[v0 / 3] * q0 + B.Air[v1 / 3] * q1 + B.Air[v2 / 3] * q2; int m = B.M[v0 / 3];
                double wx = gx - ex, wy = (under ? -gy : gy) - ey, wz = gz - ez, wl = Math.Sqrt(wx * wx + wy * wy + wz * wz); wx /= wl; wy /= wl; wz /= wl; double my = under ? -ny : ny, nv = -(wx * nx + wy * my + wz * nz);
                if (nv < -0.12) { m = PaintBody.Dark; nv = -nv; } if (nv < 0.02) nv = 0.02;
                Gx[at] = gx; Gy[at] = gy; Gz[at] = gz; Nx[at] = nx; Ny[at] = ny; Nz[at] = nz; Mp[at] = (float)(1 / (z * F)); int mine = 0; if (m >= PaintBody.Kinds) { var s = B.Stuff[m - PaintBody.Kinds]; if (was != t) { was = t; grain = Grain(s, v0 / 3, v1 / 3, v2 / 3, under); } mine = unchecked((int)0xFF000000) | Print(s, v0 / 3, v1 / 3, v2 / 3, q0, q1, q2, grain, tx); m = s.Printed ? 0 : PaintBody.Kinds + s.Gloss; } own[at] = mine; Mat[at] = (byte)m;
                double li = (0.30 + 0.26 * ny) * air + (0.26 + 0.74 * air) * (0.62 * Math.Max(0, nx * lx1 + ny * ly1 + nz * lz1) + 0.26 * Math.Max(0, nx * lx2 + ny * ly2 + nz * lz2) + 0.16 * Math.Max(0, -nx * 0.7 + nz * 0.3) + 0.36 * Math.Max(0, nv) * (1 - 0.7 * Math.Max(0, ny)));
                double f1 = 1 - nv, fr = f1 * f1 * f1 * f1 * f1, k0 = Base[m] + (1 - Base[m]) * fr * (m == PaintBody.Tyre || m == PaintBody.Black || m == PaintBody.Kinds ? 0.25 : 0.75), e2 = 2 * nv, re = Env(wx + e2 * nx, wy + e2 * my, wz + e2 * nz); double sh = Glo[m] * k0 * re * (0.25 + 0.75 * air); if (sh > 1.6) sh = 1.6 + (sh - 1.6) * 0.3;
                if (under) { float fade = (float)(fl * Math.Max(0, 1 - gy * 0.95)); Mat[at] = (byte)(m | 0x80); lit[at] = (float)li * fade; shine[at] = shine[at] * (1 - fade * 0.3f) + (float)sh * fade; Mp[at] *= 2; }
                else { lit[at] = (float)li; shine[at] = (float)sh; }
            }
        }

        // -- second: the layers. c: red, green, blue as light, times how much; how much. The same for the unwrapped picture --
        public static void Layers(PaintRay[] all, float x, float y, float z, float nx, float ny, float nz, float mp, float[] c, float[] t)
        {
            c[0] = c[1] = c[2] = c[3] = 0; float open = 1;                       // from the top down: what is covered isn't looked at
            for (int i = all.Length - 1; i >= 0 && open > 0.004f; i--)
            {
                var l = all[i]; float u = x * l.Ux + y * l.Uy + z * l.Uz + l.U0; if (!(u >= 0 && u <= 1)) continue; float v = x * l.Vx + y * l.Vy + z * l.Vz + l.V0; if (!(v >= 0 && v <= 1)) continue;
                float see = l.See; if (!l.Round) { float f = nx * l.Dx + ny * l.Dy + nz * l.Dz; if (f < 0.14f) continue; if (f < 0.18f) see *= (f - 0.14f) * 25; }
                l.Pic.At(u, v, l.Dense * mp, t); float a = t[3]; if (a < 0.5f) continue; float w = a / 255 * see * open; open -= w; if (l.Cut) continue;
                float un = a > 254.5f ? 1 : 255 / a; c[0] += Linear(t[2] * un) * w; c[1] += Linear(t[1] * un) * w; c[2] += Linear(t[0] * un) * w; c[3] += w;
            }
        }
        // Into Out, a picture as Windows has it. add: another one of several, for smooth edges.
        public void Draw(PaintRay[] all, bool add)
        {
            float cr = Lin[Coat.R], cg = Lin[Coat.G], cb = Lin[Coat.B]; if (!add) { sums = 0; } sums++; int n = sums; bool first = n == 1;
            Parallel.For(0, (H + 15) / 16, delegate (int k)
            {
                var c = new float[4]; var t = new float[4];
                for (int at = k * 16 * W, end = Math.Min(H, k * 16 + 16) * W; at < end; at++)
                {
                    int m = Mat[at]; float r, g, b, li = lit[at], sh = shine[at];
                    if (m == 255) { r = li * 0.97f; g = li; b = li * 1.07f; }
                    else if ((m & 0x7F) == 0)
                    {
                        float pr = cr, pg = cg, pb = cb; if (Bare && own[at] != 0) { int e = own[at]; pr = Lin[e >> 16 & 255]; pg = Lin[e >> 8 & 255]; pb = Lin[e & 255]; }
                        if (all.Length > 0) { Layers(all, Gx[at], Gy[at], Gz[at], Nx[at], Ny[at], Nz[at], Mp[at], c, t); float q = 1 - c[3]; r = (pr * q + c[0]) * li + sh; g = (pg * q + c[1]) * li + sh; b = (pb * q + c[2]) * li + sh; }
                        else { r = pr * li + sh; g = pg * li + sh; b = pb * li + sh; }
                    }
                    else if ((m & 0x7F) >= PaintBody.Kinds) { int e = own[at]; r = Lin[e >> 16 & 255] * li + sh; g = Lin[e >> 8 & 255] * li + sh; b = Lin[e & 255] * li + sh; }
                    else { m &= 0x7F; float a = Alb[m] * li; r = a + sh; g = (m == 5 ? 0.06f * a : a) + sh; b = (m == 5 ? 0.05f * a : m == 1 ? 1.5f * a : a) + sh; }
                    int ir = Screen(r), ig = Screen(g), ib = Screen(b);
                    if (!first) { ir = sum[3 * at] += ir; ig = sum[3 * at + 1] += ig; ib = sum[3 * at + 2] += ib; int hf = n >> 1; ir = (ir + hf) / n; ig = (ig + hf) / n; ib = (ib + hf) / n; } else { sum[3 * at] = ir; sum[3 * at + 1] = ig; sum[3 * at + 2] = ib; }
                    Out[at] = unchecked((int)0xFF000000) | ir << 16 | ig << 8 | ib;
                }
            });
        }
        static readonly double[] Jx = { 0.125, -0.125, -0.375, 0.375, 0.0625, -0.3125, 0.3125, -0.0625, 0.21, -0.23, 0.43, -0.44 }, Jy = { -0.375, 0.375, -0.125, 0.125, 0.1875, -0.4375, 0.4375, -0.1875, 0.02, 0.28, -0.29, 0.06 };
        public const int Best = 12;
        // Everything at once: a finished picture with smooth edges.
        public BitmapSource Picture(PaintRay[] all, int w, int h, int times) { Size(w, h); for (int i = 0; i < times; i++) Next(all, i); return Bitmap(); }
        public void Next(PaintRay[] all, int i) { Stand(Jx[i % Best], Jy[i % Best]); Draw(all, i > 0); }
        public BitmapSource Bitmap() { var b = BitmapSource.Create(W, H, 96, 96, PixelFormats.Bgr32, null, Out, W * 4); b.Freeze(); return b; }
        public bool On(double x, double y, out int at) { int i = (int)x, j = (int)y; at = j * W + i; return i >= 0 && j >= 0 && i < W && j < H && Mat != null && Mat[at] < 0x80; }
    }
}
