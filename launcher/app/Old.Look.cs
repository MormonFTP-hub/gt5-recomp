// Controls of the windows not made new yet.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Diagnostics.Eventing.Reader;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace Gt5Launcher
{
    static class Look
    {
        public static readonly Color Bg = Color.FromArgb(14, 16, 22);
        public static readonly Color Panel = Color.FromArgb(24, 27, 36);
        public static readonly Color Nav = Color.FromArgb(19, 21, 29);
        public static readonly Color NavHot = Color.FromArgb(34, 38, 50);
        public static readonly Color Text = Color.FromArgb(232, 234, 240);
        public static readonly Color Dim = Color.FromArgb(150, 156, 172);
        public static readonly Color Grey = Color.FromArgb(100, 106, 120);   // a greyed row
        public static readonly Color Accent = Color.FromArgb(214, 32, 40);
        public static readonly Color AccentHot = Color.FromArgb(236, 56, 62);
        public static readonly Color Blue = Color.FromArgb(64, 140, 230);
        public static readonly Color Line = Color.FromArgb(44, 48, 62);
        // Segoe UI has no Chinese: Windows then mixes fonts character by character, in different weights. In Chinese
        // the whole launcher uses Microsoft YaHei UI (every Windows since 8 has it), as the update window already did.
        public static Font F(float size, FontStyle st) { return new Font(T.Zh ? "Microsoft YaHei UI" : "Segoe UI", size, st, GraphicsUnit.Point); }
    }

    class FlatButton : Button
    {
        public Color Normal, Hot;
        public FlatButton(string text, Color normal, Color hot)
        {
            Text = text; Normal = normal; Hot = hot; BackColor = normal; ForeColor = Look.Text;
            FlatStyle = FlatStyle.Flat; FlatAppearance.BorderSize = 0; Cursor = Cursors.Hand;
            FlatAppearance.MouseOverBackColor = hot; FlatAppearance.MouseDownBackColor = hot;
            Font = Look.F(10f, FontStyle.Regular); UseVisualStyleBackColor = false;
        }
        // Greyed, Windows writes the text almost black: unreadable on this background.
        protected override void OnPaint(PaintEventArgs e)
        {
            if (Enabled) { base.OnPaint(e); return; }
            e.Graphics.Clear(BackColor == Look.Bg ? Look.Bg : Look.Panel);
            var r = new Rectangle(Padding.Left, 0, Width - Padding.Horizontal, Height);
            TextRenderer.DrawText(e.Graphics, Text, Font, r, Look.Grey, TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis |
                                  (TextAlign == ContentAlignment.MiddleLeft ? TextFormatFlags.Left : TextFormatFlags.HorizontalCenter));
        }
    }

    // A tick box whose text stays readable greyed (Windows writes it almost black on this background).
    class DarkCheck : CheckBox
    {
        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if (Enabled || Text == "") return;
            var r = new Rectangle(17, 0, Width - 17, Height);
            using (var b = new SolidBrush(BackColor)) e.Graphics.FillRectangle(b, r);
            TextRenderer.DrawText(e.Graphics, Text, Font, r, Look.Grey, TextFormatFlags.VerticalCenter | TextFormatFlags.WordBreak);
        }
    }

    // The same for a label and a round tick on the Online parties page, which is greyed as a whole.
    class DarkLabel : Label
    {
        protected override void OnPaint(PaintEventArgs e)
        {
            if (Enabled) { base.OnPaint(e); return; }
            var f = TextFormatFlags.WordBreak | (TextAlign == ContentAlignment.MiddleLeft ? TextFormatFlags.VerticalCenter : TextFormatFlags.Top);
            TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle, Look.Grey, f);
        }
    }

    class DarkRadio : RadioButton
    {
        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            if (Enabled || Text == "") return;
            var r = new Rectangle(17, 0, Width - 17, Height);
            using (var b = new SolidBrush(BackColor)) e.Graphics.FillRectangle(b, r);
            TextRenderer.DrawText(e.Graphics, Text, Font, r, Look.Grey, TextFormatFlags.VerticalCenter);
        }
    }

    // ---- Settings: environment variables for play.bat ------------------------------------------------
    class Choice
    {
        public string Value, Label;
        // The add-on this choice needs (a DLSS mode needs NVIDIA DLSS): without it the choice is greyed and can't be picked.
        public Addon Needs;
        public Choice(string v, string l) { Value = v; Label = l; }
        public bool Off { get { return Needs != null && !Needs.Present(); } }
        public override string ToString() { return Label; }
    }


    static class OldParts
    {
        // A list or a number box at (x, y) showing cur; changed(the new value) when the player picks another.
        public static Control Make(ModValue v, int x, int y, string cur, Action<string> changed)
        {
            if (v.Allowed.Count > 0)
            {
                var cb = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Look.Panel, ForeColor = Look.Text,
                                        Location = new Point(x, y), Width = 240, DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 };
                cb.DrawItem += DrawDarkItem;
                foreach (var a in v.Allowed) cb.Items.Add(a[0]);
                int i = v.Index(cur);
                cb.SelectedIndex = i >= 0 ? i : Math.Max(0, v.Index(v.Default));
                cb.SelectedIndexChanged += delegate { if (cb.SelectedIndex >= 0) changed(v.Allowed[cb.SelectedIndex][0]); };
                return cb;
            }
            decimal lo, hi, now;
            if (!decimal.TryParse(v.Min, NumberStyles.Float, CultureInfo.InvariantCulture, out lo)) lo = -100000m;
            if (!decimal.TryParse(v.Max, NumberStyles.Float, CultureInfo.InvariantCulture, out hi)) hi = 100000m;
            if (hi < lo) hi = lo;
            if (!decimal.TryParse(cur, NumberStyles.Float, CultureInfo.InvariantCulture, out now)) now = lo;
            var n = new NumericUpDown { Minimum = lo, Maximum = hi, DecimalPlaces = 3, Increment = hi - lo > 20m ? 1m : 0.05m,
                                        BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                        Location = new Point(x, y), Width = 110, TextAlign = HorizontalAlignment.Right };
            n.Value = Math.Max(lo, Math.Min(hi, now));
            n.ValueChanged += delegate { changed(n.Value.ToString("0.###", CultureInfo.InvariantCulture)); };
            return n;
        }

        internal static void DrawDarkItem(object sender, DrawItemEventArgs e)
        {
            var cb = (ComboBox)sender;
            bool hot = (e.State & DrawItemState.Selected) != 0 && (e.State & DrawItemState.ComboBoxEdit) == 0;
            var ch = e.Index >= 0 ? cb.Items[e.Index] as Choice : null;
            bool off = (ch != null && ch.Off) || !cb.Enabled;
            // The highlighted choice in blue, as in the game's menu (red is kept for a real failure).
            using (var b = new SolidBrush(hot ? (off ? Look.NavHot : Look.Blue) : Look.Panel)) e.Graphics.FillRectangle(b, e.Bounds);
            if (e.Index >= 0)
                TextRenderer.DrawText(e.Graphics, cb.Items[e.Index].ToString(), cb.Font, new Rectangle(e.Bounds.X + 6, e.Bounds.Y, e.Bounds.Width - 6, e.Bounds.Height),
                                      off ? Color.FromArgb(98, 103, 118) : Look.Text, TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.EndEllipsis);
        }
        [DllImport("uxtheme.dll", CharSet = CharSet.Unicode)] static extern int SetWindowTheme(IntPtr h, string app, string id);
        internal static void DarkScroll(Control c) { c.HandleCreated += delegate { try { SetWindowTheme(c.Handle, "DarkMode_Explorer", null); } catch { } }; }
    }
}
