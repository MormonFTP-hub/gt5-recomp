// Whole designs for a car, to begin with: each is a handful of layers fitted to the body at hand, in four colours that go together. They are ordinary
// layers afterwards. Ours; none of them is a racing team's.
using System;
using System.Collections.Generic;
using System.Windows.Media;

namespace Gt5Launcher
{
    static class PaintDesigns
    {
        public static readonly string[] All = { "twin", "rally", "seventies", "slash", "flames", "sweep", "endurance", "shark", "halftone", "shards", "twotone", "checker", "neon", "tartan", "drift", "camo" };
        // Ground, first, second, a spark of something else.
        public static readonly int[][] Four = {
            new[] { 0xF4F2EA, 0x1D3FA8, 0xE1222B, 0x15181F }, new[] { 0x15181F, 0xF7A81B, 0xF4F2EA, 0xE1222B }, new[] { 0xF1E4C3, 0xE4572E, 0xF3A712, 0x5B2A1D }, new[] { 0xE1222B, 0xF4F2EA, 0x15181F, 0xFFDD2E }, new[] { 0x0F4C3A, 0xF1E4C3, 0xE4B23C, 0xF4F2EA },
            new[] { 0x1B1F3B, 0x19D3C5, 0xF0379B, 0xF4F2EA }, new[] { 0xD9DDE2, 0x2A2F39, 0xF26B1D, 0xF4F2EA }, new[] { 0xFFD21F, 0x15181F, 0xF4F2EA, 0xE1222B }, new[] { 0x4B2A7B, 0xB5DC3A, 0xF4F2EA, 0x15181F }, new[] { 0xF4F2EA, 0xF05FA6, 0x3FB5E8, 0x2B2A4C }, new[] { 0x8C1119, 0xF1E4C3, 0xD9A441, 0x15181F }, new[] { 0x2B8FE3, 0xF4F2EA, 0xFFDD2E, 0x14245C } };
        static readonly int[] Usual = { 0, 4, 2, 6, 1, 11, 3, 11, 5, 9, 10, 7, 5, 4, 8, 6 };
        public static int[] Colours(int design, int mix) { return Four[(Usual[design % Usual.Length] + mix) % Four.Length]; }

        class Maker
        {
            public PaintBody B; public int[] C; public string No; public readonly List<PaintLayer> L = new List<PaintLayer>(); public double Len, Mid, Hi, Wide, Belt;
            public Maker(PaintBody b, int[] c, string no) { B = b; C = c; No = no; Len = b.Length; Mid = (b.Lo[2] + b.Hi[2]) / 2; Hi = b.Height; Wide = b.Width; Belt = b.Height * 0.60; }
            public PaintLayer Put(string kind, string what, string on, double x, double y, double w, double h, int colour)
            {
                var p = new PaintLayer { Kind = kind, What = what, On = on, X = x, Y = y, W = w, H = h, Name = "design", A = Ui.Rgb(C[colour]), B = Ui.Rgb(C[(colour + 1) % 4]), Line = Ui.Rgb(C[0]), Both = on == "left" }; L.Add(p); return p;
            }
            // A round number on both doors, one on the bonnet.
            public void Number(string plate, string font, double size, int paper, int ink, bool bonnet)
            {
                double z = (B.FrontAxle + B.RearAxle) / 2 - 0.05; if (plate == "none") { paper = Apart(paper, C[0]); if (Far(C[paper], C[1]) < 0.25) ink = -1; } else ink = Apart(ink, C[paper]); var p = Put("number", plate, "left", z, Belt - size * 0.56, size, size, paper); p.Text = No; p.Font = font; if (ink >= 0) p.B = Ui.Rgb(C[ink]); else { p.Edge = 0.05; p.Line = Ui.Rgb(Dark(C[paper]) ? 0xF4F2EA : 0x15181F); } if (plate == "none") Fit(p, size); if (!bonnet) return;
                var q = Put("number", plate, "top", 0, B.FrontAxle - 0.12, size * 0.9, size * 0.9, paper); q.Text = No; q.Font = font; q.B = p.B; q.Edge = p.Edge; q.Line = p.Line; q.Turn = 180; if (plate == "none") Fit(q, size * 0.9);
            }
            // The colour asked for, or the one of the four that can be read there.
            int Apart(int want, int on) { if (Far(C[want], on) >= 0.2) return want; int b = want; for (int i = 0; i < 4; i++) if (Far(C[i], on) > Far(C[b], on)) b = i; return b; }
            static double Light(int c) { return PaintLook.Lin[c >> 16 & 255] * 0.21 + PaintLook.Lin[c >> 8 & 255] * 0.72 + PaintLook.Lin[c & 255] * 0.07; }
            static bool Dark(int c) { return Light(c) < 0.22; }
            static double Far(int a, int b) { return Math.Abs(Math.Pow(Light(a), 0.45) - Math.Pow(Light(b), 0.45)); }
            static void Fit(PaintLayer p, double high) { p.H = high; p.W = high * PaintArt.Ratio(p, null); }
            // From the nose over the roof to the tail.
            public void Over(string what, double wide, int colour, double x)
            {
                foreach (string on in new[] { "top", "front", "back" }) { var p = Put("stripe", what, on, on == "front" ? x : x, on == "top" ? Mid : Hi * 0.4, on == "top" ? Len + 0.3 : Hi * 1.1, wide, colour); p.Turn = 90; if (x != 0) p.Both = true; if (on == "back") p.Turn = -90; if (on == "front") p.Turn = -90; if (on == "back" || on == "front") p.Flip = true; }
            }
        }
        // On a car painted in the first of the four colours. no: the number on it.
        public static List<PaintLayer> Of(int k, PaintBody b, int[] c, string no)
        {
            var m = new Maker(b, c, no); double L = m.Len, H = m.Hi, z = m.Mid, W = m.Wide, F = b.FrontAxle, R = b.RearAxle; PaintLayer p;
            switch (All[k % All.Length])
            {
                case "twin": m.Over("two", W * 0.32, 1, 0); p = m.Put("stripe", "pin", "left", z, H * 0.245, L, 0.12, 1); m.Number("disc", "#block", 0.44, 1, 0, false); break;
                case "rally":
                    p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.09, H * 0.5, L * 0.40, H * 1.6, 1); p.Lean = 24; p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.335, H * 0.5, L * 0.045, H * 1.6, 2); p.Lean = 24; p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.395, H * 0.5, L * 0.018, H * 1.6, 1); p.Lean = 24;
                    p = m.Put("shape", "box", "around", z, H * 0.13, L + 0.6, H * 0.22, 1); m.Number("plate", "#block", 0.46, 3, 1, true); break;
                case "seventies":
                    for (int i = 0; i < 4; i++) { p = m.Put("stripe", "kink", "left", z + 0.05, H * 0.44 + (1.5 - i) * 0.082, L * 1.02, 0.30, i == 0 ? 3 : i == 1 ? 1 : i == 2 ? 2 : 1); p.H = 0.30; if (i == 3) p.A = PaintMix(c[2], 0xFFFFFF, 0.45); }
                    for (int i = 0; i < 4; i++) { p = m.Put("stripe", "one", "top", 0.13 * (i - 1.5), z, L + 0.3, 0.13, i == 0 ? 3 : i == 1 ? 1 : 2); p.Turn = 90; if (i == 3) p.A = PaintMix(c[2], 0xFFFFFF, 0.45); } m.Number("disc", "#loop", 0.42, 3, 0, false); break;
                case "slash":
                    p = m.Put("stripe", "bars", "around", z - L * 0.10, H * 0.5, L * 0.66, H * 1.5, 1); p.Lean = 0; p = m.Put("shape", "box", "around", b.Hi[2] - L * 0.03, H * 0.5, L * 0.20, H * 1.6, 1); p.Lean = -26; p = m.Put("shape", "box", "around", b.Hi[2] - L * 0.155, H * 0.5, L * 0.028, H * 1.6, 2); p.Lean = -26; m.Number("none", "#cut", 0.44, 2, 0, false); L1(m).Edge = 0.05; L1(m).Line = Ui.Rgb(c[3]); break;
                case "flames":
                    p = m.Put("shape", "box", "around", b.Hi[2] + L * 0.5, H * 0.5, L, H * 1.6, 1); p.W = 2 * (p.X - F - L * 0.10); p = m.Put("pattern", "flames", "left", F - L * 0.16, H * 0.42, L * 0.62, H * 0.62, 1); p.B = Ui.Rgb(c[3]);
                    p = m.Put("pattern", "flames", "top", 0, F - L * 0.06, L * 0.36, W * 1.02, 1); p.Turn = 90; p.B = Ui.Rgb(c[3]); break;
                case "sweep":
                    p = m.Put("stripe", "sweep", "left", z - L * 0.05, H * 0.42, L * 1.02, H * 0.66, 1); p.Flip = false; p = m.Put("stripe", "sweep", "left", z - L * 0.02, H * 0.36, L * 1.06, H * 0.46, 2); p = m.Put("stripe", "hook", "top", 0.18, z + L * 0.30, L * 0.42, 0.34, 1); p.Turn = 90; p.Both = true; m.Number("oval", "#loop", 0.40, 1, 3, false); break;
                case "endurance":
                    p = m.Put("shape", "box", "around", b.Hi[2] - L * 0.05, H * 0.5, L * 0.26, H * 1.6, 1); p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.05, H * 0.5, L * 0.20, H * 1.6, 1); p = m.Put("stripe", "one", "left", z, H * 0.36, L * 1.02, H * 0.16, 1); p = m.Put("stripe", "one", "left", z, H * 0.36, L * 1.02, H * 0.05, 3); m.Number("box", "#block", 0.46, 1, 2, true); break;
                case "shark":
                    p = m.Put("shape", "box", "around", z, H * 0.12, L + 0.6, H * 0.52, 1); p = m.Put("sticker", "jaws", "left", b.Hi[2] - L * 0.10, H * 0.30, L * 0.27, L * 0.105, 3); p.A = Colors.White; p.B = Ui.Rgb(0xC01824); p = m.Put("sticker", "jaws", "front", 0, H * 0.24, W * 0.84, H * 0.24, 3); p.A = Colors.White; p.B = Ui.Rgb(0xC01824); p = m.Put("sticker", "eyes", "top", 0, F - 0.02, W * 0.66, W * 0.30, 3); p.Turn = 180; p.A = Colors.White; p.B = Ui.Rgb(c[2]); for (int i = 0; i < 3; i++) { p = m.Put("stripe", "blade", "left", F - 0.62 - 0.085 * i, H * 0.47, H * 0.24, 0.05, 3); p.Turn = 98; } break;
                case "halftone":
                    p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.04, H * 0.5, L * 0.34, H * 1.6, 1); p = m.Put("stripe", "dots", "left", b.Lo[2] + L * 0.43, H * 0.46, L * 0.46, H * 0.98, 1); p.Flip = true; p = m.Put("stripe", "dots", "top", 0, b.Lo[2] + L * 0.43, L * 0.46, W * 1.02, 1); p.Turn = -90; p = m.Put("stripe", "one", "left", z + L * 0.02, H * 0.21, L, 0.05, 2); m.Number("none", "#line", 0.46, 2, 0, false); break;
                case "shards": p = m.Put("pattern", "shards", "left", z - L * 0.06, H * 0.45, L * 0.94, H * 0.92, 1); p.Flip = false; p = m.Put("pattern", "shards", "top", 0, z - L * 0.05, L * 0.94, W, 1); p.Turn = -90; p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.02, H * 0.5, L * 0.10, H * 1.6, 1); m.Number("slant", "#block", 0.40, 3, 0, false); break;
                case "twotone": p = m.Put("shape", "box", "around", z, H * 0.16, L + 0.6, H * 0.56, 1); p = m.Put("stripe", "one", "left", z, H * 0.445, L * 1.02, 0.022, 2); p = m.Put("stripe", "one", "left", z, H * 0.48, L * 1.02, 0.010, 2); m.Number("disc", "#loop", 0.40, 1, 0, false); break;
                case "checker": p = m.Put("pattern", "checks", "left", b.Lo[2] + L * 0.27, H * 0.46, L * 0.56, H * 0.92, 1); p.B = Ui.Rgb(c[2]); p.Flip = true; p = m.Put("pattern", "checks", "top", 0, b.Lo[2] + L * 0.27, L * 0.56, W, 1); p.B = Ui.Rgb(c[2]); p.Turn = -90; m.Number("disc", "#block", 0.44, 1, 0, true); break;
                case "neon":
                    p = m.Put("pattern", "circuit", "left", z - L * 0.08, H * 0.42, L * 0.92, H * 0.58, 1); p.B = Ui.Rgb(c[2]); p.Flip = true; p = m.Put("shape", "box", "around", b.Lo[2] + L * 0.06, H * 0.5, L * 0.5, H * 1.6, 2); p.Fade = "along"; p.B = Color.FromArgb(0, 255, 255, 255); p.Flip = true; m.L.Remove(p); m.L.Insert(0, p); m.Over("rails", W * 0.20, 1, 0); m.Number("hexagon", "#slim", 0.44, 1, 0, false); break;
                case "tartan": p = m.Put("pattern", "tartan", "top", 0, z - L * 0.02, W * 1.84, W * 1.02, 1); p.Turn = 90; p.B = Ui.Rgb(c[2]); p = m.Put("pattern", "tartan", "left", z, H * 0.40 - L * 0.295, L * 1.06, L * 0.59, 1); p.B = Ui.Rgb(c[2]); p = m.Put("stripe", "one", "left", z, H * 0.405, L * 1.02, 0.018, 2); m.Number("shield", "Georgia", 0.42, 1, 0, false); break;
                case "drift": p = m.Put("shape", "splash", "left", F - L * 0.30, H * 0.40, L * 0.42, H * 0.86, 1); p = m.Put("pattern", "splatter", "left", z - L * 0.05, H * 0.45, L, H * 0.9, 1); p.B = Ui.Rgb(c[2]); p.Flip = true; p = m.Put("shape", "brush", "top", 0.08, F - 0.18, L * 0.32, W * 0.5, 1); p.Turn = 72; p = m.Put("sticker", "cat", "left", R + 0.03, H * 0.66, 0.30, 0.30, 1); p.A = Ui.Rgb(0x16181D); p.B = Ui.Rgb(c[1]); p.Edge = 0.05; p.Line = Colors.White; m.Number("none", "#cut", 0.40, 2, 0, false); L1(m).Edge = 0.06; L1(m).Line = Ui.Rgb(c[3]); break;
                default: p = m.Put("pattern", "camo", "left", z, H * 0.5, L * 1.05, H * 1.05, 1); p.B = Ui.Rgb(c[2]); p.A = PaintMix(c[1], c[0], 0.25); p = m.Put("pattern", "camo", "top", 0, z, L * 1.05, W * 1.1, 1); p.Turn = 90; p.B = Ui.Rgb(c[2]); p.A = PaintMix(c[1], c[0], 0.25); m.Number("none", "#stencil", 0.46, 3, 0, true); break;
            }
            return m.L;
        }
        static PaintLayer L1(Maker m) { return m.L[m.L.Count - 1]; }
        static Color PaintMix(int a, int b, double k) { Color x = Ui.Rgb(a), y = Ui.Rgb(b); return Color.FromRgb((byte)(x.R + (y.R - x.R) * k), (byte)(x.G + (y.G - x.G) * k), (byte)(x.B + (y.B - x.B) * k)); }
    }
}
