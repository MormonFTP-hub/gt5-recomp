// What a layer of a livery looks like: shapes, stripes, patterns, stickers, numbers, words, pictures. Everything here is drawn by us, in a box of
// 100 x 100 (stickers can be wider); the layer stretches it. No makes, no logos.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Text;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    static class PaintArt
    {
        // ---- shapes and stripes: one colour -------------------------------------------------------------------------------------
        static readonly string[] shapes = {
            "box", "M0,0 L100,0 L100,100 L0,100 Z", "plate", "", "disc", "", "ring", "", "half", "M0,100 A50,100 0 0 1 100,100 Z", "corner", "M0,0 L100,100 L0,100 Z", "triangle", "M50,0 L100,100 L0,100 Z", "diamond", "M50,0 L100,50 L50,100 L0,50 Z",
            "slant", "M30,0 L100,0 L70,100 L0,100 Z", "trapeze", "M22,0 L78,0 L100,100 L0,100 Z", "hexagon", "M25,0 L75,0 L100,50 L75,100 L25,100 L0,50 Z", "shield", "M0,6 C20,8 36,6 50,0 C64,6 80,8 100,6 L100,50 C98,76 74,92 50,100 C26,92 2,76 0,50 Z",
            "star", "M50,0 L61.8,38.2 L100,38.2 L69.1,61.8 L80.9,100 L50,76.4 L19.1,100 L30.9,61.8 L0,38.2 L38.2,38.2 Z", "spark", "M50,0 C53,36 64,47 100,50 C64,53 53,64 50,100 C47,64 36,53 0,50 C36,47 47,36 50,0 Z", "burst", "", "gear", "",
            "heart", "M50,100 C20,72 0,54 0,28 C0,10 12,0 27,0 C38,0 46,7 50,17 C54,7 62,0 73,0 C88,0 100,10 100,28 C100,54 80,72 50,100 Z", "drop", "M50,0 C62,24 92,46 92,68 C92,88 74,100 50,100 C26,100 8,88 8,68 C8,46 38,24 50,0 Z", "moon", "M66,0 C30,2 4,24 4,52 C4,80 30,100 60,100 C76,100 90,94 98,84 C62,88 38,70 38,42 C38,24 48,8 66,0 Z",
            "bolt", "M62,0 L8,58 L44,58 L30,100 L92,38 L54,38 Z", "arrow", "M0,30 L58,30 L58,0 L100,50 L58,100 L58,70 L0,70 Z", "chevron", "M0,0 L46,0 L100,50 L46,100 L0,100 L54,50 Z", "cross", "M34,0 L66,0 L66,34 L100,34 L100,66 L66,66 L66,100 L34,100 L34,66 L0,66 L0,34 L34,34 Z",
            "flame", "M54,0 C60,22 88,34 90,64 C91,86 74,100 50,100 C26,100 9,86 10,62 C11,48 18,40 24,30 C26,42 32,46 38,46 C34,30 40,12 54,0 Z M50,96 C62,96 70,88 69,76 C68,64 56,60 54,46 C46,56 32,64 32,78 C32,88 40,96 50,96 Z",
            "claw", "M10,2 C18,34 18,66 4,100 C26,72 30,30 22,0 Z M44,0 C54,34 52,68 34,100 C62,70 66,28 58,0 Z M80,2 C88,30 86,60 70,92 C94,66 100,28 92,0 Z", "wing", "M100,0 C72,2 36,6 0,40 C26,34 44,34 58,36 C40,42 28,50 20,62 C38,54 54,54 66,56 C54,62 46,70 42,80 C54,74 66,74 74,76 C68,82 66,90 66,100 C86,86 100,56 100,0 Z",
            "splash", "", "brush", "M3,30 C20,22 38,26 55,20 C70,15 84,20 97,14 L92,24 L100,26 L90,36 L99,44 L91,52 L97,62 L88,66 L95,78 C78,74 62,84 44,80 C30,78 18,86 5,80 L12,72 L1,66 L10,58 L0,50 L9,44 Z", "bubble", "M14,0 L86,0 C94,0 100,6 100,16 L100,58 C100,68 94,74 86,74 L46,74 L22,100 L26,74 L14,74 C6,74 0,68 0,58 L0,16 C0,6 6,0 14,0 Z",
            "banner", "M0,18 C18,4 34,4 50,14 C66,24 82,24 100,10 L100,82 C82,96 66,96 50,86 C34,76 18,76 0,90 Z", "ribbon", "M14,0 L86,0 L86,14 L100,14 L90,56 L100,100 L74,100 L74,84 L26,84 L26,100 L0,100 L10,56 L0,14 L14,14 Z" };
        static readonly string[] stripes = {
            "one", "M0,0 L100,0 L100,100 L0,100 Z", "two", "M0,0 L100,0 L100,38 L0,38 Z M0,62 L100,62 L100,100 L0,100 Z", "three", "M0,0 L100,0 L100,22 L0,22 Z M0,39 L100,39 L100,61 L0,61 Z M0,78 L100,78 L100,100 L0,100 Z", "pin", "M0,0 L100,0 L100,60 L0,60 Z M0,76 L100,76 L100,84 L0,84 Z M0,92 L100,92 L100,100 L0,100 Z", "rails", "M0,0 L100,0 L100,8 L0,8 Z M0,20 L100,20 L100,80 L0,80 Z M0,92 L100,92 L100,100 L0,100 Z",
            "fade3", "M0,0 L100,0 L100,44 L0,44 Z M0,56 L100,56 L100,76 L0,76 Z M0,86 L100,86 L100,93 L0,93 Z M0,98 L100,98 L100,100 L0,100 Z", "wedge", "M0,44 L100,0 L100,100 L0,56 Z", "wedge2", "M0,38 L100,0 L100,30 L0,46 Z M0,54 L100,48 L100,100 L0,62 Z", "blade", "M0,100 L84,0 L100,0 L100,34 L46,82 Z", "speed", "M0,0 L100,0 L96,24 L0,24 Z M12,38 L93.7,38 L89.7,62 L12,62 Z M28,76 L87.3,76 L83.3,100 L28,100 Z",
            "kink", "M0,58 L34,58 L46,0 L100,0 L100,42 L56,42 L44,100 L0,100 Z", "kink2", "M0,62 L36,62 L47,0 L100,0 L100,24 L53,24 L42,86 L0,86 Z M0,92 L45,92 L56,30 L100,30 L100,38 L60,38 L49,100 L0,100 Z", "hook", "M0,26 C40,26 62,22 100,0 C92,40 70,58 40,64 C62,68 74,74 84,88 C56,72 26,74 0,74 Z", "sweep", "M0,100 C40,92 74,60 100,0 C96,54 66,100 24,100 Z", "wave", "", "zigzag", "M0,58 L16,0 L34,62 L52,0 L70,62 L86,0 L100,44 L100,82 L86,38 L70,100 L52,38 L34,100 L16,38 L0,96 Z",
            "hazard", "", "checks", "", "checks3", "", "dots", "", "arrows", "", "barbs", "M0,40 C30,40 50,34 62,0 C62,22 58,34 52,42 L72,42 C82,40 90,34 100,18 C98,40 90,50 78,54 C90,58 96,70 98,88 C88,70 80,66 70,64 L50,64 C58,72 62,84 62,100 C50,70 30,62 0,62 Z", "torn", "", "scallop", "", "lines", "", "bars", "" };
        static readonly Dictionary<string, Geometry> made = new Dictionary<string, Geometry>();
        public static readonly string[] Shapes = Names(shapes), Stripes = Names(stripes), Plates = { "none", "disc", "box", "plate", "slant", "shield", "oval", "hexagon" };
        public static readonly string[] Patterns = { "flames", "shards", "wave", "zigzag", "chevron", "rays", "checks", "dots", "camo", "sweep", "tartan", "scales", "honeycomb", "zebra", "spots", "bricks", "contours", "splatter", "circuit", "triangles", "stars", "rain" };
        static string[] Names(string[] a) { var o = new string[a.Length / 2]; for (int i = 0; i < o.Length; i++) o[i] = a[2 * i]; return o; }
        static string N(double v) { return v.ToString("0.##", CultureInfo.InvariantCulture); }
        static string At(double x, double y) { return N(x) + "," + N(y) + " "; }
        static string Box(double x, double y, double w, double h) { return "M" + At(x, y) + "L" + At(x + w, y) + At(x + w, y + h) + At(x, y + h) + "Z "; }
        static string Disc(double x, double y, double rx, double ry) { return "M" + At(x - rx, y) + "A" + N(rx) + "," + N(ry) + " 0 1 1 " + At(x + rx, y) + "A" + N(rx) + "," + N(ry) + " 0 1 1 " + At(x - rx, y) + "Z "; }
        static string Teeth(int n, double r, double cut) { string d = "M"; for (int i = 0; i < 2 * n; i++) { double a = Math.PI * i / n - Math.PI / 2, k = i % 2 == 0 ? r : cut; d += At(50 + k * Math.Cos(a), 50 + k * Math.Sin(a)) + (i == 0 ? "L" : ""); } return d + "Z"; }
        static string Band(Func<double, double> y, Func<double, double> half) { string d = "M"; for (int x = 0; x <= 100; x += 2) d += At(x, y(x) - half(x)) + (x == 0 ? "L" : ""); for (int x = 100; x >= 0; x -= 2) d += At(x, y(x) + half(x)); return d + "Z "; }
        static Geometry One(string kind, string s)
        {
            string key = kind + "/" + s; Geometry g; lock (made) { if (made.TryGetValue(key, out g)) return g; } string[] from = kind == "stripe" ? stripes : shapes; string d = from[1]; for (int i = 0; i < from.Length; i += 2) if (from[i] == s) d = from[i + 1]; var r = new Random(5); var b = new StringBuilder("F1 ");
            if (d == "") switch (s)
            {
                case "plate": g = new RectangleGeometry(new Rect(0, 0, 100, 100), 16, 16); break;
                case "disc": g = new EllipseGeometry(new Point(50, 50), 50, 50); break;
                case "ring": d = "F0 " + Disc(50, 50, 50, 50) + Disc(50, 50, 36, 36); break;
                case "burst": d = Teeth(14, 50, 36); break;
                case "gear": b.Length = 0; b.Append("F0 M"); for (int i = 0; i < 48; i++) { double a = 2 * Math.PI * (i + 0.5) / 48, k = i % 4 < 2 ? 50 : 40; b.Append(At(50 + k * Math.Cos(a), 50 + k * Math.Sin(a))); if (i == 0) b.Append("L"); } b.Append("Z " + Disc(50, 50, 18, 18)); d = b.ToString(); break;
                case "splash":
                    { var p = new List<Point>(); int n = 26; for (int i = 0; i < n; i++) { double a = 2 * Math.PI * i / n, k = i % 2 == 0 ? 34 + 14 * r.NextDouble() : 20 + 7 * r.NextDouble(); p.Add(new Point(50 + k * Math.Cos(a), 50 + k * Math.Sin(a))); } b.Append("M" + At((p[n - 1].X + p[0].X) / 2, (p[n - 1].Y + p[0].Y) / 2)); for (int i = 0; i < n; i++) { Point q = p[i], z = p[(i + 1) % n]; b.Append("Q" + At(q.X, q.Y) + At((q.X + z.X) / 2, (q.Y + z.Y) / 2)); } b.Append("Z ");
                      for (int i = 0; i < 9; i++) { double a = 6.28 * r.NextDouble(), k = 40 + 9 * r.NextDouble(), q = 1 + 3 * r.NextDouble(); b.Append(Disc(50 + k * Math.Cos(a) * 0.95, 50 + k * Math.Sin(a) * 0.95, q, q)); } d = b.ToString(); break; }
                case "wave": d = Band(delegate (double x) { return 50 + 28 * Math.Sin(x / 100 * 4 * Math.PI); }, delegate { return 20; }); break;
                case "hazard": for (int i = -1; i < 11; i++) b.Append("M" + At(i * 10, 100) + "L" + At(i * 10 + 5, 100) + At(i * 10 + 13, 0) + At(i * 10 + 8, 0) + "Z "); g = Cut(b.ToString()); break;
                case "checks": case "checks3": { int rows = s == "checks" ? 2 : 3, cols = s == "checks" ? 24 : 30; for (int y = 0; y < rows; y++) for (int x = 0; x < cols; x++) if ((x + y & 1) == 0) b.Append(Box(x * 100.0 / cols, y * 100.0 / rows, 100.0 / cols, 100.0 / rows)); d = b.ToString(); break; }
                case "dots": for (int y = 0; y < 6; y++) for (int x = 0; x < 34; x++) { double k = 1 - x / 34.0; b.Append(Disc((x + 0.5) * 100 / 34, (y + ((x & 1) == 0 ? 0.28 : 0.72)) * 100 / 6, 1.55 * k, 8.8 * k)); } d = b.ToString(); break;
                case "arrows": for (int i = 0; i < 7; i++) { double x = i * 14.6, w = 7; b.Append("M" + At(x, 0) + "L" + At(x + w, 0) + At(x + w + 5, 50) + At(x + w, 100) + At(x, 100) + At(x + 5, 50) + "Z "); } d = b.ToString(); break;
                case "torn": { b.Append("M0,18 L"); for (int x = 2; x <= 100; x += 2) b.Append(At(x, 12 + 16 * r.NextDouble())); for (int x = 100; x >= 0; x -= 2) b.Append(At(x, 72 + 18 * r.NextDouble())); b.Append("Z "); d = b.ToString(); break; }
                case "scallop": b.Append("M0,0 L100,0 "); for (int i = 5; i > 0; i--) { double x = i * 20; b.Append("C" + At(x - 1, 60) + At(x - 7, 100) + At(x - 10, 100) + "C" + At(x - 13, 100) + At(x - 19, 60) + At(x - 20, 0)); } b.Append("Z "); d = b.ToString(); break;
                case "lines": for (int i = 0; i < 8; i++) { double a = 40 * r.NextDouble(), z = 100 - 30 * r.NextDouble(); b.Append("M" + At(a, i * 12.5 + 6) + "L" + At(z, i * 12.5 + 1.5) + At(z, i * 12.5 + 10.5) + "Z "); } d = b.ToString(); break;
                default: { double x = 0; for (int i = 0; i < 12 && x < 100; i++) { double w = 14 * Math.Pow(0.80, i); b.Append("M" + At(x + 8, 0) + "L" + At(x + 8 + w, 0) + At(x + w, 100) + At(x, 100) + "Z "); x += w + 3.2; } g = Cut(b.ToString()); break; }          // bars
            }
            if (g == null) g = Geometry.Parse(d); g.Freeze(); lock (made) made[key] = g; return g;
        }
        static Geometry Cut(string d) { return Cut(Geometry.Parse(d)); }
        static Geometry Cut(Geometry g) { return Geometry.Combine(g, new RectangleGeometry(new Rect(0, 0, 100, 100)), GeometryCombineMode.Intersect, null); }

        // ---- patterns: two colours ------------------------------------------------------------------------------------------------
        static readonly Dictionary<string, Geometry[]> two = new Dictionary<string, Geometry[]>();
        static Geometry[] Pattern(string s)
        {
            if (Array.IndexOf(LivDesign.All, s) >= 0) return LivDesign.Of(s); lock (two) { Geometry[] had; if (two.TryGetValue(s, out had)) return had; }
            var a = new StringBuilder("F1 "); var b = new StringBuilder("F1 "); var r = new Random(23);
            switch (s)
            {
                case "tartan": for (int i = 0; i < 4; i++) { a.Append(Box(i * 25 + 4, 0, 9, 100)); a.Append(Box(0, i * 25 + 4, 100, 9)); b.Append(Box(i * 25 + 17, 0, 1.6, 100)); b.Append(Box(i * 25 + 20.5, 0, 1.6, 100)); b.Append(Box(0, i * 25 + 17, 100, 1.6)); b.Append(Box(0, i * 25 + 20.5, 100, 1.6)); } break;
                case "scales": for (int y = 0; y < 9; y++) for (int x = -1; x < 9; x++) { double cx = (x + ((y & 1) == 0 ? 0.5 : 1)) * 12.5, cy = y * 12.5; b.Append("M" + At(cx - 6.25, cy) + "A6.25,12 0 0 0 " + At(cx + 6.25, cy) + "L" + At(cx + 5, cy) + "A5,10 0 0 1 " + At(cx - 5, cy) + "Z "); if ((x * 7 + y * 3) % 4 != 1) a.Append("M" + At(cx - 4.4, cy + 1) + "A4.4,8.4 0 0 0 " + At(cx + 4.4, cy + 1) + "Z "); } break;
                case "honeycomb": for (int y = 0; y < 8; y++) for (int x = 0; x < 9; x++) { double cx = x * 12.5 + ((y & 1) == 0 ? 0 : 6.25), cy = y * 14.4, k = Math.Max(0.12, 1.02 - x / 9.5); var t = (x * 5 + y * 3) % 7 == 0 ? b : a; t.Append("M"); for (int i = 0; i < 6; i++) { double q = Math.PI / 3 * i + Math.PI / 6; t.Append(At(cx + 6.4 * k * Math.Cos(q), cy + 8.4 * k * Math.Sin(q)) + (i == 0 ? "L" : "")); } t.Append("Z "); } break;
                case "zebra": for (int i = 0; i < 9; i++) { double x = i * 12 + 2, w = 3.4 + 2 * r.NextDouble(), k = 6 * r.NextDouble(); a.Append("M" + At(x, 0) + "C" + At(x + 14 + k, 26) + At(x - 12, 52) + At(x + 6 + k, 100) + "L" + At(x + 6 + k + w * 0.3, 100) + "C" + At(x - 12 + 2 * w, 54) + At(x + 14 + k + 2 * w, 26) + At(x + w * 1.6, 0) + "Z "); if (i % 2 == 0) a.Append("M" + At(x + 8, 40) + "C" + At(x + 4, 56) + At(x + 6, 66) + At(x + 12, 76) + "C" + At(x + 9, 64) + At(x + 9, 54) + At(x + 8, 40) + "Z "); } break;
                case "spots": for (int y = 0; y < 7; y++) for (int x = 0; x < 9; x++) { double cx = (x + 0.5 + 0.5 * (r.NextDouble() - 0.5) + ((y & 1) == 0 ? 0 : 0.5)) * 12, cy = (y + 0.5 + 0.4 * (r.NextDouble() - 0.5)) * 14.5, k = 0.75 + 0.45 * r.NextDouble(), t = 6.28 * r.NextDouble(); for (int i = 0; i < 3; i++) { double q = t + i * 2.1, q2 = q + 1.45; a.Append("M" + At(cx + 4.2 * k * Math.Cos(q), cy + 5.4 * k * Math.Sin(q)) + "A" + N(4.2 * k) + "," + N(5.4 * k) + " 0 0 1 " + At(cx + 4.2 * k * Math.Cos(q2), cy + 5.4 * k * Math.Sin(q2)) + "L" + At(cx + 2.2 * k * Math.Cos(q2), cy + 2.9 * k * Math.Sin(q2)) + "A" + N(2.4 * k) + "," + N(3 * k) + " 0 0 0 " + At(cx + 2.2 * k * Math.Cos(q), cy + 2.9 * k * Math.Sin(q)) + "Z "); } b.Append(Disc(cx, cy, 1.7 * k, 2.2 * k)); } break;
                case "bricks": for (int y = 0; y < 8; y++) for (int x = -1; x < 6; x++) { double x0 = x * 20 + ((y & 1) == 0 ? 0 : 10), k = Math.Min(1, Math.Max(0, 1.25 - (x + ((y & 1) == 0 ? 0 : 0.5)) / 5)); if (r.NextDouble() > k) continue; (r.NextDouble() < 0.72 ? a : b).Append(Box(x0 + 0.7, y * 12.5 + 1.2, 18.6, 10.1)); } break;
                case "contours": for (int i = 0; i < 9; i++) { double q = 6 + i * 6.5, w = i % 3 == 0 ? 1.5 : 0.7; var t = i % 3 == 0 ? b : a; for (int side = 0; side < 2; side++) { double cx = side == 0 ? 30 : 74, cy = side == 0 ? 58 : 34, f = side == 0 ? 1 : 0.86; string o = "", n = ""; for (int k = 0; k <= 48; k++) { double an = 2 * Math.PI * k / 48, rad = q * f * (1 + 0.16 * Math.Sin(3 * an + side) + 0.08 * Math.Sin(5 * an + 2 * side)); o += (k == 0 ? "M" : k == 1 ? "L" : "") + At(cx + rad * Math.Cos(an), cy + rad * 1.2 * Math.Sin(an)); double r2 = rad - w; n = At(cx + r2 * Math.Cos(an), cy + r2 * 1.2 * Math.Sin(an)) + n; } t.Append(o + n + "Z "); } } break;
                case "splatter": for (int i = 0; i < 120; i++) { double x = 100 * Math.Pow(r.NextDouble(), 1.7), y = 100 * r.NextDouble(), k = (0.4 + 5.5 * Math.Pow(r.NextDouble(), 4)) * (1.15 - x / 110); (i % 3 == 0 ? b : a).Append(Disc(x, y, k, k * (1 + 0.5 * r.NextDouble()))); if (i % 9 == 0) a.Append("M" + At(x, y - k) + "L" + At(x + 6 + 9 * r.NextDouble(), y + 1.2) + At(x, y + k) + "Z "); } break;
                case "circuit": for (int i = 0; i < 22; i++) { double x = -6 + 70 * r.NextDouble(), y = (i + 0.5) * 100 / 22, l = 14 + 24 * r.NextDouble(), up = (r.NextDouble() < 0.5 ? -1 : 1) * (4 + 8 * r.NextDouble()), w = 0.9; var t = i % 4 == 0 ? b : a; double x1 = x + l, x2 = x1 + Math.Abs(up) * 0.6, x3 = x2 + l * 0.6; t.Append("M" + At(x, y - w) + "L" + At(x1, y - w) + At(x2, y + up - w) + At(x3, y + up - w) + At(x3, y + up + w) + At(x2 - 0.4, y + up + w) + At(x1 - 0.4, y + w) + At(x, y + w) + "Z " + Disc(x3 + 1, y + up, 1.7, 2.6)); } break;
                case "triangles": for (int y = 0; y < 6; y++) for (int x = 0; x < 12; x++) { double x0 = x * 8.34, y0 = y * 16.7, k = 1.2 - x / 11.0; if (r.NextDouble() > k) continue; bool up = r.NextDouble() < 0.5; (r.NextDouble() < 0.65 ? a : b).Append(up ? "M" + At(x0 + 0.5, y0 + 16) + "L" + At(x0 + 4.2, y0 + 1) + At(x0 + 7.9, y0 + 16) + "Z " : "M" + At(x0 + 0.5, y0 + 1) + "L" + At(x0 + 7.9, y0 + 1) + At(x0 + 4.2, y0 + 16) + "Z "); } break;
                case "stars": for (int i = 0; i < 46; i++) { double x = 100 * r.NextDouble(), y = 100 * r.NextDouble(), k = 1.2 + 4.2 * Math.Pow(r.NextDouble(), 2); var t = i % 4 == 0 ? b : a; t.Append("M"); for (int j = 0; j < 10; j++) { double q = Math.PI * j / 5 - Math.PI / 2, m = j % 2 == 0 ? k : k * 0.42; t.Append(At(x + m * Math.Cos(q), y + 1.6 * m * Math.Sin(q)) + (j == 0 ? "L" : "")); } t.Append("Z "); } break;
                default: for (int i = 0; i < 64; i++) { double x = 104 * r.NextDouble() - 4, y = 100 * r.NextDouble(), l = 6 + 14 * r.NextDouble(), w = 0.35 + 0.5 * r.NextDouble(); (i % 4 == 0 ? b : a).Append("M" + At(x, y) + "L" + At(x + w, y + 0.6) + At(x + w - l * 0.35, y + l) + At(x - w - l * 0.35, y + l) + "Z "); } break;          // rain
            }
            Func<StringBuilder, Geometry> of = delegate (StringBuilder t) { return t.Length < 4 ? Geometry.Empty : Cut(t.ToString()); }; var g = new[] { of(a), of(b) }; foreach (var x in g) x.Freeze(); lock (two) two[s] = g; return g;
        }

        // ---- letters and numbers -------------------------------------------------------------------------------------------------------
        public static readonly string[] Fonts = { "Impact", "Arial Black", "Bahnschrift", "Segoe UI Black", "Franklin Gothic Medium", "Trebuchet MS", "Georgia", "Palatino Linotype", "Consolas", "Comic Sans MS", "Segoe Print", "Segoe Script", "Ink Free", "Gabriola", "MV Boli", "Sylfaen" };
        public static readonly string[] Digits = { "#block", "#loop", "#line", "#cut", "#stencil", "#slim" };          // our own ones, for numbers
        static readonly string[] bones = { "M10,10 L50,10 L50,90 L10,90 Z", "M14,24 L34,10 L34,90", "M10,10 L50,10 L50,50 L10,50 L10,90 L50,90", "M10,10 L50,10 L50,90 L10,90 M20,50 L50,50", "M10,10 L10,58 L50,58 M42,34 L42,90", "M50,10 L10,10 L10,48 L50,48 L50,90 L10,90", "M50,10 L10,10 L10,90 L50,90 L50,50 L10,50", "M10,10 L50,10 L28,90", "M10,10 L50,10 L50,90 L10,90 Z M10,50 L50,50", "M50,52 L10,52 L10,10 L50,10 L50,90 L10,90" },
            soft = { "M30,10 C46,10 50,24 50,50 C50,76 46,90 30,90 C14,90 10,76 10,50 C10,24 14,10 30,10 Z", "M14,26 C22,22 30,16 32,10 L32,90", "M10,30 C10,16 18,10 30,10 C44,10 50,18 50,30 C50,50 10,66 10,90 L50,90", "M11,20 C16,12 22,10 30,10 C42,10 49,18 49,29 C49,42 40,48 28,48 C42,48 50,56 50,69 C50,82 42,90 30,90 C20,90 13,86 10,78", "M38,10 L10,62 L52,62 M40,40 L40,90", "M48,10 L15,10 L12,46 C18,40 24,38 30,38 C44,38 50,48 50,64 C50,80 42,90 29,90 C20,90 13,86 10,79", "M42,10 C22,24 10,42 10,64 C10,80 18,90 30,90 C42,90 50,80 50,66 C50,52 42,44 30,44 C20,44 12,50 10,62", "M10,10 L50,10 C38,34 28,60 26,90", "M30,48 C18,48 12,40 12,29 C12,18 18,10 30,10 C42,10 48,18 48,29 C48,40 42,48 30,48 C16,48 10,56 10,69 C10,82 18,90 30,90 C42,90 50,82 50,69 C50,56 44,48 30,48 Z", "M18,90 C38,76 50,58 50,36 C50,20 42,10 30,10 C18,10 10,20 10,34 C10,48 18,56 30,56 C40,56 48,50 50,38" };
        static bool Own(string font) { return font.StartsWith("#", StringComparison.Ordinal); }
        // One of ours. A livery can come from anybody, and Windows takes the name of a font for a place too: \\somebody\share\#font would be fetched there.
        public static bool Has(string font) { return font == "" || Array.IndexOf(Fonts, font) >= 0 || Array.IndexOf(Digits, font) >= 0; }
        static readonly Dictionary<string, Geometry> cut = new Dictionary<string, Geometry>();
        static Geometry Digit(char c, string font)
        {
            string key = c + font; lock (cut) { Geometry had1; if (cut.TryGetValue(key, out had1)) return had1; } var made = Digit1(c, font); made.Freeze(); lock (cut) cut[key] = made; return made;
        }
        static Geometry Digit1(char c, string font)
        {
            int i = c - '0'; bool loop = font == "#loop", slim = font == "#slim"; var g = Geometry.Parse((loop ? soft : bones)[i]); var pen = new Pen(Brushes.Black, slim ? 9 : loop ? 17 : 20) { LineJoin = loop ? PenLineJoin.Round : PenLineJoin.Miter, StartLineCap = loop ? PenLineCap.Round : PenLineCap.Square, EndLineCap = loop ? PenLineCap.Round : PenLineCap.Square, MiterLimit = 2.2 };
            Geometry o = g.GetWidenedPathGeometry(pen).GetOutlinedPathGeometry();
            if (font == "#line") o = Geometry.Combine(o, g.GetWidenedPathGeometry(new Pen(Brushes.Black, 5) { LineJoin = PenLineJoin.Miter, StartLineCap = PenLineCap.Square, EndLineCap = PenLineCap.Square }), GeometryCombineMode.Exclude, null);
            if (font == "#stencil") o = Geometry.Combine(o, Geometry.Parse(i == 1 ? Box(-10, 46, 80, 6) : i == 7 ? Box(-10, 30, 80, 6) : Box(27, -10, 6, 120)), GeometryCombineMode.Exclude, null);
            if (font == "#cut") { string d = "F1 "; for (int k = 0; k < 4; k++) d += "M" + At(-10, 60 + 11 * k) + "L" + At(80, 52 + 11 * k) + At(80, 54.5 + 11 * k + k * 1.0) + At(-10, 62.5 + 11 * k + k * 1.0) + "Z "; o = Geometry.Combine(o, Geometry.Parse(d), GeometryCombineMode.Exclude, null); }
            return o;
        }
        public static Geometry Letters(string s, string font)
        {
            if (font == "" || !Has(font)) font = "Impact"; if (Own(font))
            {
                var g = new GeometryGroup { FillRule = FillRule.Nonzero }; double x = 0, slope = font == "#cut" ? -0.18 : 0; foreach (char c in s) { if (c < '0' || c > '9') { x += 34; continue; } var d = Digit(c, font).Clone(); d.Transform = new MatrixTransform(1, 0, slope, 1, x - slope * 50, 0); g.Children.Add(d); x += c == '1' ? 52 : 66; } if (g.Children.Count > 0) return g; font = "Impact";
            }
            bool heavy = font != "Gabriola" && font != "Sylfaen" && font != "Ink Free" && font != "Segoe UI Black" && font != "Impact";
            var f = new Typeface(new FontFamily(font + ", Segoe UI, Microsoft YaHei"), FontStyles.Normal, heavy ? FontWeights.Bold : FontWeights.Normal, FontStretches.Normal);
#pragma warning disable 618
            var t = new FormattedText(s, CultureInfo.InvariantCulture, FlowDirection.LeftToRight, f, 100, Brushes.Black);
#pragma warning restore 618
            return t.BuildGeometry(new Point());
        }
        static List<string> there;
        public static List<string> There { get { if (there == null) { var all = new HashSet<string>(StringComparer.OrdinalIgnoreCase); foreach (var f in System.Windows.Media.Fonts.SystemFontFamilies) all.Add(f.Source); there = new List<string>(); foreach (string f in Fonts) if (all.Contains(f)) there.Add(f); } return there; } }

        // ---- how a layer is drawn, in a box of w by h -----------------------------------------------------------------------------------
        // Width by height as it comes.
        public static double Ratio(PaintLayer p, PaintDoc d)
        {
            if (p.Kind == "text" || p.Kind == "number" && p.What == "none") { var b = Letters(p.Text == "" ? "0" : p.Text, p.Font).Bounds; return b.IsEmpty || b.Height <= 0 ? 1 : Math.Max(0.05, Math.Min(40, b.Width / b.Height)); }
            if (p.Kind == "picture") { var b = d == null ? null : d.Picture(p.What); return b == null ? 1 : (double)b.PixelWidth / b.PixelHeight; }
            if (p.Kind == "stripe") return p.What == "dots" || p.What == "bars" ? 5 : p.What == "scallop" || p.What == "hook" || p.What == "barbs" || p.What == "blade" || p.What == "sweep" ? 4 : 8; if (p.Kind == "pattern") return 1.8; if (p.Kind == "sticker") return PaintStickers.Ratio(p.What); if (p.Kind == "number") return p.What == "oval" ? 1.35 : p.What == "slant" ? 1.4 : 1;
            return p.What == "brush" ? 2.4 : p.What == "banner" || p.What == "ribbon" ? 2.2 : p.What == "bubble" ? 1.3 : p.What == "slant" ? 1.5 : p.What == "half" ? 2 : p.What == "wing" ? 1.4 : 1;
        }
        static Geometry Fit(Geometry g, Rect from, Rect to)
        {
            var m = new Matrix(); m.Translate(-from.X, -from.Y); m.Scale(to.Width / Math.Max(1e-6, from.Width), to.Height / Math.Max(1e-6, from.Height)); m.Translate(to.X, to.Y); g = g.Clone(); if (g.Transform != null) m = g.Transform.Value * m; g.Transform = new MatrixTransform(m); return g;
        }
        static Brush Fill(PaintLayer p)
        {
            if (p.Fade == "") return new SolidColorBrush(p.A); Color a = p.A, b = p.B; if (b.A == 0) b = Color.FromArgb(0, a.R, a.G, a.B); if (a.A == 0) a = Color.FromArgb(0, b.R, b.G, b.B);
            if (p.Fade == "round") return new RadialGradientBrush(a, b); return new LinearGradientBrush(a, b, p.Fade == "along" ? 0 : 90);
        }
        static void Put(DrawingContext dc, Geometry g, Brush fill, Color line, double width)
        {
            if (width > 0.01) { var b = new SolidColorBrush(line); dc.DrawGeometry(b, new Pen(b, width * 2) { LineJoin = PenLineJoin.Round }, g); } dc.DrawGeometry(fill, null, g);
        }
        public static void Draw(DrawingContext dc, PaintLayer p, PaintDoc d, double w, double h)
        {
            var unit = new Rect(0, 0, 100, 100); double e = p.Edge * Math.Min(w, h); var box = new Rect(e, e, Math.Max(0.01, w - 2 * e), Math.Max(0.01, h - 2 * e)); var fill = Fill(p); dc.PushClip(new RectangleGeometry(new Rect(0, 0, w, h)));
            if (p.Kind == "picture") { var b = d == null ? null : d.Picture(p.What); if (b != null) dc.DrawImage(b, new Rect(0, 0, w, h)); }
            else if (p.Kind == "pattern") { var g = Pattern(p.What); dc.DrawGeometry(fill, null, Fit(g[0], unit, new Rect(0, 0, w, h))); if (p.B.A > 0) dc.DrawGeometry(new SolidColorBrush(p.B), null, Fit(g[1], unit, new Rect(0, 0, w, h))); }
            else if (p.Kind == "sticker") PaintStickers.Draw(dc, p.What, box, p.A, p.B, p.Line, e);
            else if (p.Kind == "text") { var g = Letters(p.Text == "" ? " " : p.Text, p.Font); if (!g.Bounds.IsEmpty) Put(dc, Fit(g, g.Bounds, box), fill, p.Line, e); }
            else if (p.Kind == "number")
            {
                var g = Letters(p.Text == "" ? "0" : p.Text, p.Font); if (p.What == "none") { if (!g.Bounds.IsEmpty) Put(dc, Fit(g, g.Bounds, box), fill, p.Line, e); }
                else
                {
                    Put(dc, Fit(One("shape", p.What == "oval" ? "disc" : p.What), unit, box), fill, p.Line, e);
                    if (!g.Bounds.IsEmpty) { double high = p.What == "shield" ? 0.50 : p.What == "disc" || p.What == "oval" || p.What == "hexagon" ? 0.58 : 0.70, wide = p.What == "slant" ? 0.60 : p.What == "disc" || p.What == "oval" ? 0.72 : 0.78, h1 = box.Height * high, w1 = h1 * g.Bounds.Width / g.Bounds.Height, k = Math.Min(1, box.Width * wide / w1), y = p.What == "shield" ? -0.02 * h : 0; dc.DrawGeometry(new SolidColorBrush(p.B), null, Fit(g, g.Bounds, new Rect(w / 2 - w1 * k / 2, h / 2 - h1 * k / 2 + y, w1 * k, h1 * k))); }
                }
            }
            else Put(dc, Fit(One(p.Kind, p.What), unit, box), fill, p.Line, e);
            dc.Pop();
        }

        // ---- as points, kept ------------------------------------------------------------------------------------------------------------
        class Had { public PaintPic Pic; public int Used; }
        static readonly Dictionary<string, Had> had = new Dictionary<string, Had>(); static int turn; const long Room = 48000000;      // 190 MB
        static string Key(PaintLayer p, int w, int h) { return p.Kind + "|" + p.What + "|" + p.Text + "|" + p.Font + "|" + p.Fade + "|" + p.A + p.B + p.Line + "|" + p.Edge.ToString("0.###", CultureInfo.InvariantCulture) + "|" + w + "x" + h; }
        const double Most = 3000000;      // points of one
        static string Size(PaintLayer p, PaintDoc d, double dense, double most1, out int pw, out int ph)
        {
            double w = p.W * dense, h = p.H * dense, k = Math.Min(1, Math.Min(3072 / Math.Max(w, h), Math.Sqrt(most1 / (w * h)))); w *= k; h *= k; double most = Math.Max(w, h), step = Math.Pow(2, Math.Ceiling(Math.Log(most, 2) * 2 - 0.01) / 2); w *= step / most; h *= step / most;   // in steps: a layer that grows isn't drawn new every time
            pw = Math.Max(4, (int)Math.Round(w)); ph = Math.Max(4, (int)Math.Round(h)); return Key(p, pw, ph) + (p.Kind == "picture" && d != null ? d.GetHashCode().ToString() : "");
        }
        public static PaintPic Of(PaintLayer p, PaintDoc d, double dense) { return Of(p, d, dense, Most); }
        static PaintPic Of(PaintLayer p, PaintDoc d, double dense, double most)
        {
            int pw, ph; string key = Size(p, d, dense, most, out pw, out ph); Had o; lock (had) if (had.TryGetValue(key, out o)) { o.Used = ++turn; return o.Pic; }
            var v = new DrawingVisual(); using (var dc = v.RenderOpen()) Draw(dc, p, d, pw, ph); RenderOptions.SetBitmapScalingMode(v, BitmapScalingMode.HighQuality); var b = new RenderTargetBitmap(pw, ph, 96, 96, PixelFormats.Pbgra32); b.Render(v);
            var made = new PaintPic(b); lock (had) { had[key] = o = new Had { Pic = made, Used = ++turn }; long all = 0; foreach (var x in had.Values) all += x.Pic.Size; if (all > Room) { var l = new List<KeyValuePair<string, Had>>(had); l.Sort(delegate (KeyValuePair<string, Had> a, KeyValuePair<string, Had> c) { return a.Value.Used.CompareTo(c.Value.Used); }); foreach (var x in l) { if (all < Room * 3 / 4 || x.Value == o) break; all -= x.Value.Pic.Size; had.Remove(x.Key); } } }
            return o.Pic;
        }
        // The layers of a livery, ready to shine. dense: points of their pictures to a metre.
        public static PaintRay[] Rays(PaintDoc d, IList<PaintLayer> layers, double dense)
        {
            // All of them are held at once: where they would be more than Room together (each with its smaller sizes), the largest are drawn with fewer points.
            double most = Most; for (int i = 0; i < 40; i++, most *= 0.8) { long all = 0; var seen = new HashSet<string>(StringComparer.Ordinal); foreach (var p in layers) { int w, h; if (!p.Off && p.See > 0 && seen.Add(Size(p, d, dense, most, out w, out h))) all += (long)w * h * 4 / 3; } if (all <= Room) break; }
            var o = new List<PaintRay>(); foreach (var p in layers) { if (p.Off || p.See <= 0) continue; var pic = Of(p, d, dense, most); if (pic.Empty) continue; o.Add(p.Ray(pic)); if (p.Both && p.On != "around") o.Add(p.Twin().Ray(pic)); } return o.ToArray();
        }
        // A small drawing of one, for lists and drawers.
        public static ImageSource Small(PaintLayer p, PaintDoc d, double w, double h)
        {
            double r = p.W / p.H, dw = w, dh = h; if (r > w / h) dh = Math.Max(3, w / r); else dw = Math.Max(3, h * r); var g = new DrawingGroup(); using (var dc = g.Open()) { dc.DrawRectangle(Brushes.Transparent, null, new Rect(0, 0, w, h)); dc.PushTransform(new TranslateTransform((w - dw) / 2, (h - dh) / 2)); if (p.Lean != 0) dc.PushTransform(new SkewTransform(-p.Lean, 0, dw / 2, dh / 2)); if (p.Flip) dc.PushTransform(new ScaleTransform(-1, 1, dw / 2, 0)); Draw(dc, p, d, dw, dh); if (p.Flip) dc.Pop(); if (p.Lean != 0) dc.Pop(); dc.Pop(); } g.Freeze(); return new DrawingImage(g);
        }
    }
}
