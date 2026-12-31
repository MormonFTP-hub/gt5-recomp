// What the pages of the races are made of: a line of a table with its columns, the letters for rating and safety, and how times are said.
using System;
using System.Collections.Generic;
using System.Globalization;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace Gt5Launcher
{
    // One line of a table with columns: Ok or a click does the first thing, the dots (or the right button) show the rest.
    class TRow : Stop
    {
        public Func<IList<Entry>> Menu; public Action Do; readonly bool own; readonly IconBtn dots;
        // w: the columns' widths, 0 takes what is left. own: the player's own line.
        public TRow(string say, double[] w, bool own, bool withDots, params FrameworkElement[] cells)
        {
            this.own = own; Say = say; MinHeight = 44; Padding = new Thickness(12, 0, 12, 0); Margin = new Thickness(-13.5, 0, -13.5, 0); Click += delegate { if (Do != null) Do(); else Open(); };
            var g = Columns(w, withDots); for (int i = 0; i < cells.Length; i++) if (cells[i] != null) { Grid.SetColumn(cells[i], i); g.Children.Add(cells[i]); }
            if (withDots) { dots = new IconBtn(Ui.Dots, T.Get("more"), 32, Open) { CanStop = false, Margin = new Thickness(4, 0, -6, 0), Visibility = Visibility.Hidden }; Grid.SetColumn(dots, w.Length); g.Children.Add(dots); }
            Child = g; Look();
        }
        static Grid Columns(double[] w, bool withDots)
        {
            var g = new Grid(); foreach (double x in w) g.ColumnDefinitions.Add(new ColumnDefinition { Width = x == 0 ? new GridLength(1, GridUnitType.Star) : new GridLength(x) });
            if (withDots) g.ColumnDefinitions.Add(new ColumnDefinition { Width = new GridLength(34) }); return g;
        }
        // The names of the columns above them; one that begins with "<" stands at the left.
        public static FrameworkElement Heads(double[] w, bool withDots, params string[] names)
        {
            var g = Columns(w, withDots); g.Margin = new Thickness(0, 6, 0, 6);
            for (int i = 0; i < names.Length; i++) if (names[i] != "")
            {
                bool left = names[i][0] == '<'; var t = Ui.Label(left ? names[i].Substring(1) : names[i], 12.5, Ui.Dim); t.HorizontalAlignment = left ? HorizontalAlignment.Left : HorizontalAlignment.Right; Grid.SetColumn(t, i); g.Children.Add(t);
            }
            return g;
        }
        public TRow With(Func<IList<Entry>> menu) { Menu = menu; Cursor = Cursors.Hand; if (dots != null) dots.Visibility = Visibility.Visible; return this; }
        public TRow Does(Action a) { Do = a; Cursor = Cursors.Hand; return this; }
        protected override void Look() { base.Look(); Background = mark ? Ui.Side : over && (Do != null || Menu != null) ? Ui.Card : own ? Ui.Card : Ui.None; }
        void Open()
        {
            var s = Ui.Above<Shell>(this); if (s == null || Menu == null) return; var l = Menu(); if (l == null || l.Count == 0) return;
            Rect r = Ui.Where(this, s); s.OpenMenu(new Rect(r.Right - 236, r.Top, 220, r.Height), 220, l);
        }
        public override bool On(NavKey k) { if (k == NavKey.Right && Menu != null) { Open(); return true; } return base.On(k); }
        protected override void OnMouseRightButtonUp(MouseButtonEventArgs e) { base.OnMouseRightButtonUp(e); if (Menu == null) return; e.Handled = true; Open(); }
    }

    static class Lg
    {
        static readonly Brush Up = Fix(0x7FB069), Down = Fix(0xE07A5F);
        static Brush Fix(int c) { var b = new SolidColorBrush(Ui.Rgb(c)); b.Freeze(); return b; }
        static readonly Dictionary<string, Brush> tones = new Dictionary<string, Brush> { { "S", Fix(0xB98A1E) }, { "A", Fix(0x4F8A4B) }, { "B", Fix(0x3F6E9A) }, { "C", Fix(0x6B6F78) }, { "D", Fix(0x8A5A34) }, { "E", Fix(0x8F3A30) } };

        // The letter on its own colour, the number behind it. Nobody has a letter before the third race.
        public static FrameworkElement Badge(string letter, int n)
        {
            var p = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right, VerticalAlignment = VerticalAlignment.Center };
            Brush b; if (!tones.TryGetValue(letter ?? "", out b)) b = Ui.Off;
            var t = Ui.Big(string.IsNullOrEmpty(letter) ? "?" : letter, 14, Ui.Text); t.HorizontalAlignment = HorizontalAlignment.Center;
            p.Children.Add(new Border { Width = 22, Height = 22, CornerRadius = new CornerRadius(4), Background = b, Child = t });
            var v = Ui.Label(n.ToString(CultureInfo.CurrentCulture), 14, Ui.Text); v.Margin = new Thickness(8, 0, 0, 0); v.MinWidth = n > 999 ? 34 : 18; v.TextAlignment = TextAlignment.Right; p.Children.Add(v);
            return p;
        }
        public static FrameworkElement Rating(Dictionary<string, object> d) { return Badge(ModTools.Str(d, "rl"), Js.Int(d, "r", 0)); }
        public static FrameworkElement Safety(Dictionary<string, object> d) { return Badge(ModTools.Str(d, "races") == "0" ? "" : ModTools.Str(d, "sl"), Js.Int(d, "s", 0)); }
        // What a race changed: "+12", "−3".
        public static TextBlock Change(double d, double size)
        {
            int n = (int)Math.Round(d); var t = Ui.Label(n == 0 ? "\u00b10" : n > 0 ? "+" + n.ToString(CultureInfo.CurrentCulture) : "\u2212" + (-n).ToString(CultureInfo.CurrentCulture), size, n == 0 ? Ui.Dim : n > 0 ? Up : Down);
            t.HorizontalAlignment = HorizontalAlignment.Right; return t;
        }
        public static TextBlock N(string s, bool dim) { var t = Ui.Label(s, 14, dim ? Ui.Dim : Ui.Text); t.HorizontalAlignment = HorizontalAlignment.Right; return t; }
        public static TextBlock L(string s, bool bold) { var t = bold ? Ui.Bold(s, 14.5, Ui.Text) : Ui.Label(s, 14, Ui.Text); t.Margin = new Thickness(0, 0, 12, 0); if (s.Length > 18) t.ToolTip = s; return t; }
        public static FrameworkElement Place(int n)
        {
            var t = Ui.Big(n > 0 ? n.ToString(CultureInfo.CurrentCulture) : "\u2013", 17, n > 0 && n <= 3 ? Ui.Text : Ui.Dim); t.HorizontalAlignment = HorizontalAlignment.Left; return t;
        }
        // The face (a letter) and the name.
        public static FrameworkElement Who(string name, bool own)
        {
            var d = new DockPanel(); var f = People.One(name, 26); f.Margin = new Thickness(0, 0, 11, 0); DockPanel.SetDock(f, Dock.Left); d.Children.Add(f);
            d.Children.Add(L(name == "" ? T.Get("lg.gone") : name, own)); return d;
        }
        public static string Gap(long ms) { return "+" + (ms / 1000.0).ToString(ms < 100000 ? "0.000" : "0", CultureInfo.InvariantCulture); }

        // -- when --
        static CultureInfo Tongue
        {
            get { string l = T.Lang; var c = CultureInfo.CurrentCulture; if (c.TwoLetterISOLanguageName == l.Substring(0, 2)) return c; try { return CultureInfo.GetCultureInfo(l == "zh" ? "zh-CN" : l == "pt-br" ? "pt-BR" : l == "en" ? "en-GB" : l); } catch { return c; } }
        }
        // "18:00", "Tomorrow 01:00", "Friday 21:00", "12 January 21:00".
        public static string When(League g, long at)
        {
            DateTime t = g.Local(at), now = g.Local(g.Now); int days = (int)(t.Date - now.Date).TotalDays; string h = t.ToString("t", CultureInfo.CurrentCulture);
            return days == 0 ? h : (days == 1 ? T.Get("lg.tomorrow") : days == -1 ? T.Get("lg.yesterday") : days > 0 && days < 7 ? Cap(t.ToString("dddd", Tongue)) : t.ToString("M", Tongue)) + " " + h;
        }
        public static string Weekday(DateTime d) { return Cap(d.ToString("ddd", Tongue)) + " " + d.ToString("M", Tongue); }
        static string Cap(string s) { return s.Length == 0 ? s : char.ToUpper(s[0], CultureInfo.CurrentCulture) + s.Substring(1); }
        public static string In(long ms)
        {
            long min = Math.Max(1, (ms + 30000) / 60000); if (min < 100) return string.Format(T.Get("lg.in.min"), min);
            long h = (min + 30) / 60; return h < 48 ? string.Format(T.Get("lg.in.h"), h) : string.Format(T.Get("lg.in.d"), (h + 12) / 24);
        }
        public static string Clock(long ms) { if (ms < 0) ms = 0; return ms / 60000 + ":" + (ms % 60000 / 1000).ToString("00", CultureInfo.InvariantCulture); }
        // "500 PP · Sports soft · 5 laps · Rolling start".
        public static string Rules(Dictionary<string, object> r)
        {
            return PageMods.Under(Js.Int(r, "pp", 0) + " PP", League.Tyre(Js.Int(r, "tyre", 3)), string.Format(T.Get("cr.laps"), Js.Int(r, "laps", 0)), ModTools.Str(r, "start") == "rolling" ? T.Get("lg.rolling") : "", Js.Int(r, "damage", 0) > 0 ? T.Get("lg.damage") : "");
        }
        public static string Pp(string cls) { return (cls == "street" ? 400 : cls == "sport" ? 450 : cls == "super" ? 500 : cls == "hyper" ? 550 : 600) + " PP"; }
        public static string Nth(int n) { return string.Format(T.Get("lg.nth"), n, T.Lang == "fr" ? (n == 1 ? "er" : "e") : T.Lang == "en" ? (n % 100 / 10 == 1 ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd" : n % 10 == 3 ? "rd" : "th") : ""); }
    }
}
