// Packed pictures: the car's own ones are opened (as the game stores them), the livery's is made for the game (a .dds of 4 x 4 blocks with all its
// smaller sizes, textures\replace).
using System;
using System.IO;
using System.Text;
using System.Threading.Tasks;

namespace Gt5Launcher
{
    static class PaintDds
    {
        static int Rgb(int c) { int r = c >> 11, g = c >> 5 & 63, b = c & 31; return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2); }
        static int Mix(int a, int b, int p, int q) { int n = p + q; return ((a >> 16) * p + (b >> 16) * q) / n << 16 | ((a >> 8 & 255) * p + (b >> 8 & 255) * q) / n << 8 | ((a & 255) * p + (b & 255) * q) / n; }
        // A picture of the car: 0x85 points in the order of a Z, 0x86 to 0x88 blocks. clear: keep how much of it is there (colours times that). null: not one.
        public static int[] Open(byte[] d, int at, int size, int w, int h, int kind, bool clear)
        {
            var o = new int[w * h];
            if (kind == 0x85)
            {
                if (size < 4 * w * h) return null; int low = Math.Min(w, h);
                for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
                {
                    int n = 0, s = 0; for (int b = 1; b < low; b <<= 1) { if ((x & b) != 0) n |= 1 << s; if ((y & b) != 0) n |= 2 << s; s += 2; } n |= (w > h ? x / low : y / low) << s; if (n >= w * h) return null;
                    int p = at + 4 * n; o[y * w + x] = Put(d[p + 1] << 16 | d[p + 2] << 8 | d[p + 3], clear ? d[p] : 255);
                }
                return o;
            }
            if (kind < 0x86 || kind > 0x88) return null; int bw = Math.Max(1, (w + 3) / 4), bh = Math.Max(1, (h + 3) / 4), step = kind == 0x86 ? 8 : 16; if (size < bw * bh * step) return null; var c = new int[4]; var a = new int[8];
            for (int by = 0; by < bh; by++) for (int bx = 0; bx < bw; bx++, at += step)
            {
                int q = at + step - 8, c0 = d[q] | d[q + 1] << 8, c1 = d[q + 2] | d[q + 3] << 8; uint bits = BitConverter.ToUInt32(d, q + 4); c[0] = Rgb(c0); c[1] = Rgb(c1); bool hole = kind == 0x86 && c0 <= c1;
                if (hole) { c[2] = Mix(c[0], c[1], 1, 1); c[3] = 0; } else { c[2] = Mix(c[0], c[1], 2, 1); c[3] = Mix(c[0], c[1], 1, 2); }
                ulong deep = kind == 0x86 ? 0 : BitConverter.ToUInt64(d, at); if (kind == 0x88) { a[0] = d[at]; a[1] = d[at + 1]; for (int i = 2; i < 8; i++) a[i] = a[0] > a[1] ? ((8 - i) * a[0] + (i - 1) * a[1]) / 7 : i < 6 ? ((6 - i) * a[0] + (i - 1) * a[1]) / 5 : i == 6 ? 0 : 255; }
                for (int y = 0; y < 4 && by * 4 + y < h; y++) for (int x = 0; x < 4 && bx * 4 + x < w; x++)
                {
                    int i = 4 * y + x, e = (int)(bits >> 2 * i & 3), l = !clear ? 255 : kind == 0x86 ? (hole && e == 3 ? 0 : 255) : kind == 0x87 ? (int)(deep >> 4 * i & 15) * 17 : a[(int)(deep >> 16 + 3 * i & 7)]; o[(by * 4 + y) * w + bx * 4 + x] = Put(c[e], l);
                }
            }
            return o;
        }
        // A net: how bright its picture is says where something is, if it can't say it another way.
        public static void Net(int[] p) { if (!Array.TrueForAll(p, delegate (int v) { return (uint)v >> 24 == 255; })) return; for (int i = 0; i < p.Length; i++) p[i] = Put(p[i] & 0xFFFFFF, p[i] >> 8 & 255); }
        // -- the other way round: a square picture with all its smaller sizes --
        static readonly byte[,] One5 = Best(31), One6 = Best(63);
        // For each brightness the two steps whose mix (two thirds of the one) comes nearest.
        static byte[,] Best(int top) { var o = new byte[256, 2]; for (int v = 0; v < 256; v++) { int least = 9999; for (int a = 0; a <= top; a++) for (int b = Math.Max(0, a - 2); b <= Math.Min(top, a + 2); b++) { int x = Wide(a, top), y = Wide(b, top), e = Math.Abs((2 * x + y) / 3 - v) * 4 + Math.Abs(a - b); if (e < least) { least = e; o[v, 0] = (byte)a; o[v, 1] = (byte)b; } } } return o; }
        static int Wide(int v, int top) { return top == 31 ? v << 3 | v >> 2 : v << 2 | v >> 4; }
        public static byte[] Pack(int[] px, int side)
        {
            int levels = 1; while (side >> levels > 0) levels++; long size = 128; for (int i = 0; i < levels; i++) { long n = Math.Max(1, ((side >> i) + 3) / 4); size += 16 * n * n; } var d = new byte[size];
            Action<int, int> put = delegate (int at, int v) { d[at] = (byte)v; d[at + 1] = (byte)(v >> 8); d[at + 2] = (byte)(v >> 16); d[at + 3] = (byte)(v >> 24); };
            Encoding.ASCII.GetBytes("DDS ", 0, 4, d, 0); put(4, 124); put(8, 0xA1007); put(12, side); put(16, side); put(20, side * side); put(28, levels); put(76, 32); put(80, 4); Encoding.ASCII.GetBytes("DXT5", 0, 4, d, 84); put(108, 0x401008); int start = 128;
            for (int i = 0, w = side; i < levels; i++, w = Math.Max(1, w / 2))
            {
                if (i > 0) px = Half(px, w * 2, w); int n = Math.Max(1, (w + 3) / 4), from = start, e = w; var p = px; Parallel.For(0, n, delegate (int y) { var q = new int[16]; for (int x = 0; x < n; x++) { for (int k = 0; k < 16; k++) q[k] = p[Math.Min(e - 1, 4 * y + k / 4) * e + Math.Min(e - 1, 4 * x + k % 4)]; Block(q, d, from + 16 * (y * n + x)); } }); start += 16 * n * n;
            }
            return d;
        }
        static int[] Half(int[] p, int w, int n)
        {
            var o = new int[n * n]; Parallel.For(0, n, delegate (int y) { for (int x = 0; x < n; x++) { uint a = (uint)p[2 * y * w + 2 * x], b = (uint)p[2 * y * w + 2 * x + 1], c = (uint)p[2 * y * w + w + 2 * x], e = (uint)p[2 * y * w + w + 2 * x + 1], rb = (a & 0xFF00FF) + (b & 0xFF00FF) + (c & 0xFF00FF) + (e & 0xFF00FF) + 0x20002, ag = (a >> 8 & 0xFF00FF) + (b >> 8 & 0xFF00FF) + (c >> 8 & 0xFF00FF) + (e >> 8 & 0xFF00FF) + 0x20002; o[y * n + x] = (int)(rb >> 2 & 0xFF00FF | (ag >> 2 & 0xFF00FF) << 8); } }); return o;
        }
        static void Block(int[] q, byte[] d, int at)
        {
            // how much: two ends and six steps between
            int lo = 255, hi = 0; bool one = true; for (int i = 0; i < 16; i++) { int a = (int)((uint)q[i] >> 24); if (a < lo) lo = a; if (a > hi) hi = a; if (((q[i] ^ q[0]) & 0xFFFFFF) != 0) one = false; } d[at] = (byte)hi; d[at + 1] = (byte)lo; ulong bits = 0;
            if (hi > lo) for (int i = 0; i < 16; i++) { int s = ((hi - (int)((uint)q[i] >> 24)) * 14 + hi - lo) / (2 * (hi - lo)); bits |= (ulong)(s == 0 ? 0 : s >= 7 ? 1 : s + 1) << 3 * i; } for (int i = 0; i < 6; i++) d[at + 2 + i] = (byte)(bits >> 8 * i); at += 8;
            if (one) { int r = q[0] >> 16 & 255, g = q[0] >> 8 & 255, b = q[0] & 255; End(d, at, One5[r, 0] << 11 | One6[g, 0] << 5 | One5[b, 0], One5[r, 1] << 11 | One6[g, 1] << 5 | One5[b, 1], 0xAAAAAAAA); return; }
            // the line through the colours, its two ends, then once more with what the points say
            float mr = 0, mg = 0, mb = 0; for (int i = 0; i < 16; i++) { mr += q[i] >> 16 & 255; mg += q[i] >> 8 & 255; mb += q[i] & 255; } mr /= 16; mg /= 16; mb /= 16; float rr = 0, rg = 0, rb = 0, gg = 0, gb = 0, bb = 0; for (int i = 0; i < 16; i++) { float r = (q[i] >> 16 & 255) - mr, g = (q[i] >> 8 & 255) - mg, b = (q[i] & 255) - mb; rr += r * r; rg += r * g; rb += r * b; gg += g * g; gb += g * b; bb += b * b; }
            float x = rr >= gg && rr >= bb ? rr : gg >= bb ? rg : rb, y = rr >= gg && rr >= bb ? rg : gg >= bb ? gg : gb, z = rr >= gg && rr >= bb ? rb : gg >= bb ? gb : bb; for (int k = 0; k < 4; k++) { float a = x * rr + y * rg + z * rb, b = x * rg + y * gg + z * gb, c = x * rb + y * gb + z * bb, l = Math.Max(Math.Abs(a), Math.Max(Math.Abs(b), Math.Abs(c))); if (l < 1e-6f) break; x = a / l; y = b / l; z = c / l; }
            float w = x * x + y * y + z * z, lo1 = 1e9f, hi1 = -1e9f; if (w < 1e-9f) w = 1; for (int i = 0; i < 16; i++) { float s = (((q[i] >> 16 & 255) - mr) * x + ((q[i] >> 8 & 255) - mg) * y + ((q[i] & 255) - mb) * z) / w; if (s < lo1) lo1 = s; if (s > hi1) hi1 = s; }
            int c0 = Near(mr + x * hi1, mg + y * hi1, mb + z * hi1), c1 = Near(mr + x * lo1, mg + y * lo1, mb + z * lo1); long err; uint pick = Pick(q, c0, c1, out err);
            for (int k = 0; k < 2 && err > 0; k++)
            {
                float aa = 0, ab = 0, b2 = 0, ar = 0, ag = 0, ab1 = 0, br = 0, bg = 0, bb1 = 0; for (int i = 0; i < 16; i++) { uint s = pick >> 2 * i & 3; float a = s == 0 ? 1 : s == 1 ? 0 : s == 2 ? 2 / 3f : 1 / 3f, b = 1 - a; int r = q[i] >> 16 & 255, g = q[i] >> 8 & 255, u = q[i] & 255; aa += a * a; ab += a * b; b2 += b * b; ar += a * r; ag += a * g; ab1 += a * u; br += b * r; bg += b * g; bb1 += b * u; }
                float det = aa * b2 - ab * ab; if (Math.Abs(det) < 1e-4f) break; det = 1 / det; int n0 = Near((ar * b2 - br * ab) * det, (ag * b2 - bg * ab) * det, (ab1 * b2 - bb1 * ab) * det), n1 = Near((br * aa - ar * ab) * det, (bg * aa - ag * ab) * det, (bb1 * aa - ab1 * ab) * det); long e2; uint p2 = Pick(q, n0, n1, out e2); if (e2 >= err) break; err = e2; pick = p2; c0 = n0; c1 = n1;
            }
            End(d, at, c0, c1, pick);
        }
        static void End(byte[] d, int at, int c0, int c1, uint bits) { d[at] = (byte)c0; d[at + 1] = (byte)(c0 >> 8); d[at + 2] = (byte)c1; d[at + 3] = (byte)(c1 >> 8); for (int i = 0; i < 4; i++) d[at + 4 + i] = (byte)(bits >> 8 * i); }
        static int Near(float r, float g, float b) { return Step(r, 31) << 11 | Step(g, 63) << 5 | Step(b, 31); }
        static int Step(float v, int top) { int i = (int)(v * top / 255 + 0.5f); return i < 0 ? 0 : i > top ? top : i; }
        static uint Pick(int[] q, int c0, int c1, out long err)
        {
            int a = Rgb(c0), b = Rgb(c1), c = Mix(a, b, 2, 1), e = Mix(a, b, 1, 2); uint o = 0; err = 0;
            for (int i = 0; i < 16; i++) { int d0 = Off(q[i], a), d1 = Off(q[i], b), d2 = Off(q[i], c), d3 = Off(q[i], e), s = 0, m = d0; if (d1 < m) { m = d1; s = 1; } if (d2 < m) { m = d2; s = 2; } if (d3 < m) { m = d3; s = 3; } err += m; o |= (uint)s << 2 * i; } return o;
        }
        static int Off(int p, int q) { int r = (p >> 16 & 255) - (q >> 16), g = (p >> 8 & 255) - (q >> 8 & 255), b = (p & 255) - (q & 255); return 3 * r * r + 6 * g * g + b * b; }
        static int Put(int rgb, int a) { return a == 255 ? unchecked((int)0xFF000000) | rgb : a << 24 | ((rgb >> 16) * a / 255) << 16 | ((rgb >> 8 & 255) * a / 255) << 8 | (rgb & 255) * a / 255; }
    }
}
