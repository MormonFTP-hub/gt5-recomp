// GT5 Course Maker: colours, fonts, the dark menu renderer and small drawing helpers.
// The colours are the launcher's, so the two windows look like one program.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace Gt5CourseMaker
{
    static class Look
    {
        public static readonly Color Bg = Color.FromArgb(14, 16, 22);
        public static readonly Color Panel = Color.FromArgb(24, 27, 36);
        public static readonly Color PanelHi = Color.FromArgb(31, 35, 46);
        public static readonly Color Field = Color.FromArgb(18, 20, 27);
        public static readonly Color Nav = Color.FromArgb(19, 21, 29);
        public static readonly Color Hot = Color.FromArgb(34, 38, 50);
        public static readonly Color Text = Color.FromArgb(232, 234, 240);
        public static readonly Color Dim = Color.FromArgb(150, 156, 172);
        public static readonly Color Faint = Color.FromArgb(98, 103, 118);
        public static readonly Color Accent = Color.FromArgb(214, 32, 40);
        public static readonly Color AccentHot = Color.FromArgb(236, 56, 62);
        public static readonly Color Blue = Color.FromArgb(64, 140, 230);
        public static readonly Color BlueHot = Color.FromArgb(90, 160, 240);
        public static readonly Color Line = Color.FromArgb(44, 48, 62);
        public static readonly Color Amber = Color.FromArgb(240, 190, 90);
        public static readonly Color Green = Color.FromArgb(61, 220, 151);
        public static readonly Color Canvas = Color.FromArgb(17, 19, 25);

        // One colour per section, in order (they repeat after twelve).
        public static readonly Color[] Sections =
        {
            Color.FromArgb(77, 163, 255), Color.FromArgb(255, 176, 59), Color.FromArgb(72, 214, 160),
            Color.FromArgb(232, 110, 200), Color.FromArgb(160, 130, 255), Color.FromArgb(255, 120, 96),
            Color.FromArgb(90, 210, 230), Color.FromArgb(210, 220, 90), Color.FromArgb(255, 150, 170),
            Color.FromArgb(120, 200, 110), Color.FromArgb(190, 160, 120), Color.FromArgb(140, 170, 210)
        };
        public static Color Section(int i) { return Sections[((i % Sections.Length) + Sections.Length) % Sections.Length]; }

        static readonly Dictionary<string, Font> fonts = new Dictionary<string, Font>();
        public static Font F(float size) { return F(size, FontStyle.Regular); }
        public static Font F(float size, FontStyle st)
        {
            string k = size.ToString("0.0") + "/" + (int)st;
            Font f;
            if (!fonts.TryGetValue(k, out f)) { f = new Font("Segoe UI", size * Dpi.FontK, st, GraphicsUnit.Point); fonts[k] = f; }
            return f;
        }

        // Icons come from the Windows icon font (Windows 10 and 11 have it); without it the buttons show words.
        static Font iconFont;
        static bool iconChecked;
        public static Font Icons(float size)
        {
            if (!iconChecked)
            {
                iconChecked = true;
                foreach (string name in new[] { "Segoe Fluent Icons", "Segoe MDL2 Assets" })
                {
                    try
                    {
                        var f = new Font(name, 10f, FontStyle.Regular, GraphicsUnit.Point);
                        if (f.Name == name) { iconFont = f; break; }
                        f.Dispose();
                    }
                    catch { }
                }
            }
            if (iconFont == null) return null;
            string k = "icon/" + size.ToString("0.0");
            Font g;
            if (!fonts.TryGetValue(k, out g)) { g = new Font(iconFont.FontFamily, size * Dpi.FontK, FontStyle.Regular, GraphicsUnit.Point); fonts[k] = g; }
            return g;
        }

        public static Color Mix(Color a, Color b, double t)
        {
            t = Math.Max(0, Math.Min(1, t));
            return Color.FromArgb((int)(a.A + (b.A - a.A) * t), (int)(a.R + (b.R - a.R) * t), (int)(a.G + (b.G - a.G) * t), (int)(a.B + (b.B - a.B) * t));
        }

        public static GraphicsPath Round(RectangleF r, float radius)
        {
            var p = new GraphicsPath();
            float d = Math.Min(radius * 2, Math.Min(r.Width, r.Height));
            if (d <= 0.5f) { p.AddRectangle(r); return p; }
            p.AddArc(r.X, r.Y, d, d, 180, 90);
            p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }

        public static void FillRound(Graphics g, Color c, RectangleF r, float radius)
        {
            using (var p = Round(r, radius)) using (var b = new SolidBrush(c)) g.FillPath(b, p);
        }

        public static void DrawRound(Graphics g, Color c, RectangleF r, float radius, float width)
        {
            using (var p = Round(r, radius)) using (var pen = new Pen(c, width)) g.DrawPath(pen, p);
        }

        public static void Draw(Graphics g, string s, Font f, Rectangle r, Color c, TextFormatFlags flags)
        {
            TextRenderer.DrawText(g, s, f, r, c, flags | TextFormatFlags.NoPrefix | TextFormatFlags.NoPadding);
        }

        // A thin mark at the right edge of a list taller than its box: how far down it is scrolled, and that there is more.
        public static void ScrollMark(Graphics g, int w, int h, int content, int scroll)
        {
            if (content <= h || h <= 8) return;
            float bh = Math.Max(24f, h * (float)h / content), y = scroll / (float)(content - h) * (h - bh);
            var old = g.SmoothingMode; g.SmoothingMode = SmoothingMode.AntiAlias;
            FillRound(g, Color.FromArgb(90, 98, 118), new RectangleF(w - 6, y + 2, 4, bh - 4), 2);
            g.SmoothingMode = old;
        }

        // A small die (the "new seed" button): drawn, so it needs no font.
        public static void Die(Graphics g, RectangleF r, Color face, Color pip, int value)
        {
            var old = g.SmoothingMode; g.SmoothingMode = SmoothingMode.AntiAlias;
            FillRound(g, face, r, r.Width * 0.22f);
            float pr = r.Width * 0.085f, cx = r.X + r.Width / 2, cy = r.Y + r.Height / 2, o = r.Width * 0.25f;
            var spots = new List<PointF>();
            if (value % 2 == 1) spots.Add(new PointF(cx, cy));
            if (value >= 2) { spots.Add(new PointF(cx - o, cy - o)); spots.Add(new PointF(cx + o, cy + o)); }
            if (value >= 4) { spots.Add(new PointF(cx + o, cy - o)); spots.Add(new PointF(cx - o, cy + o)); }
            if (value >= 6) { spots.Add(new PointF(cx - o, cy)); spots.Add(new PointF(cx + o, cy)); }
            using (var b = new SolidBrush(pip)) foreach (var p in spots) g.FillEllipse(b, p.X - pr, p.Y - pr, pr * 2, pr * 2);
            g.SmoothingMode = old;
        }

        // The window's own icon: a little circuit, drawn here (no picture from the game).
        public static Icon AppIcon()
        {
            try
            {
                using (var bmp = new Bitmap(64, 64))
                {
                    using (var g = Graphics.FromImage(bmp))
                    {
                        g.SmoothingMode = SmoothingMode.AntiAlias; g.Clear(Color.Transparent);
                        FillRound(g, Color.FromArgb(30, 34, 46), new RectangleF(2, 2, 60, 60), 14);
                        var pts = new[] { new PointF(14, 40), new PointF(16, 20), new PointF(30, 14), new PointF(38, 26), new PointF(50, 18),
                                          new PointF(52, 42), new PointF(36, 50), new PointF(22, 50) };
                        using (var pen = new Pen(Color.FromArgb(120, 0, 0, 0), 11f) { LineJoin = LineJoin.Round }) g.DrawClosedCurve(pen, pts, 0.5f, FillMode.Alternate);
                        using (var pen = new Pen(Color.FromArgb(70, 76, 92), 8f) { LineJoin = LineJoin.Round }) g.DrawClosedCurve(pen, pts, 0.5f, FillMode.Alternate);
                        using (var pen = new Pen(Color.FromArgb(255, 220, 36), 2.6f) { LineJoin = LineJoin.Round }) g.DrawClosedCurve(pen, pts, 0.5f, FillMode.Alternate);
                        using (var b = new SolidBrush(Accent)) g.FillRectangle(b, 11, 30, 9, 3);
                    }
                    return Icon.FromHandle(bmp.GetHicon());
                }
            }
            catch { return null; }
        }

        // Dark scroll bars on a panel that scrolls (Windows 10 1809 and later; older ones keep the light ones).
        [DllImport("uxtheme.dll", CharSet = CharSet.Unicode)] static extern int SetWindowTheme(IntPtr h, string app, string idList);
        public static void DarkScroll(Control c)
        {
            c.HandleCreated += delegate { try { SetWindowTheme(c.Handle, "DarkMode_Explorer", null); } catch { } };
        }

        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        // A dark title bar (Windows 10 2004 and later; older ones keep theirs).
        public static void DarkTitle(Form f)
        {
            try { int on = 1; if (DwmSetWindowAttribute(f.Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(f.Handle, 19, ref on, 4); } catch { }
        }
    }

    // Screen scaling (125 %, 150 % ...). The program is DPI-aware (Program.Main), so Windows draws it sharp instead of
    // stretching a 100 % picture; the windows are laid out in 100 % pixels and grown by K once they are built (Grow),
    // and drawn controls scale their own sizes with S(). Fonts are in points, so Windows grows them by itself.
    static class Dpi
    {
        public static float K = 1f;       // screen pixels per 100 % pixel
        public static float FontK = 1f;   // only for --dpi (a scaling tried at 100 %): the fonts grow by hand too
        public static int S(int v) { return K == 1f ? v : (int)Math.Round(v * K); }
        public static float S(float v) { return v * K; }
        public static Size S(Size s) { return new Size(S(s.Width), S(s.Height)); }
        // A measured size (already in screen pixels) back in 100 % pixels, for layouts that Grow scales afterwards.
        public static int U(int v) { return K == 1f ? v : (int)Math.Ceiling(v / K); }

        public static void Init(int simulatePercent)
        {
            try { using (var g = Graphics.FromHwnd(IntPtr.Zero)) K = g.DpiX / 96f; } catch { K = 1f; }
            if (simulatePercent > 0 && Math.Abs(K - 1f) < 0.01f) { K = simulatePercent / 100f; FontK = K; }
            if (K < 1f) K = 1f;
        }

        // Grows a window or control laid out in 100 % pixels to the screen's scaling: once, after it is built.
        public static void Grow(Control c)
        {
            if (K == 1f || c == null) return;
            c.Scale(new SizeF(K, K));
            After(c);
        }
        static void After(Control c)
        {
            var sc = c as ScrollableControl;
            if (sc != null && sc.AutoScroll && sc.AutoScrollMinSize != Size.Empty) sc.AutoScrollMinSize = S(sc.AutoScrollMinSize);
            foreach (Control k in c.Controls) After(k);
            // Scale moves a control's children after its own resize has placed them: place them again.
            var r = c as IRelayout;
            if (r != null) r.Relayout();
        }
    }

    // A control that places its children itself when it is resized (with sizes already in screen pixels).
    interface IRelayout { void Relayout(); }

    // Menus, the toolbar and the status bar in the dark colours.
    class DarkColors : ProfessionalColorTable
    {
        public override Color MenuStripGradientBegin { get { return Look.Nav; } }
        public override Color MenuStripGradientEnd { get { return Look.Nav; } }
        public override Color ToolStripDropDownBackground { get { return Look.Panel; } }
        public override Color ImageMarginGradientBegin { get { return Look.Panel; } }
        public override Color ImageMarginGradientMiddle { get { return Look.Panel; } }
        public override Color ImageMarginGradientEnd { get { return Look.Panel; } }
        public override Color MenuBorder { get { return Look.Line; } }
        public override Color MenuItemBorder { get { return Look.Hot; } }
        public override Color MenuItemSelected { get { return Look.Hot; } }
        public override Color MenuItemSelectedGradientBegin { get { return Look.Hot; } }
        public override Color MenuItemSelectedGradientEnd { get { return Look.Hot; } }
        public override Color MenuItemPressedGradientBegin { get { return Look.Panel; } }
        public override Color MenuItemPressedGradientMiddle { get { return Look.Panel; } }
        public override Color MenuItemPressedGradientEnd { get { return Look.Panel; } }
        public override Color SeparatorDark { get { return Look.Line; } }
        public override Color SeparatorLight { get { return Look.Line; } }
        public override Color ToolStripGradientBegin { get { return Look.Nav; } }
        public override Color ToolStripGradientMiddle { get { return Look.Nav; } }
        public override Color ToolStripGradientEnd { get { return Look.Nav; } }
        public override Color ToolStripBorder { get { return Look.Nav; } }
        public override Color StatusStripGradientBegin { get { return Look.Nav; } }
        public override Color StatusStripGradientEnd { get { return Look.Nav; } }
        public override Color ButtonSelectedBorder { get { return Look.Hot; } }
        public override Color ButtonSelectedHighlight { get { return Look.Hot; } }
        public override Color ButtonSelectedGradientBegin { get { return Look.Hot; } }
        public override Color ButtonSelectedGradientMiddle { get { return Look.Hot; } }
        public override Color ButtonSelectedGradientEnd { get { return Look.Hot; } }
        public override Color ButtonPressedGradientBegin { get { return Look.Line; } }
        public override Color ButtonPressedGradientMiddle { get { return Look.Line; } }
        public override Color ButtonPressedGradientEnd { get { return Look.Line; } }
        public override Color ButtonCheckedGradientBegin { get { return Look.Line; } }
        public override Color ButtonCheckedGradientMiddle { get { return Look.Line; } }
        public override Color ButtonCheckedGradientEnd { get { return Look.Line; } }
        public override Color CheckBackground { get { return Look.Line; } }
        public override Color CheckSelectedBackground { get { return Look.Hot; } }
        public override Color CheckPressedBackground { get { return Look.Hot; } }
        public override Color GripDark { get { return Look.Nav; } }
        public override Color GripLight { get { return Look.Nav; } }
    }

    class DarkRenderer : ToolStripProfessionalRenderer
    {
        public DarkRenderer() : base(new DarkColors()) { RoundedEdges = false; }

        protected override void OnRenderItemText(ToolStripItemTextRenderEventArgs e)
        {
            e.TextColor = e.Item.Enabled ? (e.Item.Selected || e.Item.Pressed ? Color.White : Look.Text) : Look.Faint;
            if (e.Item is ToolStripStatusLabel) e.TextFormat |= TextFormatFlags.EndEllipsis;
            base.OnRenderItemText(e);
        }

        protected override void OnRenderArrow(ToolStripArrowRenderEventArgs e)
        {
            e.ArrowColor = e.Item.Enabled ? Look.Dim : Look.Faint;
            base.OnRenderArrow(e);
        }

        protected override void OnRenderItemCheck(ToolStripItemImageRenderEventArgs e)
        {
            var g = e.Graphics; var r = e.ImageRectangle;
            r.Inflate(-1, -1);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var pen = new Pen(Look.BlueHot, 2f))
                g.DrawLines(pen, new[] { new PointF(r.X + r.Width * 0.18f, r.Y + r.Height * 0.52f), new PointF(r.X + r.Width * 0.42f, r.Y + r.Height * 0.76f),
                                         new PointF(r.X + r.Width * 0.84f, r.Y + r.Height * 0.26f) });
        }

        protected override void OnRenderSeparator(ToolStripSeparatorRenderEventArgs e)
        {
            var r = e.Item.ContentRectangle;
            using (var pen = new Pen(Look.Line))
            {
                if (e.Vertical) e.Graphics.DrawLine(pen, r.X + r.Width / 2, r.Y + 6, r.X + r.Width / 2, r.Bottom - 6);
                else e.Graphics.DrawLine(pen, r.X + 26, r.Y + r.Height / 2, r.Right - 4, r.Y + r.Height / 2);
            }
        }

        protected override void OnRenderToolStripBorder(ToolStripRenderEventArgs e)
        {
            if (e.ToolStrip is ToolStripDropDown) { using (var pen = new Pen(Look.Line)) e.Graphics.DrawRectangle(pen, 0, 0, e.ToolStrip.Width - 1, e.ToolStrip.Height - 1); }
        }

        protected override void OnRenderButtonBackground(ToolStripItemRenderEventArgs e)
        {
            var b = e.Item as ToolStripButton;
            if (b == null) { base.OnRenderButtonBackground(e); return; }
            if (!b.Enabled) return;
            Color c = b.Pressed ? Look.Line : b.Selected ? Look.Hot : b.Checked ? Look.Line : Color.Empty;
            if (c.IsEmpty) return;
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            Look.FillRound(e.Graphics, c, new RectangleF(1, 2, b.Width - 2, b.Height - 4), 5);
        }
    }

    // Toolbar pictures: a glyph from the icon font, or a drawn one where the font has nothing fitting.
    static class Glyphs
    {
        public const string New = "", Open = "", Save = "", Undo = "", Redo = "",
                            ZoomIn = "", ZoomOut = "", Fit = "", Add = "", Remove = "",
                            Up = "", Down = "", Copy = "", Game = "", Info = "",
                            Download = "", Upload = "", Picture = "", Warning = "", Check = "";
        public const string Globe = "", Edit = "", Close = "";

        public static Bitmap Make(string glyph, Color c, int size)
        {
            var bmp = new Bitmap(size, size);
            bmp.SetResolution(96, 96);   // size is in screen pixels (Dpi.S): the glyph fills the same share of it at any scaling
            using (var g = Graphics.FromImage(bmp))
            {
                g.Clear(Color.Transparent);
                g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.AntiAliasGridFit;
                var f = Look.Icons(size * 0.62f / Dpi.FontK);
                if (f != null)
                    using (var b = new SolidBrush(c))
                    using (var sf = new StringFormat { Alignment = StringAlignment.Center, LineAlignment = StringAlignment.Center })
                        g.DrawString(glyph, f, b, new RectangleF(0, 1, size, size), sf);
            }
            return bmp;
        }

        public static Bitmap MakeDie(Color c, int size)
        {
            var bmp = new Bitmap(size, size);
            using (var g = Graphics.FromImage(bmp))
            {
                g.Clear(Color.Transparent);
                Look.Die(g, new RectangleF(size * 0.14f, size * 0.14f, size * 0.72f, size * 0.72f), c, Look.Nav, 5);
            }
            return bmp;
        }
    }
}
