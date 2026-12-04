// GT5 Course Maker: the controls, drawn in the dark colours (Windows' own ones stay light in places).
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.Windows.Forms;

namespace Gt5CourseMaker
{
    class FlatButton : Button
    {
        public Color Normal, HotColor;
        public string Glyph;
        public FlatButton(string text, Color normal, Color hot)
        {
            Text = text; Normal = normal; HotColor = hot; BackColor = normal; ForeColor = Look.Text;
            FlatStyle = FlatStyle.Flat; FlatAppearance.BorderSize = 0; Cursor = Cursors.Hand;
            FlatAppearance.MouseOverBackColor = hot; FlatAppearance.MouseDownBackColor = hot;
            Font = Look.F(9.5f); UseVisualStyleBackColor = false;
        }
        // A square button with only a glyph (and a tooltip): add, remove, move.
        public static FlatButton Icon(string glyph, string fallback, ToolTip tip, string tipText)
        {
            var f = Look.Icons(10f);
            var b = new FlatButton(f != null ? glyph : fallback, Look.PanelHi, Look.Hot) { Size = new Size(32, 28), Glyph = glyph };
            if (f != null) b.Font = f;
            if (tip != null) tip.SetToolTip(b, tipText);
            return b;
        }
        protected override void OnEnabledChanged(EventArgs e)
        {
            base.OnEnabledChanged(e);
            ForeColor = Enabled ? Look.Text : Look.Faint;
            BackColor = Enabled ? Normal : Look.Mix(Normal, Look.Panel, 0.6);
        }
        protected override bool ShowFocusCues { get { return false; } }
    }

    // A section heading: small capitals with a thin line after it.
    class Heading : Control
    {
        public string Extra = "";
        public Heading(string text) { Text = text; Height = 24; SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true); }
        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            var f = Look.F(8f, FontStyle.Bold);
            string t = Text.ToUpperInvariant();
            var sz = TextRenderer.MeasureText(e.Graphics, t, f, Size, TextFormatFlags.NoPadding);
            Look.Draw(e.Graphics, t, f, new Rectangle(0, 0, Width, Height), Look.Dim, TextFormatFlags.VerticalCenter | TextFormatFlags.Left);
            int x = sz.Width + 8;
            if (Extra != "")
            {
                var ex = TextRenderer.MeasureText(e.Graphics, Extra, Look.F(8.5f), Size, TextFormatFlags.NoPadding);
                Look.Draw(e.Graphics, Extra, Look.F(8.5f), new Rectangle(0, 0, Width, Height), Look.Faint, TextFormatFlags.VerticalCenter | TextFormatFlags.Right);
                using (var pen = new Pen(Look.Line)) e.Graphics.DrawLine(pen, x, Height / 2, Width - ex.Width - 8, Height / 2);
            }
            else using (var pen = new Pen(Look.Line)) e.Graphics.DrawLine(pen, x, Height / 2, Width, Height / 2);
        }
    }

    // A dimmed label for a field, left of it or above it.
    class Caption : Label
    {
        public Caption(string text) { Text = text; ForeColor = Look.Dim; AutoSize = false; Font = Look.F(9f); TextAlign = ContentAlignment.MiddleLeft; }
    }

    // A slider: drawn track, filled part and a round handle. Keyboard: arrows, Page Up/Down, Home/End.
    class ValueSlider : Control
    {
        double min, max = 1, val, step = 0.01;
        bool drag, hot;
        public Color Accent = Look.Blue;
        public event EventHandler ValueChanged, DragStart, DragEnd;
        public bool UserChange;   // the change came from the mouse or the keyboard

        public ValueSlider()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Height = 22; TabStop = true; Cursor = Cursors.Hand;
        }
        public double Minimum { get { return min; } set { min = value; Invalidate(); } }
        public double Maximum { get { return max; } set { max = value; Invalidate(); } }
        public double Step { get { return step; } set { step = value; } }
        public double Value
        {
            get { return val; }
            set { SetValue(value, false); }
        }
        void SetValue(double v, bool user)
        {
            v = Math.Max(min, Math.Min(max, v));
            if (step > 0) v = Math.Round((v - min) / step) * step + min;
            v = Math.Max(min, Math.Min(max, v));
            if (Math.Abs(v - val) < 1e-12) return;
            val = v; Invalidate();
            UserChange = user;
            if (ValueChanged != null) ValueChanged(this, EventArgs.Empty);
            UserChange = false;
        }
        float Pad { get { return Dpi.S(9f); } }
        float XOf(double v) { return Pad + (float)((v - min) / Math.Max(1e-12, max - min)) * (Width - 2 * Pad); }
        double VOf(float x) { return min + (x - Pad) / Math.Max(1f, Width - 2 * Pad) * (max - min); }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            float cy = Height / 2f, x = XOf(val);
            float t2 = Dpi.S(2f), t4 = Dpi.S(4f), f3 = Dpi.S(3f), w1 = Dpi.S(1f);
            Look.FillRound(g, Look.Line, new RectangleF(Pad, cy - t2, Width - 2 * Pad, t4), t2);
            Color fill = Enabled ? Accent : Look.Faint;
            Look.FillRound(g, fill, new RectangleF(Pad, cy - t2, Math.Max(0, x - Pad), t4), t2);
            float r = Dpi.S((drag || hot || Focused) ? 7.5f : 6.5f);
            if (Focused) using (var b = new SolidBrush(Color.FromArgb(60, fill))) g.FillEllipse(b, x - r - f3, cy - r - f3, (r + f3) * 2, (r + f3) * 2);
            using (var b = new SolidBrush(Enabled ? Color.FromArgb(240, 242, 248) : Look.Dim)) g.FillEllipse(b, x - r, cy - r, r * 2, r * 2);
            using (var pen = new Pen(fill, Dpi.S(2f))) g.DrawEllipse(pen, x - r + w1, cy - r + w1, r * 2 - 2 * w1, r * 2 - 2 * w1);
        }
        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e);
            if (e.Button != MouseButtons.Left) return;
            Focus(); drag = true; Capture = true;
            if (DragStart != null) DragStart(this, EventArgs.Empty);
            SetValue(VOf(e.X), true);
        }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            if (drag) SetValue(VOf(e.X), true);
        }
        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (!drag) return;
            drag = false; Capture = false; Invalidate();
            if (DragEnd != null) DragEnd(this, EventArgs.Empty);
        }
        protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot = true; Invalidate(); }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = false; Invalidate(); }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override bool IsInputKey(Keys k)
        {
            switch (k & Keys.KeyCode) { case Keys.Left: case Keys.Right: case Keys.Up: case Keys.Down: return true; }
            return base.IsInputKey(k);
        }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            double big = (max - min) / 10;
            double st = step > 0 ? step : (max - min) / 100;
            switch (e.KeyCode)
            {
                case Keys.Left: case Keys.Down: SetValue(val - st, true); e.Handled = true; break;
                case Keys.Right: case Keys.Up: SetValue(val + st, true); e.Handled = true; break;
                case Keys.PageDown: SetValue(val - big, true); e.Handled = true; break;
                case Keys.PageUp: SetValue(val + big, true); e.Handled = true; break;
                case Keys.Home: SetValue(min, true); e.Handled = true; break;
                case Keys.End: SetValue(max, true); e.Handled = true; break;
            }
        }
    }

    // A number field: a borderless text box in a drawn frame, with its unit on the right. Up/Down step it,
    // Enter or leaving the field takes the typed number (kept inside the limits).
    class NumBox : Control
    {
        readonly TextBox box;
        double val, min, max = 100, inc = 1;
        int decimals;
        string unit = "";
        bool focus;
        public event EventHandler ValueChanged;
        public bool UserChange;

        public NumBox()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            box = new TextBox { BorderStyle = BorderStyle.None, BackColor = Look.Field, ForeColor = Look.Text, Font = Look.F(9.5f), TextAlign = HorizontalAlignment.Right };
            Controls.Add(box);
            Size = new Size(74, 26);
            box.GotFocus += delegate { focus = true; Invalidate(); box.SelectAll(); };
            box.LostFocus += delegate { focus = false; Commit(); Invalidate(); };
            box.KeyDown += OnBoxKey;
            box.MouseWheel += delegate(object s, MouseEventArgs e) { if (box.Focused) { Commit(); Set(val + Math.Sign(e.Delta) * inc, true); box.SelectAll(); } };
            Refill();
        }
        public double Minimum { get { return min; } set { min = value; } }
        public double Maximum { get { return max; } set { max = value; } }
        public double Increment { get { return inc; } set { inc = value; } }
        public int Decimals { get { return decimals; } set { decimals = value; Refill(); } }
        public string Unit { get { return unit; } set { unit = value ?? ""; Layout2(); Invalidate(); } }
        public double Value { get { return val; } set { Set(value, false); } }
        public string Placeholder = null;    // shown instead of the number (e.g. "mixed")

        void Set(double v, bool user)
        {
            v = Math.Max(min, Math.Min(max, Math.Round(v, decimals)));
            bool changed = Math.Abs(v - val) > 1e-9;
            val = v;
            if (user) Placeholder = null;
            Refill();
            if (changed || user)
            {
                UserChange = user;
                if (changed && ValueChanged != null) ValueChanged(this, EventArgs.Empty);
                UserChange = false;
            }
        }
        public void ShowText() { Refill(); }
        void Refill()
        {
            if (box.Focused) return;
            box.Text = Placeholder ?? val.ToString("F" + decimals, CultureInfo.CurrentCulture);
        }
        void Commit()
        {
            double v;
            string t = box.Text.Trim();
            if (Placeholder != null && t == Placeholder) return;
            if (double.TryParse(t, NumberStyles.Float, CultureInfo.CurrentCulture, out v) ||
                double.TryParse(t, NumberStyles.Float, CultureInfo.InvariantCulture, out v))
                Set(v, true);
            else box.Text = val.ToString("F" + decimals, CultureInfo.CurrentCulture);
        }
        void OnBoxKey(object s, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Enter) { Commit(); box.SelectAll(); e.SuppressKeyPress = true; }
            else if (e.KeyCode == Keys.Up) { Commit(); Set(val + inc, true); box.Text = val.ToString("F" + decimals, CultureInfo.CurrentCulture); box.SelectAll(); e.Handled = true; }
            else if (e.KeyCode == Keys.Down) { Commit(); Set(val - inc, true); box.Text = val.ToString("F" + decimals, CultureInfo.CurrentCulture); box.SelectAll(); e.Handled = true; }
            else if (e.KeyCode == Keys.Escape) { box.Text = val.ToString("F" + decimals, CultureInfo.CurrentCulture); box.SelectAll(); e.SuppressKeyPress = true; }
        }
        void Layout2()
        {
            int uw = unit == "" ? 0 : TextRenderer.MeasureText(unit, Look.F(8.5f)).Width + 2;
            box.Location = new Point(Dpi.S(6), (Height - box.PreferredHeight) / 2 + 1);
            box.Width = Math.Max(10, Width - Dpi.S(12) - uw);
        }
        protected override void OnResize(EventArgs e) { base.OnResize(e); Layout2(); }
        protected override bool ScaleChildren { get { return false; } }   // Dpi.Grow: the box is placed by Layout2, not scaled twice
        protected override void OnEnabledChanged(EventArgs e) { base.OnEnabledChanged(e); box.Enabled = Enabled; Invalidate(); }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            var r = new RectangleF(0.5f, 0.5f, Width - 1, Height - 1);
            Look.FillRound(g, Look.Field, r, 4);
            Look.DrawRound(g, focus ? Look.Blue : Look.Line, r, 4, 1f);
            if (unit != "")
            {
                int uw = TextRenderer.MeasureText(unit, Look.F(8.5f)).Width;
                Look.Draw(g, unit, Look.F(8.5f), new Rectangle(Width - uw - 6, 0, uw + 2, Height), Look.Faint, TextFormatFlags.VerticalCenter | TextFormatFlags.Left);
            }
        }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); box.Focus(); }
    }

    // A text field in the same frame.
    class TextField : Control
    {
        public readonly TextBox Box;
        bool focus;
        public TextField()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint | ControlStyles.ResizeRedraw, true);
            Box = new TextBox { BorderStyle = BorderStyle.None, BackColor = Look.Field, ForeColor = Look.Text, Font = Look.F(9.5f) };
            Controls.Add(Box);
            Size = new Size(200, 28);
            Box.GotFocus += delegate { focus = true; Invalidate(); };
            Box.LostFocus += delegate { focus = false; Invalidate(); };
        }
        protected override bool ScaleChildren { get { return false; } }   // Dpi.Grow: the box is placed in OnResize, not scaled twice
        protected override void OnResize(EventArgs e)
        {
            base.OnResize(e);
            Box.Location = new Point(Dpi.S(8), (Height - Box.PreferredHeight) / 2 + 1); Box.Width = Width - Dpi.S(16);
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            var r = new RectangleF(0.5f, 0.5f, Width - 1, Height - 1);
            Look.FillRound(g, Look.Field, r, 4);
            Look.DrawRound(g, focus ? Look.Blue : Look.Line, r, 4, 1f);
        }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); Box.Focus(); }
    }

    // Two or three choices side by side (Circuit | Point to point).
    class Segmented : Control
    {
        public string[] Options = new string[0];
        int sel, hot = -1;
        public event EventHandler SelectedChanged;
        public bool UserChange;
        public Segmented()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Height = 30; TabStop = true; Cursor = Cursors.Hand;
        }
        public int Selected { get { return sel; } set { Pick(value, false); } }
        void Pick(int i, bool user)
        {
            i = Math.Max(0, Math.Min(Options.Length - 1, i));
            if (i == sel) return;
            sel = i; Invalidate();
            UserChange = user;
            if (SelectedChanged != null) SelectedChanged(this, EventArgs.Empty);
            UserChange = false;
        }
        RectangleF Cell(int i) { float w = (Width - 1f) / Math.Max(1, Options.Length); return new RectangleF(i * w + 0.5f, 0.5f, w, Height - 1); }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            Look.FillRound(g, Look.Field, new RectangleF(0.5f, 0.5f, Width - 1, Height - 1), 5);
            Look.DrawRound(g, Focused ? Look.Blue : Look.Line, new RectangleF(0.5f, 0.5f, Width - 1, Height - 1), 5, 1f);
            for (int i = 0; i < Options.Length; i++)
            {
                var r = Cell(i);
                if (i == sel) Look.FillRound(g, Look.Blue, RectangleF.Inflate(r, -Dpi.S(3f), -Dpi.S(3f)), Dpi.S(4f));
                else if (i == hot) Look.FillRound(g, Look.Hot, RectangleF.Inflate(r, -Dpi.S(3f), -Dpi.S(3f)), Dpi.S(4f));
                Look.Draw(g, Options[i], Look.F(9f, i == sel ? FontStyle.Bold : FontStyle.Regular), Rectangle.Round(r),
                          i == sel ? Color.White : Look.Text, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
            }
        }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            base.OnMouseMove(e);
            int h = -1;
            for (int i = 0; i < Options.Length; i++) if (Cell(i).Contains(e.Location)) h = i;
            if (h != hot) { hot = h; Invalidate(); }
        }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = -1; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e)
        {
            base.OnMouseDown(e); Focus();
            for (int i = 0; i < Options.Length; i++) if (Cell(i).Contains(e.Location)) Pick(i, true);
        }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override bool IsInputKey(Keys k) { var c = k & Keys.KeyCode; return c == Keys.Left || c == Keys.Right || base.IsInputKey(k); }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (e.KeyCode == Keys.Left) { Pick(sel - 1, true); e.Handled = true; }
            if (e.KeyCode == Keys.Right) { Pick(sel + 1, true); e.Handled = true; }
        }
    }

    // A drop-down choice: a drawn box that opens a dark menu of the choices.
    class ChoiceBox : Control
    {
        public List<string> Items = new List<string>();
        public List<Color> Swatches;      // an optional colour dot per item
        int sel;
        bool hot;
        public event EventHandler SelectedChanged;
        public bool UserChange;
        public ChoiceBox()
        {
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Height = 28; TabStop = true; Cursor = Cursors.Hand;
        }
        public int Selected { get { return sel; } set { Pick(value, false); } }
        void Pick(int i, bool user)
        {
            if (Items.Count == 0) return;
            i = Math.Max(0, Math.Min(Items.Count - 1, i));
            if (i == sel) { Invalidate(); return; }
            sel = i; Invalidate();
            UserChange = user;
            if (SelectedChanged != null) SelectedChanged(this, EventArgs.Empty);
            UserChange = false;
        }
        public void Open()
        {
            var m = new ContextMenuStrip { Renderer = new DarkRenderer(), ShowImageMargin = Swatches != null, ShowCheckMargin = Swatches == null, Font = Look.F(9.5f), ImageScalingSize = Dpi.S(new Size(16, 16)) };
            for (int i = 0; i < Items.Count; i++)
            {
                int k = i;
                var it = new ToolStripMenuItem(Items[i]) { Checked = i == sel, AutoSize = false, Height = Dpi.S(26), Width = Math.Max(Width, Dpi.S(120)) };
                if (Swatches != null && i < Swatches.Count) it.Image = Dot(Swatches[i], i == sel);
                it.Click += delegate { Pick(k, true); };
                m.Items.Add(it);
            }
            m.Show(this, new Point(0, Height));
        }
        static Bitmap Dot(Color c, bool sel)
        {
            int z = Dpi.S(16);
            var b = new Bitmap(z, z);
            using (var g = Graphics.FromImage(b))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias; g.Clear(Color.Transparent);
                using (var br = new SolidBrush(c)) g.FillEllipse(br, Dpi.S(3f), Dpi.S(3f), Dpi.S(10f), Dpi.S(10f));
                if (sel) using (var pen = new Pen(Color.White, Dpi.S(1.5f))) g.DrawEllipse(pen, Dpi.S(2f), Dpi.S(2f), Dpi.S(12f), Dpi.S(12f));
            }
            return b;
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            var r = new RectangleF(0.5f, 0.5f, Width - 1, Height - 1);
            Look.FillRound(g, hot ? Look.PanelHi : Look.Field, r, 4);
            Look.DrawRound(g, Focused ? Look.Blue : Look.Line, r, 4, 1f);
            int x = Dpi.S(9);
            if (Swatches != null && sel < Swatches.Count)
            {
                using (var b = new SolidBrush(Swatches[sel])) g.FillEllipse(b, Dpi.S(9f), Height / 2f - Dpi.S(5f), Dpi.S(10f), Dpi.S(10f));
                x = Dpi.S(26);
            }
            string t = sel < Items.Count ? Items[sel] : "";
            Look.Draw(g, t, Look.F(9.5f), new Rectangle(x, 0, Width - x - Dpi.S(24), Height), Enabled ? Look.Text : Look.Faint, TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.EndEllipsis);
            float cx = Width - Dpi.S(14f), cy = Height / 2f, a4 = Dpi.S(4f), a2 = Dpi.S(2f);
            using (var pen = new Pen(Look.Dim, Dpi.S(1.6f)))
                g.DrawLines(pen, new[] { new PointF(cx - a4, cy - a2), new PointF(cx, cy + a2), new PointF(cx + a4, cy - a2) });
        }
        protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot = true; Invalidate(); }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = false; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); Focus(); if (e.Button == MouseButtons.Left) Open(); }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override bool IsInputKey(Keys k) { var c = k & Keys.KeyCode; return c == Keys.Up || c == Keys.Down || base.IsInputKey(k); }
        protected override void OnKeyDown(KeyEventArgs e)
        {
            base.OnKeyDown(e);
            if (e.KeyCode == Keys.Up) { Pick(sel - 1, true); e.Handled = true; }
            else if (e.KeyCode == Keys.Down) { Pick(sel + 1, true); e.Handled = true; }
            else if (e.KeyCode == Keys.Space || e.KeyCode == Keys.Enter || e.KeyCode == Keys.F4) { Open(); e.Handled = true; }
        }
    }

    // An on/off switch with its text.
    class Toggle : Control
    {
        bool on, hot;
        public event EventHandler CheckedChanged;
        public bool UserChange;
        public Toggle(string text)
        {
            Text = text;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint |
                     ControlStyles.ResizeRedraw | ControlStyles.Selectable, true);
            Height = 24; TabStop = true; Cursor = Cursors.Hand;
        }
        public bool Checked { get { return on; } set { if (on != value) { on = value; Invalidate(); if (CheckedChanged != null) CheckedChanged(this, EventArgs.Empty); } } }
        void Flip() { UserChange = true; Checked = !on; UserChange = false; }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.Clear(Parent != null ? Parent.BackColor : Look.Panel);
            g.SmoothingMode = SmoothingMode.AntiAlias;
            float h = Dpi.S(16f), w = Dpi.S(30f), y = (Height - h) / 2f, k3 = Dpi.S(3f), k2 = Dpi.S(2f);
            Look.FillRound(g, on ? Look.Blue : (hot ? Look.Hot : Look.Line), new RectangleF(1, y, w, h), h / 2);
            if (Focused) Look.DrawRound(g, Look.BlueHot, new RectangleF(0, y - 1, w + 2, h + 2), h / 2 + 1, 1f);
            float kx = on ? w - h + k3 : k3;
            using (var b = new SolidBrush(Color.FromArgb(240, 242, 248))) g.FillEllipse(b, kx, y + k2, h - 2 * k2, h - 2 * k2);
            Look.Draw(g, Text, Look.F(9f), new Rectangle((int)w + Dpi.S(10), 0, Width - (int)w - Dpi.S(10), Height), Look.Text, TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.EndEllipsis);
        }
        protected override void OnMouseEnter(EventArgs e) { base.OnMouseEnter(e); hot = true; Invalidate(); }
        protected override void OnMouseLeave(EventArgs e) { base.OnMouseLeave(e); hot = false; Invalidate(); }
        protected override void OnMouseDown(MouseEventArgs e) { base.OnMouseDown(e); Focus(); if (e.Button == MouseButtons.Left) Flip(); }
        protected override void OnGotFocus(EventArgs e) { base.OnGotFocus(e); Invalidate(); }
        protected override void OnLostFocus(EventArgs e) { base.OnLostFocus(e); Invalidate(); }
        protected override void OnKeyDown(KeyEventArgs e) { base.OnKeyDown(e); if (e.KeyCode == Keys.Space) { Flip(); e.Handled = true; } }
    }

    // A calm message window in the program's colours, used instead of the system message box.
    class CalmBox : Form
    {
        public int Answer = -1;
        CalmBox(string title, string text, string[] buttons, int def, bool warn)
        {
            Text = title;
            FormBorderStyle = FormBorderStyle.FixedDialog; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent;
            BackColor = Look.Panel; ForeColor = Look.Text; Font = Look.F(9.5f);
            int w = 460;
            var sz = TextRenderer.MeasureText(text, Look.F(9.5f), new Size(Dpi.S(w - 92), 4000), TextFormatFlags.WordBreak);
            int th = Math.Max(44, Dpi.U(sz.Height) + 6);   // 100 % pixels, like the rest of the layout (grown in OnLoad)
            ClientSize = new Size(w, th + 104);
            var icon = new Control { Location = new Point(22, 22), Size = new Size(36, 36) };
            icon.Paint += delegate(object s, PaintEventArgs e)
            {
                var g = e.Graphics; g.SmoothingMode = SmoothingMode.AntiAlias;
                g.Clear(Look.Panel);
                using (var b = new SolidBrush(warn ? Color.FromArgb(60, Look.Amber) : Color.FromArgb(60, Look.Blue))) g.FillEllipse(b, 0, 0, icon.Width - 1, icon.Height - 1);
                Look.Draw(g, warn ? "!" : "i", Look.F(14f, FontStyle.Bold), new Rectangle(0, 0, icon.Width, icon.Height), warn ? Look.Amber : Look.BlueHot, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
            };
            Controls.Add(icon);
            Controls.Add(new Label { Text = text, Location = new Point(72, 24), Size = new Size(w - 92, th), ForeColor = Look.Text, Font = Look.F(9.5f) });
            var bar = new Panel { Dock = DockStyle.Bottom, Height = 58, BackColor = Look.Nav };
            Controls.Add(bar);
            int x = w - 16;
            for (int i = buttons.Length - 1; i >= 0; i--)
            {
                int k = i;
                int bw = Math.Max(96, Dpi.U(TextRenderer.MeasureText(buttons[i], Look.F(9.5f)).Width) + 28);
                x -= bw;
                var b = new FlatButton(buttons[i], i == def ? Look.Blue : Look.PanelHi, i == def ? Look.BlueHot : Look.Hot) { Location = new Point(x, 13), Size = new Size(bw, 32) };
                b.Click += delegate { Answer = k; Close(); };
                bar.Controls.Add(b);
                if (i == def) AcceptButton = b;
                x -= 8;
            }
            KeyPreview = true;
            KeyDown += delegate(object s, KeyEventArgs e) { if (e.KeyCode == Keys.Escape) { Answer = -1; Close(); } };
            Shown += delegate { Look.DarkTitle(this); };
            HandleCreated += delegate { Look.DarkTitle(this); };
        }

        protected override void OnLoad(EventArgs e) { Dpi.Grow(this); base.OnLoad(e); }

        public static CalmBox Make(string title, string text, string[] buttons, int def, bool warn) { return new CalmBox(title, text, buttons, def, warn); }
        public static int Ask(IWin32Window owner, string title, string text, string[] buttons, int def, bool warn)
        {
            using (var f = new CalmBox(title, text, buttons, def, warn)) { f.ShowDialog(owner); return f.Answer; }
        }
        public static void Tell(IWin32Window owner, string text) { Ask(owner, S.Get("app.name"), text, new[] { S.Get("btn.ok") }, 0, false); }
        public static void Problem(IWin32Window owner, string text) { Ask(owner, S.Get("app.name"), text, new[] { S.Get("btn.ok") }, 0, true); }
    }
}
