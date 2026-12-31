// The livery editor's car: its outside as triangles. A body file has places, normals, the places of the dirt picture (a livery lies there in the
// game, too) and what each corner is made of. One of ours, a made-up coupe, is in the launcher. Those of the player's own cars are made on this PC
// from the player's own disc (GT5\scripts\livery_car.py), have the car's own colours and pictures too, and stay in GT5\liveries\.cars.
// Axes: +x the car's left, +y up, +z the front, metres, the ground at y = 0.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Text;
using System.Threading.Tasks;
using System.Windows.Media;

namespace Gt5Launcher
{
    // Something a car's own body is made of. Printed: paint with a picture on it, as race cars have; Cut: where its picture is clear there is a hole; Net: the picture has only the holes.
    class PaintStuff
    {
        public bool Printed, Cut, Net; public int Gloss, Held; public PaintPic Pic; public int Rgb;
        public float Across(float u) { return (Held & 1) != 0 ? Math.Max(0, Math.Min(1, u)) : u - (float)Math.Floor(u); } public float Down(float v) { return (Held & 2) != 0 ? Math.Max(0, Math.Min(1, v)) : v - (float)Math.Floor(v); }
    }

    class PaintBody
    {
        public const byte Paint = 0, Glass = 1, Black = 2, Chrome = 3, Lamp = 4, Red = 5, Tyre = 6, Rim = 7, Dark = 8, Kinds = 9;
        public string Code = "";                     // "": the made-up one
        public float[] P, N, U; public byte[] M; public float[] Air; public int[] T;      // 3 a corner, 3, 2, 1, 1 (how much of the sky it sees); 3 a triangle
        public int Corners, Triangles, Drawn;        // Drawn: that many of the triangles come first and are all that can be seen; the rest only take a livery
        public float[] V; public PaintStuff[] Stuff = new PaintStuff[0]; public Color Own = Color.FromRgb(0xE4, 0xE6, 0xE8);      // places in its own pictures; what M from Kinds up means; the colour it has
        public double[] Lo = new double[3], Hi = new double[3];                            // of what can be painted
        public double FrontAxle = 1.25, RearAxle = -1.25, WheelY = 0.295, WheelR = 0.295, Track = 0.7, WheelW = 0.195; public bool Unwrapped;
        public double Length { get { return Hi[2] - Lo[2]; } } public double Width { get { return Hi[0] - Lo[0]; } } public double Height { get { return Hi[1]; } }

        static PaintBody own;
        public static PaintBody Coupe()
        {
            if (own != null) return own;
            using (var s = Assembly.GetExecutingAssembly().GetManifestResourceStream("art.coupe.body")) { if (s == null) return null; var m = new MemoryStream(); s.CopyTo(m); own = Read(m.ToArray()); } return own;
        }
        // null: not one of these files.
        public static PaintBody Read(byte[] file)
        {
            const int Most = 24 << 20; byte[] d;
            try
            {
                using (var z = new DeflateStream(new MemoryStream(file), CompressionMode.Decompress))
                {
                    var o = new MemoryStream(); var b = new byte[65536]; int n; while ((n = z.Read(b, 0, b.Length)) > 0) { o.Write(b, 0, n); if (o.Length > Most) return null; } d = o.ToArray();
                }
                if (d.Length >= 60 && Encoding.ASCII.GetString(d, 0, 8) == "GT5BODY2") return Read2(d);
                if (d.Length < 44 || Encoding.ASCII.GetString(d, 0, 8) != "GT5BODY1") return null;
                int v = BitConverter.ToInt32(d, 8), t = BitConverter.ToInt32(d, 12); if (v < 3 || t < 1 || v > 600000 || t > 600000 || d.Length != 44L + 14L * v + 12L * t) return null;
                float k = BitConverter.ToSingle(d, 16); if (!(k > 0) || k > 1) return null; var w = new double[6]; for (int i = 0; i < 6; i++) { w[i] = BitConverter.ToSingle(d, 20 + 4 * i); if (!(Math.Abs(w[i]) < 20)) return null; }
                var r = new PaintBody { FrontAxle = w[0], RearAxle = w[1], WheelY = w[2], WheelR = w[3], Track = w[4], WheelW = w[5] };
                var p = new List<float>(v * 3 + 30000); var q = new List<float>(v * 3 + 30000); var u = new List<float>(v * 2 + 20000); var m = new List<byte>(v + 10000); var x = new List<int>(t * 3 + 60000);
                for (int i = 0, a = 44; i < v; i++, a += 14)
                {
                    for (int c = 0; c < 3; c++) { p.Add(BitConverter.ToInt16(d, a + 2 * c) * k); q.Add((sbyte)d[a + 6 + c] / 127f); }
                    m.Add(Math.Min(d[a + 9], (byte)(Kinds - 1))); float s0 = BitConverter.ToUInt16(d, a + 10) / 65535f, s1 = BitConverter.ToUInt16(d, a + 12) / 65535f; u.Add(s0); u.Add(s1); if (s0 > 0 || s1 > 0) r.Unwrapped = true;
                }
                for (int i = 0, a = 44 + 14 * v; i < 3 * t; i++, a += 4) { int c = BitConverter.ToInt32(d, a); if (c < 0 || c >= v) return null; x.Add(c); }
                for (int c = 0; c < 3; c++) { r.Lo[c] = 1e9; r.Hi[c] = -1e9; } for (int i = 0; i < v; i++) if (m[i] == Paint) for (int c = 0; c < 3; c++) { r.Lo[c] = Math.Min(r.Lo[c], p[3 * i + c]); r.Hi[c] = Math.Max(r.Hi[c], p[3 * i + c]); }
                if (r.Lo[0] > r.Hi[0]) return null;
                if (r.WheelR > 0.05) r.Wheels(p, q, u, m, x);
                r.P = p.ToArray(); r.N = q.ToArray(); r.U = u.ToArray(); r.M = m.ToArray(); r.T = x.ToArray(); r.Corners = r.M.Length; r.Triangles = r.Drawn = r.T.Length / 3; r.Breathe(); return r;
            }
            catch (InvalidDataException) { return null; } catch (ArgumentException) { return null; } catch (IOException) { return null; }
        }
        // One of the player's own cars.
        static PaintBody Read2(byte[] d)
        {
            Func<int, int> num = delegate (int a) { return BitConverter.ToInt32(d, a); }; int v = num(8), t = num(12), hid = num(16), ms = num(20), ps = num(24);
            if (v < 3 || t < 1 || hid < 0 || v > 600000 || t > 600000 || hid > 600000 || ms < 0 || ms > 100 || ps < 0 || ps > 100) return null; float k = BitConverter.ToSingle(d, 28); if (!(k > 0) || k > 1) return null;
            var w = new double[6]; for (int i = 0; i < 6; i++) { w[i] = BitConverter.ToSingle(d, 32 + 4 * i); if (!(Math.Abs(w[i]) < 20)) return null; }
            var r = new PaintBody { FrontAxle = w[0], RearAxle = w[1], WheelY = w[2], WheelR = w[3], Track = w[4], WheelW = w[5], Own = Color.FromRgb(d[56], d[57], d[58]), Stuff = new PaintStuff[ms], Unwrapped = true };
            int at = 60 + 8 * ms; var pics = new PaintPic[ps]; var cut = new bool[ps]; var net = new bool[ps]; if (at > d.Length) return null; for (int i = 0; i < ms; i++) { int p = (sbyte)d[60 + 8 * i + 3]; if (p >= ps) return null; if (p >= 0 && d[60 + 8 * i + 2] != 0) cut[p] = true; if (p >= 0 && d[60 + 8 * i + 2] == 2) net[p] = true; }
            for (int i = 0; i < ps; i++)
            {
                if (at + 12 > d.Length) return null; int pw = BitConverter.ToUInt16(d, at), ph = BitConverter.ToUInt16(d, at + 2), n = num(at + 8); at += 12; if (pw < 1 || ph < 1 || pw > 2048 || ph > 2048 || n < 1 || n > d.Length - at) return null;
                var px = PaintDds.Open(d, at, n, pw, ph, num(at - 8), cut[i]); if (px != null && net[i]) PaintDds.Net(px); if (px != null) pics[i] = new PaintPic(px, pw, ph); at += n;
            }
            for (int i = 0; i < ms; i++) { int a = 60 + 8 * i, p = (sbyte)d[a + 3]; r.Stuff[i] = new PaintStuff { Printed = d[a] != 0, Gloss = Math.Min(2, (int)d[a + 1]), Pic = p < 0 ? null : pics[p], Cut = d[a + 2] != 0 && p >= 0 && pics[p] != null, Net = d[a + 2] == 2, Held = d[a + 7], Rgb = d[a + 4] << 16 | d[a + 5] << 8 | d[a + 6] }; }
            if (d.Length != at + 22L * v + 12L * (t + hid)) return null; var P = new List<float>(v * 3 + 30000); var N = new List<float>(v * 3 + 30000); var U = new List<float>(v * 2 + 20000); var M = new List<byte>(v + 10000); var T = new List<int>((t + hid) * 3 + 60000); var V = new float[2 * v];
            for (int c = 0; c < 3; c++) { r.Lo[c] = 1e9; r.Hi[c] = -1e9; }
            for (int i = 0; i < v; i++, at += 22)
            {
                byte m = d[at + 9]; if (m >= Kinds + ms) return null; bool paint = m == Paint || m >= Kinds && r.Stuff[m - Kinds].Printed;
                for (int c = 0; c < 3; c++) { float p = BitConverter.ToInt16(d, at + 2 * c) * k; P.Add(p); N.Add((sbyte)d[at + 6 + c] / 127f); if (paint) { r.Lo[c] = Math.Min(r.Lo[c], p); r.Hi[c] = Math.Max(r.Hi[c], p); } }
                M.Add(m); U.Add(BitConverter.ToUInt16(d, at + 10) / 65535f); U.Add(BitConverter.ToUInt16(d, at + 12) / 65535f); for (int c = 0; c < 2; c++) { float q = BitConverter.ToSingle(d, at + 14 + 4 * c); V[2 * i + c] = Math.Abs(q) < 1000 ? q : 0; }
            }
            if (r.Lo[0] > r.Hi[0]) return null; Action<int> tri = delegate (int n) { for (int i = 0; i < 3 * n; i++, at += 4) { int c = num(at); if (c < 0 || c >= v) throw new InvalidDataException(); T.Add(c); } };
            tri(t); if (r.WheelR > 0.05) r.Wheels(P, N, U, M, T); r.Drawn = T.Count / 3; tri(hid);
            r.P = P.ToArray(); r.N = N.ToArray(); r.U = U.ToArray(); r.M = M.ToArray(); r.T = T.ToArray(); r.Corners = r.M.Length; r.Triangles = r.T.Length / 3; r.V = new float[2 * r.Corners]; Array.Copy(V, r.V, V.Length); r.Breathe(); return r;
        }
        public bool Takes(int corner) { byte m = M[corner]; return m == Paint || m >= Kinds && Stuff[m - Kinds].Printed; }

        // -- the wheels: a tyre and a rim with ten spokes, turned and cut here --
        class Turned { public List<float> P, N, U; public List<byte> M; public List<int> T; public double Y, Z, X, Side; }
        static int Corner(Turned o, double x, double r, double a, double nx, double nr, double na, byte m)
        {
            double c = Math.Cos(a), s = Math.Sin(a); o.P.Add((float)(o.X + o.Side * x)); o.P.Add((float)(o.Y + r * s)); o.P.Add((float)(o.Z + r * c));
            double l = Math.Sqrt(nx * nx + nr * nr + na * na); if (l < 1e-9) l = 1; o.N.Add((float)(o.Side * nx / l)); o.N.Add((float)((nr * s + na * c) / l)); o.N.Add((float)((nr * c - na * s) / l)); o.U.Add(0); o.U.Add(0); o.M.Add(m); return o.M.Count - 1;
        }
        // A line of (x outward, radius) turned about the axle.
        static void Lathe(Turned o, double[] xr, byte m, int many)
        {
            int n = xr.Length / 2; for (int k = 0; k + 1 < n; k++)
            {
                double x0 = xr[2 * k], r0 = xr[2 * k + 1], x1 = xr[2 * k + 2], r1 = xr[2 * k + 3], nx = r0 - r1, nr = x1 - x0; if (k >= 0 && nx * 1 + nr * 0 == 0 && nr == 0) continue;
                // smooth along the line: the normals of its neighbours count half
                double ax = nx, ar = nr, bx = nx, br = nr; if (k > 0) { ax += xr[2 * k - 1] - r0; ar += x0 - xr[2 * k - 2]; } if (k + 2 < n) { bx += r1 - xr[2 * k + 5]; br += xr[2 * k + 4] - x1; }
                int f = o.M.Count; for (int i = 0; i <= many; i++) { double a = 2 * Math.PI * i / many; Corner(o, x0, r0, a, -ax, -ar, 0, m); Corner(o, x1, r1, a, -bx, -br, 0, m); }
                for (int i = 0; i < many; i++) { int c = f + 2 * i; o.T.Add(c); o.T.Add(c + 1); o.T.Add(c + 2); o.T.Add(c + 1); o.T.Add(c + 3); o.T.Add(c + 2); }
            }
        }
        void Wheels(List<float> p, List<float> q, List<float> u, List<byte> m, List<int> t)
        {
            double R = WheelR, w = WheelW / 2, r = R * 0.71; if (w < 0.03) w = 0.1;
            foreach (double z in new[] { FrontAxle, RearAxle }) foreach (int side in new[] { 1, -1 })
            {
                var o = new Turned { P = p, N = q, U = u, M = m, T = t, Y = WheelY, Z = z, X = side * (Track + w), Side = side };         // x = 0: the outer edge of the tyre
                Lathe(o, new[] { -0.012, r, -0.004, r + 0.012, 0.0, r + (R - r) * 0.5, -0.008, R - 0.018, -0.022, R - 0.004, -0.04, R, -2 * w + 0.04, R, -2 * w + 0.02, R - 0.006, -2 * w, R - 0.04, -2 * w + 0.01, r }, Tyre, 48);
                Lathe(o, new[] { -0.05, r - 0.022, -0.016, r - 0.016, -0.010, r - 0.006, -0.012, r + 0.002 }, Rim, 48); Lathe(o, new[] { -2 * w + 0.02, r, -0.05, r - 0.022 }, Rim, 40);
                Lathe(o, new[] { -0.085, 0.02, -0.085, r * 0.78 }, Chrome, 40); Lathe(o, new[] { -0.13, 0.0, -0.13, r }, Dark, 24);                 // brake disc, and what is behind it
                Lathe(o, new[] { -0.028, 0.0, -0.030, 0.022, -0.034, 0.030, -0.040, 0.052, -0.075, 0.056 }, Rim, 24);
                for (int k = 0; k < 10; k++)
                {
                    double a = 2 * Math.PI * k / 10 + Math.PI / 10, wi = 0.011, wo = 0.014, r0 = 0.045, r1 = r - 0.012; var at = new[] { r0, (r0 + r1) / 2, r1 }; var deep = new[] { -0.038, -0.034, -0.022 };
                    for (int j = 0; j < 2; j++)
                    {
                        double ra = at[j], rb = at[j + 1], xa = deep[j], xb = deep[j + 1], wa = j == 0 ? wi : (wi + wo) / 2, wb = j == 0 ? (wi + wo) / 2 : wo;
                        // the front of the spoke, two flanks that lean, one after the other round it
                        double[][] pro = { new[] { -1.55, -0.032 }, new[] { -1.0, 0.0 }, new[] { 1.0, 0.0 }, new[] { 1.55, -0.032 } };
                        for (int e = 0; e < 3; e++)
                        {
                            double na = e == 0 ? -1.4 : e == 2 ? 1.4 : 0, nx = e == 1 ? 1 : 0.7; int f = o.M.Count;
                            Corner(o, xa + pro[e][1], ra, a + pro[e][0] * wa / ra, nx, 0, na, Rim); Corner(o, xb + pro[e][1], rb, a + pro[e][0] * wb / rb, nx, 0, na, Rim); Corner(o, xa + pro[e + 1][1], ra, a + pro[e + 1][0] * wa / ra, nx, 0, na, Rim); Corner(o, xb + pro[e + 1][1], rb, a + pro[e + 1][0] * wb / rb, nx, 0, na, Rim);
                            t.Add(f); t.Add(f + 1); t.Add(f + 2); t.Add(f + 1); t.Add(f + 3); t.Add(f + 2);
                        }
                    }
                }
            }
        }

        // How much of the sky each corner sees: a few steps through a coarse grid of what is filled. It makes the arches and the underside dark.
        void Breathe()
        {
            const double C = 0.045; double x0 = 1e9, x1 = -1e9, y1 = -1e9, z0 = 1e9, z1 = -1e9; for (int i = 0; i < Corners; i++) { x0 = Math.Min(x0, P[3 * i]); x1 = Math.Max(x1, P[3 * i]); y1 = Math.Max(y1, P[3 * i + 1]); z0 = Math.Min(z0, P[3 * i + 2]); z1 = Math.Max(z1, P[3 * i + 2]); }
            int nx = (int)((x1 - x0) / C) + 3, ny = (int)(y1 / C) + 3, nz = (int)((z1 - z0) / C) + 3; Air = new float[Corners]; if (nx > 400 || ny > 400 || nz > 800) { for (int i = 0; i < Corners; i++) Air[i] = 1; return; }
            var full = new bool[nx * ny * nz];
            for (int i = 0; i < Triangles; i++)
            {
                int a = 3 * T[3 * i], b = 3 * T[3 * i + 1], c = 3 * T[3 * i + 2]; double ex = P[b] - P[a], ey = P[b + 1] - P[a + 1], ez = P[b + 2] - P[a + 2], fx = P[c] - P[a], fy = P[c + 1] - P[a + 1], fz = P[c + 2] - P[a + 2];
                int n = Math.Min(60, 1 + (int)(Math.Sqrt(Math.Max(ex * ex + ey * ey + ez * ez, fx * fx + fy * fy + fz * fz)) / C * 1.5));
                for (int s = 0; s <= n; s++) for (int t = 0; t <= n - s; t++)
                {
                    double g = (double)s / n, h = (double)t / n; int cx = (int)((P[a] + g * ex + h * fx - x0) / C) + 1, cy = (int)((P[a + 1] + g * ey + h * fy) / C) + 1, cz = (int)((P[a + 2] + g * ez + h * fz - z0) / C) + 1;
                    if (cx >= 0 && cy >= 0 && cz >= 0 && cx < nx && cy < ny && cz < nz) full[(cz * ny + cy) * nx + cx] = true;
                }
            }
            const int Rays = 26; var dir = new double[Rays, 3]; for (int i = 0; i < Rays; i++) { double y = 1 - (i + 0.5) * 1.25 / Rays, r = Math.Sqrt(Math.Max(0, 1 - y * y)), a = i * 2.399963; dir[i, 0] = r * Math.Cos(a); dir[i, 1] = y; dir[i, 2] = r * Math.Sin(a); }
            Parallel.For(0, (Corners + 1023) / 1024, delegate (int part)
            {
                for (int i = part * 1024; i < Math.Min(Corners, part * 1024 + 1024); i++)
                {
                    double px = P[3 * i], py = P[3 * i + 1], pz = P[3 * i + 2], ax = N[3 * i], ay = N[3 * i + 1], az = N[3 * i + 2], all = 0, free = 0;
                    for (int k = 0; k < Rays; k++)
                    {
                        double dx = dir[k, 0], dy = dir[k, 1], dz = dir[k, 2], d = dx * ax + dy * ay + dz * az; if (d < 0.08) continue; all += d; bool hit = false;
                        for (double s = 2.4 * C; s < 0.9 && !hit; s += C * 1.6)
                        {
                            double hx = px + s * dx, hy = py + s * dy, hz = pz + s * dz; if (hy < 0) { hit = true; break; } int cx = (int)((hx - x0) / C + 1), cy = (int)(hy / C + 1), cz = (int)((hz - z0) / C + 1);
                            if (cx < 0 || cy < 0 || cz < 0 || cx >= nx || cy >= ny || cz >= nz) break; hit = full[(cz * ny + cy) * nx + cx];
                        }
                        if (!hit) free += d; else free += 0.12 * d;
                    }
                    Air[i] = (float)(all <= 0 ? 0.25 : Math.Pow(free / all, 0.8));
                }
            });
        }
    }
}
