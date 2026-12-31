// A livery made ready for the game: the car's skin laid flat (the places of its dirt picture), every point of it asked the same question as a point
// of the screen (PaintLook.Layers), packed as a .dds. Red, green, blue: the livery's colour times how much of it is there; the rest: how much of
// the car's own paint stays (GT5\scripts\livery_car.py says how the game puts the two together).
using System;
using System.Collections.Generic;
using System.IO;
using System.Threading.Tasks;

namespace Gt5Launcher
{
    static class PaintBake
    {
        public const int Side = 4096;
        static readonly byte[] Code = Table();
        static byte[] Table() { var t = new byte[4097]; for (int i = 0; i <= 4096; i++) { double c = i / 4096.0; c = c <= 0.0031308 ? 12.92 * c : 1.055 * Math.Pow(c, 1 / 2.4) - 0.055; t[i] = (byte)Math.Round(255 * Math.Max(0, Math.Min(1, c))); } return t; }
        static int Point(float r, float g, float b, float stays) { return (int)(stays * 255 + 0.5f) << 24 | Code[Clip(r)] << 16 | Code[Clip(g)] << 8 | Code[Clip(b)]; }
        static int Clip(float c) { return c <= 0 ? 0 : c >= 1 ? 4096 : (int)(c * 4096 + 0.5f); }

        // The flat skin, side x side.
        public static int[] Flat(PaintDoc d, PaintBody b, int side)
        {
            var rays = PaintArt.Rays(d, d.L, side / 4.0); var o = new int[side * side]; var done = new bool[side * side]; float cr = PaintLook.Lin[d.Coat.R], cg = PaintLook.Lin[d.Coat.G], cb = PaintLook.Lin[d.Coat.B]; bool coat = d.Painted; var T = b.T; var U = b.U; var P = b.P; var N = b.N;
            const int Band = 64; int bands = (side + Band - 1) / Band; var work = new List<int>[bands]; for (int i = 0; i < bands; i++) work[i] = new List<int>();
            for (int pass = 0; pass < 2; pass++) for (int t = pass == 0 ? b.Drawn : 0, end = pass == 0 ? b.Triangles : b.Drawn; t < end; t++)          // what is hidden first: what is seen wins
            {
                int v0 = T[3 * t], v1 = T[3 * t + 1], v2 = T[3 * t + 2]; if (!b.Takes(v0)) continue; float lo = Math.Min(U[2 * v0 + 1], Math.Min(U[2 * v1 + 1], U[2 * v2 + 1])) * side, hi = Math.Max(U[2 * v0 + 1], Math.Max(U[2 * v1 + 1], U[2 * v2 + 1])) * side;
                for (int k = Math.Max(0, (int)((lo - 1) / Band)); k <= Math.Min(bands - 1, (int)((hi + 1) / Band)); k++) work[k].Add(t);
            }
            Parallel.For(0, bands, delegate (int k)
            {
                var c = new float[4]; var tmp = new float[4]; int y0 = k * Band, y1 = Math.Min(side, y0 + Band);
                foreach (int t in work[k])
                {
                    int v0 = T[3 * t], v1 = T[3 * t + 1], v2 = T[3 * t + 2]; float ax = U[2 * v0] * side, ay = U[2 * v0 + 1] * side, bx = U[2 * v1] * side, by = U[2 * v1 + 1] * side, cx = U[2 * v2] * side, cy = U[2 * v2 + 1] * side, area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay); if (Math.Abs(area) < 1e-4f) continue;
                    float q = 1 / area, d1x = (cy - ay) * q, d1y = -(cx - ax) * q, d2x = -(by - ay) * q, d2y = (bx - ax) * q; v0 *= 3; v1 *= 3; v2 *= 3;
                    double ex = P[v1] - P[v0], ey = P[v1 + 1] - P[v0 + 1], ez = P[v1 + 2] - P[v0 + 2], fx = P[v2] - P[v0], fy = P[v2 + 1] - P[v0 + 1], fz = P[v2 + 2] - P[v0 + 2], gx = ey * fz - ez * fy, gy = ez * fx - ex * fz, gz = ex * fy - ey * fx; float mp = (float)Math.Sqrt(Math.Sqrt(gx * gx + gy * gy + gz * gz) / Math.Abs(area));
                    // half a point further than its edge on every side, so that no line of nothing is left between two triangles
                    float s1 = 0.5f * (Math.Abs(d1x) + Math.Abs(d1y)), s2 = 0.5f * (Math.Abs(d2x) + Math.Abs(d2y)), s0 = 0.5f * (Math.Abs(d1x + d2x) + Math.Abs(d1y + d2y));
                    int xs = Math.Max(0, (int)Math.Floor(Math.Min(ax, Math.Min(bx, cx)) - 0.5f)), xe = Math.Min(side - 1, (int)Math.Ceiling(Math.Max(ax, Math.Max(bx, cx)))), ys = Math.Max(y0, (int)Math.Floor(Math.Min(ay, Math.Min(by, cy)) - 0.5f)), ye = Math.Min(y1 - 1, (int)Math.Ceiling(Math.Max(ay, Math.Max(by, cy))));
                    for (int y = ys; y <= ye; y++) for (int x = xs; x <= xe; x++)
                    {
                        float px = x + 0.5f - ax, py = y + 0.5f - ay, g = px * d1x + py * d1y, h = px * d2x + py * d2y; if (g < -s1 || h < -s2 || g + h > 1 + s0) continue; bool inside = g >= 0 && h >= 0 && g + h <= 1; int at = y * side + x; if (!inside && done[at]) continue;
                        if (!inside) { g = Math.Max(0, g); h = Math.Max(0, h); float s = g + h; if (s > 1) { g /= s; h /= s; } } float f = 1 - g - h; float nx = N[v0] * f + N[v1] * g + N[v2] * h, ny = N[v0 + 1] * f + N[v1 + 1] * g + N[v2 + 1] * h, nz = N[v0 + 2] * f + N[v1 + 2] * g + N[v2 + 2] * h, l = (float)Math.Sqrt(nx * nx + ny * ny + nz * nz); if (l > 1e-6f) { nx /= l; ny /= l; nz /= l; }
                        PaintLook.Layers(rays, P[v0] * f + P[v1] * g + P[v2] * h, P[v0 + 1] * f + P[v1 + 1] * g + P[v2 + 1] * h, P[v0 + 2] * f + P[v1 + 2] * g + P[v2 + 2] * h, nx, ny, nz, mp, c, tmp); float w = 1 - c[3]; if (w < 0) w = 0;
                        o[at] = coat ? Point(c[0] + cr * w, c[1] + cg * w, c[2] + cb * w, 0) : Point(c[0], c[1], c[2], w); if (inside) done[at] = true; else o[at] = o[at] == 0 ? 1 : o[at];
                    }
                }
            });
            Grow(o, done, side, coat ? Point(cr, cg, cb, 0) : unchecked((int)0xFF000000)); return o;
        }
        // Beyond the edge of each piece its colour goes on for some points (a smaller size of the picture mixes them); the rest is what is there without a livery.
        static void Grow(int[] o, bool[] done, int side, int none)
        {
            var has = new byte[side * side]; Parallel.For(0, side, delegate (int y) { for (int i = y * side; i < y * side + side; i++) has[i] = (byte)(done[i] || o[i] != 0 ? 1 : 0); });
            for (byte step = 2; step < 12; step++)
            {
                byte now = step; Parallel.For(0, side, delegate (int y)
                {
                    for (int x = 0; x < side; x++)
                    {
                        int at = y * side + x; if (has[at] != 0) continue; int from = -1; if (x > 0 && has[at - 1] != 0 && has[at - 1] < now) from = at - 1; else if (x + 1 < side && has[at + 1] != 0 && has[at + 1] < now) from = at + 1; else if (y > 0 && has[at - side] != 0 && has[at - side] < now) from = at - side; else if (y + 1 < side && has[at + side] != 0 && has[at + side] < now) from = at + side;
                        if (from >= 0) { o[at] = o[from]; has[at] = now; }
                    }
                });
            }
            Parallel.For(0, side, delegate (int y) { for (int i = y * side; i < y * side + side; i++) if (has[i] == 0) o[i] = none; });
        }
        public static byte[] Make(PaintDoc d, PaintBody b, int side) { return PaintDds.Pack(Flat(d, b, side), side); }
    }
}
