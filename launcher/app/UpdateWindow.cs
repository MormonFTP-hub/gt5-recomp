// The update window: runs update.ps1 while the launcher is closed.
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
    // [texpic] The player's own picture in place of one of the game's textures (a menu's background, say), made the way
    // GT5\textures\replace needs it (MODDING.md, Textures): the saved texture's file name (textures\dump) gives its hash
    // and size; the picture is cut to that shape in the middle, made twice that size (a _rect texture: exactly its
    // size, as the game reads it by pixel) and saved as <hash>_mine.png in textures\replace\My pictures, a pack of its
    // own on the Mods page. Nothing of the game's is copied: only the name is used.
    static class TexturePicture
    {
        public const string Pack = "My pictures";
        static readonly Regex Name = new Regex(@"^([0-9A-Fa-f]{16})_(\d+)x(\d+)_", RegexOptions.CultureInvariant);

        public static bool Parse(string fileName, out string hash, out int w, out int h, out bool rect)
        {
            hash = ""; w = h = 0; rect = false;
            Match m = Name.Match(fileName ?? "");
            if (!m.Success) return false;
            hash = m.Groups[1].Value;
            if (!int.TryParse(m.Groups[2].Value, out w) || !int.TryParse(m.Groups[3].Value, out h) || w < 1 || h < 1 || w > 8192 || h > 8192) return false;
            rect = Path.GetFileNameWithoutExtension(fileName).EndsWith("_rect", StringComparison.OrdinalIgnoreCase);
            return true;
        }

        // The file written, or null with *error. flip: upside down (as some of the game's own are stored).
        public static string Make(string textureFile, string picture, string packDir, bool flip, out string error)
        {
            error = "";
            string hash; int w, h; bool rect;
            if (!Parse(Path.GetFileName(textureFile), out hash, out w, out h, out rect)) { error = "name"; return null; }
            try
            {
                using (var ms = new MemoryStream(File.ReadAllBytes(picture)))
                using (var src = Image.FromStream(ms))
                {
                    int k = rect ? 1 : Math.Max(w, h) * 2 <= 4096 ? 2 : 1;
                    int tw = w * k, th = h * k;
                    double ta = (double)tw / th, sa = (double)src.Width / src.Height;
                    RectangleF from = sa > ta
                        ? new RectangleF((float)((src.Width - src.Height * ta) / 2), 0f, (float)(src.Height * ta), src.Height)
                        : new RectangleF(0f, (float)((src.Height - src.Width / ta) / 2), src.Width, (float)(src.Width / ta));
                    using (var bmp = new Bitmap(tw, th, System.Drawing.Imaging.PixelFormat.Format32bppArgb))
                    {
                        using (var g = Graphics.FromImage(bmp))
                        using (var ia = new System.Drawing.Imaging.ImageAttributes())
                        {
                            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                            g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                            g.CompositingMode = CompositingMode.SourceCopy;
                            ia.SetWrapMode(WrapMode.TileFlipXY);   // no dark seam from beyond the picture's edge
                            g.DrawImage(src, new Rectangle(0, 0, tw, th), from.X, from.Y, from.Width, from.Height, GraphicsUnit.Pixel, ia);
                        }
                        if (flip) bmp.RotateFlip(RotateFlipType.RotateNoneFlipY);
                        Directory.CreateDirectory(packDir);
                        string outFile = Path.Combine(packDir, hash + "_mine.png");
                        bmp.Save(outFile, System.Drawing.Imaging.ImageFormat.Png);
                        return outFile;
                    }
                }
            }
            catch (Exception e) { error = e.Message; return null; }
        }
    }

    // [news] "What's new" while updating (asked for as an intro montage while the game updates): a small card in the update
    // window's top right that goes through what the new version brings, one point at a time, drawn here (no pictures
    // or footage of the game). Its points are the CHANGELOG.md headings the update just brought: from the top down to
    // "Released as" of the version this PC had (the newest release's only, when that version isn't known). Off unless
    // GT5_UPDATE_NEWS=1 (launcher, Updates page); a click on the card hides it for this update. The window itself is
    // the one the update always opens: nothing new comes in front of anything.
    class NewsStrip
    {
        public class Item { public string Icon = "", Title = "", Line = ""; }
        public readonly List<Item> Items = new List<Item>();
        public string From = "";            // the version this PC had ("v0.1.245"), "" = not known
        public bool Hidden;
        bool known;                         // the update said it switches versions (not a rebuild, not "already on")
        DateTime atSwitch = DateTime.MinValue;   // the file's time then: with the version not known, only a newer file
        readonly string file;
        DateTime seen = DateTime.MinValue, nextLook = DateTime.MinValue;
        // [hunt] Times in UTC: the local clock going back (summer time ending) made the point's number negative, and
        // Items[-1] threw in the update window's paint, every frame, while the update ran.
        DateTime t0 = DateTime.UtcNow;
        RectangleF card = RectangleF.Empty;
        static readonly Regex Released = new Regex(@"Released as \*\*(v\d+\.\d+\.\d+)\*\*");
        static readonly Regex Heading = new Regex(@"^(\S+)\s+\*\*(.+?)\*\*");
        static readonly Regex Version = new Regex(@"v\d+\.\d+\.\d+");
        const double Each = 7.0, Slide = 0.45;   // seconds a point shows, seconds its change takes

        public NewsStrip(string root) { file = Path.Combine(root, "CHANGELOG.md"); }

        // update.ps1's "Switching from <version> to <label>".
        public void SetFrom(string from)
        {
            Match m = Version.Match(from ?? "");
            From = m.Success ? m.Value : "";
            seen = DateTime.MinValue; nextLook = DateTime.MinValue; known = true;
            try { atSwitch = File.Exists(file) ? File.GetLastWriteTimeUtc(file) : DateTime.MinValue; } catch { }
        }

        // Read again when the file changed (the update's checkout brings the new one); at most every 2 s.
        public void Refresh()
        {
            if (!known || DateTime.UtcNow < nextLook) return;
            nextLook = DateTime.UtcNow.AddSeconds(2);
            try
            {
                if (!File.Exists(file)) return;
                DateTime w = File.GetLastWriteTimeUtc(file);
                if (w == seen) return;
                // The version this PC had not known: the file before the update's checkout would show what it already has.
                if (From == "" && w == atSwitch) return;
                seen = w;
                int before = Items.Count;
                Parse(File.ReadAllLines(file, Encoding.UTF8), From, Items);
                if (before == 0 && Items.Count > 0) t0 = DateTime.UtcNow;   // from the first point
            }
            catch { }
        }

        public static void Parse(string[] lines, string from, List<Item> into)
        {
            into.Clear();
            int releases = 0;
            Item cur = null;
            foreach (string raw in lines)
            {
                string l = raw.Trim();
                Match r = Released.Match(l);
                if (r.Success)
                {
                    releases++;
                    if (from != "" ? r.Groups[1].Value == from : releases >= 2) break;
                    cur = null;
                    continue;
                }
                if (l.StartsWith("#") || l.StartsWith(">")) { cur = null; continue; }
                Match h = Heading.Match(l);
                if (h.Success && !h.Groups[1].Value.StartsWith("-") && !char.IsLetterOrDigit(h.Groups[1].Value[0]))
                {
                    cur = new Item { Icon = h.Groups[1].Value, Title = Plain(h.Groups[2].Value) };
                    into.Add(cur);
                    if (into.Count >= 12) break;
                    continue;
                }
                if (cur != null && cur.Line == "" && l.StartsWith("- ")) cur.Line = Plain(l.Substring(2));
            }
        }

        // Markdown's marks and links out: [text](url) -> text, **a** -> a, `a` -> a.
        public static string Plain(string s)
        {
            s = Regex.Replace(s, @"\[([^\]]*)\]\([^)]*\)", "$1");
            s = s.Replace("**", "").Replace("`", "");
            s = Regex.Replace(s, @"\s+", " ").Trim();
            return s.Length > 220 ? s.Substring(0, 217).TrimEnd() + "..." : s;
        }

        // The points start again from the first (the test's picture: seconds into it).
        public void Restart(double secondsIn) { t0 = DateTime.UtcNow.AddSeconds(-secondsIn); }

        public bool Showing { get { return known && !Hidden && Items.Count > 0; } }

        // A click: on the card, it goes for this update. True = it was on the card.
        public bool Click(Point p)
        {
            if (!Showing || !card.Contains(p)) return false;
            Hidden = true;
            return true;
        }

        // The card in the window's top right, above the band the update's own words use (which starts at H - 210).
        public void Draw(Graphics g, int W, int H, string heading, Func<float, FontStyle, Font> font, Color text, Color dim, Color accent)
        {
            if (!Showing) { card = RectangleF.Empty; return; }
            float w = Math.Min(420, W * 0.44f), h = 160, x = W - 24 - w, y = 52;
            if (y + h > H - 220) h = Math.Max(90, H - 220 - y);
            card = new RectangleF(x, y, w, h);
            double t = Math.Max(0.0, (DateTime.UtcNow - t0).TotalSeconds);   // [hunt] never before the first point
            int n = Items.Count, i = (int)(t / Each) % n;
            double into = t % Each;
            // In: the first Slide seconds of a point; out: its last Slide seconds (only when there is another).
            float a = 1f, dx = 0f;
            if (into < Slide) { float k = (float)(into / Slide); k = k * k * (3 - 2 * k); a = k; dx = (1 - k) * 28f; }
            else if (n > 1 && into > Each - Slide) { float k = (float)((Each - into) / Slide); k = k * k * (3 - 2 * k); a = k; dx = -(1 - k) * 28f; }
            var oldClip = g.Clip;
            using (var path = Round(card, 10f))
            {
                using (var b = new SolidBrush(Color.FromArgb(200, 12, 14, 20))) g.FillPath(b, path);
                using (var pen = new Pen(Color.FromArgb(70, 255, 255, 255), 1f)) g.DrawPath(pen, path);
                g.SetClip(path);
            }
            using (var f = font(8.5f, FontStyle.Bold))
            using (var br = new SolidBrush(Color.FromArgb(220, accent)))
                g.DrawString(heading.ToUpperInvariant(), f, br, x + 16, y + 12);
            using (var f = font(9f, FontStyle.Regular))
            using (var br = new SolidBrush(dim))
            {
                var sz = g.MeasureString("×", f);
                g.DrawString("×", f, br, x + w - 14 - sz.Width, y + 8);
            }
            Item it = Items[i];
            int alpha = (int)(255 * Math.Max(0f, Math.Min(1f, a)));
            float cx = x + 16 + dx, cy = y + 36;
            float iconW = 0;
            if (it.Icon != "")
            {
                using (var f = new Font("Segoe UI Emoji", 20f, FontStyle.Regular, GraphicsUnit.Point))
                using (var br = new SolidBrush(Color.FromArgb(alpha, text)))
                {
                    g.DrawString(it.Icon, f, br, cx - 4, cy - 4);
                    iconW = 44;
                }
            }
            using (var f = font(11.5f, FontStyle.Bold))
            using (var br = new SolidBrush(Color.FromArgb(alpha, text)))
                g.DrawString(it.Title, f, br, new RectangleF(cx + iconW, cy, w - 32 - iconW, 42),
                             new StringFormat { Trimming = StringTrimming.EllipsisWord });
            using (var f = font(9f, FontStyle.Regular))
            using (var br = new SolidBrush(Color.FromArgb(alpha, dim)))
                g.DrawString(it.Line, f, br, new RectangleF(cx, cy + 46, w - 32, h - 36 - 46 - 20),
                             new StringFormat { Trimming = StringTrimming.EllipsisWord, FormatFlags = StringFormatFlags.LineLimit });
            // Which point of how many: a dot each (at most 12), the one shown lit.
            float dotY = y + h - 14, dotX = x + 16;
            for (int k = 0; k < n; k++)
                using (var b = new SolidBrush(k == i ? Color.FromArgb(230, accent) : Color.FromArgb(90, 255, 255, 255)))
                    g.FillEllipse(b, dotX + k * 12, dotY, 6, 6);
            g.Clip = oldClip;
        }

        static GraphicsPath Round(RectangleF r, float rad)
        {
            var p = new GraphicsPath();
            float d = rad * 2;
            p.AddArc(r.X, r.Y, d, d, 180, 90);
            p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }
    }

    // Before an update that converts and builds the whole game again (channels.json "big", or what update.ps1 finds after
    // the download): what it is, how long, two buttons. OK = Update now.
    class BigUpdateForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        // minutes: 0 = not known
        public BigUpdateForm(int minutes)
        {
            Text = "GT5 Recomp"; BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            FormBorderStyle = FormBorderStyle.FixedDialog; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            StartPosition = FormStartPosition.CenterParent; ClientSize = new Size(500, 300);
            const int x = 24, w = 452;
            int y = 20;
            var title = new Label { Text = T.Get("big.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) };
            Controls.Add(title);
            y += title.PreferredHeight + 10;
            if (minutes > 20) minutes = (int)(Math.Round(minutes / 5.0) * 5);
            foreach (string s in new[] { T.Get("big.text"), minutes > 0 ? string.Format(T.Get("big.time"), minutes) : T.Get("big.time0"), T.Get("big.keep") })
            {
                var l = new Label { Text = s, AutoSize = true, MaximumSize = new Size(w, 0), Location = new Point(x, y) };
                Controls.Add(l);
                y += l.PreferredHeight + 10;
            }
            y += 10;
            var no = new FlatButton(T.Get("big.no"), Look.Panel, Look.NavHot) { Size = new Size(130, 36), Location = new Point(x + w - 130, y), DialogResult = DialogResult.Cancel };
            var yes = new FlatButton(T.Get("big.yes"), Look.Blue, Color.FromArgb(90, 160, 240)) { Size = new Size(170, 36), Location = new Point(x + w - 310, y), DialogResult = DialogResult.OK };
            Controls.Add(yes); Controls.Add(no);
            AcceptButton = yes; CancelButton = no;
            ClientSize = new Size(500, y + 56);
        }
        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }
    }

    class UpdateForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly Regex NinjaLine = new Regex(@"^\[(\d+)/(\d+)\]");
        // While the build is configured (GT5\src\native\native_ports.py --progress), before ninja counts anything.
        static readonly Regex PortsLine = new Regex(@"^Native SPU: \w+, (\d+) of (\d+) done$");
        static readonly Regex SwitchLine = new Regex(@"^Switching from (.+) to (.+)$");
        static readonly Regex AddProgress = new Regex(@"^GT5_ADD (\w+) (\d+|-) ?(.*)$");
        // gt5.exe --prepare-shaders: "GT5_SHADERS done total" (rsx_shader_prep.inc)
        internal static readonly Regex ShaderLine = new Regex(@"^GT5_SHADERS (\d+) (\d+)$");
        // update.ps1 before the work (GT5\scripts\update_estimate.py): "GT5_ESTIMATE total relift build finish", seconds
        static readonly Regex EstimateLine = new Regex(@"^GT5_ESTIMATE (\d+) (\d+) (\d+) (\d+)$");
        double estRelift, estBuild;   // 0: no estimate (an older update.ps1); the steps keep their old guesses
        string addPrev;   // the step's words while an add-on runs
        readonly Paths P;
        readonly string relaunch;
        readonly string[] updArgs;
        bool bigOk;               // -BigOk (the launcher asked already), or Update now pressed here
        int bigAsk;               // update.ps1's "GT5_BIG minutes": it stopped before changing anything, to ask
        readonly bool modsOnly;   // -Mods: the game built again for the mods (Mods page), no switch
        Process proc;
        readonly object qlock = new object();
        readonly List<string> queue = new List<string>();
        readonly List<string> tail = new List<string>();   // the last lines, for Details (the log has them all)
        bool tailChanged;
        StreamWriter log;
        readonly System.Windows.Forms.Timer tick = new System.Windows.Forms.Timer();
        readonly DateTime t0 = DateTime.Now;
        DateTime stepT0 = DateTime.Now, exitSeen = DateTime.MinValue, doneAt = DateTime.MinValue;
        // Each step owns a slice [lo, hi] of the bar. A step that prints no count creeps through its slice
        // over about `secs`; the build follows ninja's own count.
        double lo, hi = 0.05, within, shown, secs = 20;
        bool counted, relifted, finished, failed, upToDate, opened, putBack;
        string step, sub = "", raw = "", label = "", failMsg = "";
        readonly List<string> photos = new List<string>();
        Image bg, logo;
        int photoIdx;
        DateTime photoT = DateTime.Now;
        float wheel;
        readonly TextBox details;
        readonly FlatButton detailsBtn, openBtn, closeBtn;
        NewsStrip news;   // [news] GT5_UPDATE_NEWS=1: what the new version brings, while it updates

        public UpdateForm(string root, string launcher, string[] args)
        {
            P = new Paths(root);
            relaunch = launcher;
            bigOk = Array.IndexOf(args, "-BigOk") >= 0;
            updArgs = Array.FindAll(args, delegate(string s) { return s != "-BigOk"; });
            modsOnly = Array.IndexOf(args, "-Mods") >= 0;
            try { T.SetLang(new Settings(P.Settings).Get("GT5_LAUNCHER_LANG")); } catch { }
            step = T.Get("uw.start");
            Text = T.Get(modsOnly ? "uw.mtitle" : "uw.title");
            ClientSize = new Size(960, 540);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false;
            BackColor = Look.Bg; ForeColor = Look.Text;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            try { if (File.Exists(P.Icon0)) logo = Image.FromStream(new MemoryStream(File.ReadAllBytes(P.Icon0))); } catch { }
            FindPhotos();
            NextPhoto();
            try { if (!modsOnly && new Settings(P.Settings).Get("GT5_UPDATE_NEWS") == "1") news = new NewsStrip(P.Root); } catch { }   // [news]

            details = new TextBox
            {
                Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, WordWrap = false,
                BackColor = Color.FromArgb(10, 11, 15), ForeColor = Look.Dim, BorderStyle = BorderStyle.None,
                Font = new Font("Consolas", 9f), Location = new Point(24, 24), Size = new Size(912, 330), Visible = false
            };
            Controls.Add(details);
            detailsBtn = new FlatButton(T.Get("uw.details"), Look.Panel, Look.NavHot) { Size = new Size(130, 34), Location = new Point(806, 490) };
            detailsBtn.Click += delegate { ShowDetails(!details.Visible); };
            Controls.Add(detailsBtn);
            openBtn = new FlatButton(T.Get("uw.open"), Look.Blue, Color.FromArgb(90, 160, 240)) { Size = new Size(170, 34), Location = new Point(482, 490), Visible = false };
            openBtn.Click += delegate { OpenLauncher(); Close(); };
            Controls.Add(openBtn);
            closeBtn = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Size = new Size(140, 34), Location = new Point(660, 490), Visible = false };
            closeBtn.Click += delegate { Close(); };
            Controls.Add(closeBtn);
            foreach (var bt in new[] { detailsBtn, openBtn, closeBtn }) bt.Font = UF(10f, FontStyle.Regular);

            tick.Interval = 40;
            tick.Tick += delegate { OnTick(); };
            Shown += delegate { Start(); };
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }

        // [news] A click on the card hides it for this update.
        protected override void OnMouseUp(MouseEventArgs e)
        {
            base.OnMouseUp(e);
            if (news != null && news.Click(e.Location)) Invalidate();
        }

        // Photo Mode saves to hdd0\game\<disc>\USRDIR\photo: the newest pictures first.
        void FindPhotos()
        {
            try
            {
                var found = new List<FileInfo>();
                var games = Path.Combine(P.Gt5, "hdd0", "game");
                if (Directory.Exists(games))
                    foreach (var d in Directory.GetDirectories(games))
                    {
                        var ph = Path.Combine(d, "USRDIR", "photo");
                        if (!Directory.Exists(ph)) continue;
                        foreach (var f in new DirectoryInfo(ph).GetFiles("*.jpg"))
                            if (!f.Name.EndsWith("_t.jpg", StringComparison.OrdinalIgnoreCase)) found.Add(f);   // not the thumbnails
                    }
                found.Sort(delegate(FileInfo a, FileInfo b) { return b.LastWriteTimeUtc.CompareTo(a.LastWriteTimeUtc); });
                for (int i = 0; i < found.Count && i < 40; i++) photos.Add(found[i].FullName);
            }
            catch { }
        }

        void NextPhoto()
        {
            for (int tries = 0; tries < photos.Count; tries++)
            {
                string p = photos[photoIdx % photos.Count]; photoIdx++;
                try
                {
                    var img = Image.FromStream(new MemoryStream(File.ReadAllBytes(p)));
                    if (bg != null) bg.Dispose();
                    bg = img;
                    return;
                }
                catch { }
            }
        }

        void Start()
        {
            if (!File.Exists(P.Update)) { Fail(T.Get("upd.nogit")); return; }
            try
            {
                Directory.CreateDirectory(P.Logs);
                string lp = Path.Combine(P.Logs, "update.log");
                try { if (File.Exists(lp)) File.Copy(lp, Path.Combine(P.Logs, "update.prev.log"), true); } catch { }
                log = new StreamWriter(lp, false, new UTF8Encoding(false));
                log.AutoFlush = true;
                log.WriteLine("update window " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + ", in " + P.Root);
            }
            catch { log = null; }
            var a = new StringBuilder("-NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" + P.Update + "\"");
            foreach (var x in updArgs) a.Append(" \"" + x.Replace("\"", "") + "\"");
            var psi = new ProcessStartInfo("powershell.exe", a.ToString());
            psi.WorkingDirectory = P.Root;
            psi.UseShellExecute = false; psi.CreateNoWindow = true;
            psi.RedirectStandardOutput = true; psi.RedirectStandardError = true; psi.RedirectStandardInput = true;
            psi.StandardOutputEncoding = Encoding.UTF8; psi.StandardErrorEncoding = Encoding.UTF8;
            psi.EnvironmentVariables["GIT_TERMINAL_PROMPT"] = "0";
            psi.EnvironmentVariables["GT5_BIG"] = bigOk ? "ok" : "ask";
            try
            {
                proc = new Process { StartInfo = psi };
                proc.OutputDataReceived += Got;
                proc.ErrorDataReceived += Got;
                proc.Start();
                // Below normal, and so is everything it starts (git, the compiler): the PC stays usable meanwhile.
                try { proc.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }
                proc.StandardInput.Close();
                proc.BeginOutputReadLine(); proc.BeginErrorReadLine();
            }
            catch (Exception e) { Fail(e.Message); return; }
            tick.Start();
        }

        void Got(object s, DataReceivedEventArgs e)
        {
            if (e.Data == null) return;
            lock (qlock) queue.Add(e.Data);
        }

        void Step(double l, double h, string text, double expect)
        {
            lo = Math.Max(l, shown); hi = Math.Max(h, lo); step = text; sub = ""; secs = expect; addPrev = null;
            within = 0; counted = false; stepT0 = DateTime.Now;
        }

        // The part of the game a build step belongs to, from ninja's words for it ("Building CXX object
        // CMakeFiles/gt5.dir/generated/ppu_recomp_009.cpp.obj", "Linking CXX executable gt5.exe", a custom step's
        // comment). "" when it isn't one of these.
        static string BuildPart(string what)
        {
            string w = what.Replace('\\', '/');
            if (w.StartsWith("Linking")) return T.Get("uw.b.link");
            if (w.Contains("ps3recomp_runtime.dir")) return T.Get("uw.b.rt");
            if (w.Contains("/generated/") || w.Contains("ppu_native/") || w.StartsWith("Native PPU")) return T.Get("uw.b.main");
            if (w.Contains("/spu/") || w.Contains("spu_dbi/") || w.Contains("spu_native/") || w.Contains("spu_jobs")
                || w.StartsWith("Native SPU") || w.StartsWith("Direct branches")) return T.Get("uw.b.spu");
            if (w.StartsWith("Building")) return T.Get("uw.b.pc");
            return "";
        }

        void Line(string l)
        {
            if (log != null) { try { log.WriteLine(l); } catch { } }
            tail.Add(l); if (tail.Count > 1500) tail.RemoveRange(0, 300); tailChanged = true;
            // The script's own lines are read for the steps, never shown under the bar (Details has them all).
            string t = l.Trim();
            netKind = UpdateSteps.NetKind(t) ?? netKind;   // [net-why]
            Match m = NinjaLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (n >= of) { Step(0.97, 0.995, T.Get("uw.finish"), 15); return; }
                    if (!counted) { counted = true; stepT0 = DateTime.Now; }
                    if (t.Contains("Re-running CMake")) { within = 0; sub = ""; return; }   // "[0/1]": no count of the build's
                    within = n / of;
                    // What it is working on, in plain words, then the count: "The game's main code · 120 of 456 steps".
                    string part = BuildPart(t.Substring(m.Length));
                    sub = (part != "" ? part + "  ·  " : "") + string.Format(T.Get("uw.files"), n, of);
                }
                return;
            }
            m = PortsLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                // Minutes on a slow PC: the count shows, and the bar takes a tenth of the build's part.
                counted = true;
                within = 0.1 * n / Math.Max(1, of);
                sub = T.Get("uw.b.spu") + "  ·  " + string.Format(T.Get("uw.files"), n, of);
                return;
            }
            if (t.StartsWith("GT5_BIG ")) { int.TryParse(t.Substring(8), out bigAsk); return; }
            m = EstimateLine.Match(t);
            if (m.Success)
            {
                double total = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                estRelift = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                estBuild = double.Parse(m.Groups[3].Value, CultureInfo.InvariantCulture);
                int mins = (int)Math.Round(total / 60.0);
                if (mins > 20) mins = (int)(Math.Round(mins / 5.0) * 5);
                // Under the bar until the end (a failure puts its own line there).
                if (!failed) raw = mins <= 1 ? T.Get("uw.eta1") : string.Format(T.Get("uw.eta"), mins);
                return;
            }
            // The parts update.ps1 builds with the game or next to it (GT5\scripts\addon_common.ps1: "GT5_ADD phase
            // percent words"): shown as what the step is doing, then the step's own words come back.
            m = AddProgress.Match(t);
            if (m.Success)
            {
                string ph = m.Groups[1].Value;
                if (ph == "start") { addPrev = step; step = string.Format(T.Get("uw.addon"), m.Groups[3].Value.Trim()); sub = ""; }
                else if (ph == "done" || ph == "skip" || ph == "fail") { if (addPrev != null) step = addPrev; addPrev = null; sub = ""; }
                else if (addPrev != null && m.Groups[2].Value != "-") sub = m.Groups[2].Value + "%";
                return;
            }
            // The shaders, made again for the new version before the game starts: "Preparing shaders 1,234 of 9,876".
            m = ShaderLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (step != T.Get("uw.shaders")) { Step(0.97, 0.995, T.Get("uw.shaders"), 60); counted = true; }
                    within = Math.Min(1, n / of);
                    sub = string.Format(T.Get("uw.shcount"), n, of);
                }
                return;
            }
            m = SwitchLine.Match(t);
            if (m.Success) { label = m.Groups[2].Value.Trim(); if (news != null) news.SetFrom(m.Groups[1].Value); Step(0.02, 0.08, T.Get("uw.fetch"), 15); return; }
            if (t.StartsWith("Reinstalling ")) { label = t.Substring(13).Trim(); Step(0.02, 0.08, T.Get("uw.fetch"), 15); return; }
            if (t.StartsWith("Already on ")) { upToDate = true; return; }
            // update.ps1 -Back (or a switch to the version kept on this PC): the two builds change places, no build.
            if (t.StartsWith("Putting back the build")) { putBack = true; Step(0.1, 0.95, T.Get("uw.back"), 8); return; }
            if (t.StartsWith("ps3recomp:")) { Step(0.08, 0.12, T.Get("uw.prep"), 40); return; }
            // With an estimate, the bar is shared between translating and building as their times are, and each step's
            // creep follows its own estimate; without one (an older update.ps1), as before.
            double mid = estRelift > 0 && estBuild > 0 ? 0.12 + 0.85 * Math.Min(0.8, Math.Max(0.2, estRelift / (estRelift + estBuild))) : 0.55;
            if (t.StartsWith("Re-lifting")) { relifted = true; Step(0.12, mid, T.Get(estRelift > 0 ? "uw.relift2" : "uw.relift"), estRelift > 0 ? estRelift : 600); return; }
            if (t.StartsWith("Building (only what changed)")) { Step(relifted ? mid : 0.12, 0.97, T.Get("uw.build"), estBuild > 0 ? estBuild : 300); return; }
            if (t.StartsWith("The build stopped. Trying again")) { counted = false; return; }   // a retry is Details' business
            if (t.StartsWith("update: ")) { failMsg = t.Substring(8); return; }
        }

        void OnTick()
        {
            List<string> got = null;
            lock (qlock) { if (queue.Count > 0) { got = new List<string>(queue); queue.Clear(); } }
            if (got != null) foreach (var l in got) Line(l);

            if (!finished && proc != null && proc.HasExited)
            {
                // The last lines arrive just after the exit.
                if (exitSeen == DateTime.MinValue) exitSeen = DateTime.Now;
                else if ((DateTime.Now - exitSeen).TotalSeconds > 1.5)
                {
                    if (bigAsk > 0 && proc.ExitCode == 12) { AskBig(); return; }
                    Finish(proc.ExitCode);
                }
            }
            if (!finished && !counted)
            {
                double el = (DateTime.Now - stepT0).TotalSeconds;
                within = Math.Min(0.95, 1 - Math.Exp(-el / Math.Max(1, secs)));
            }
            double target = finished && !failed ? 1.0 : lo + (hi - lo) * within;
            if (target > shown) { double d = (target - shown) * 0.12; shown += Math.Max(d, Math.Min(0.0005, target - shown)); }
            wheel += finished ? 0 : (float)(4 + 40 * Math.Max(0, target - shown) * 50);
            if (photos.Count > 1 && (DateTime.Now - photoT).TotalSeconds > 9) { photoT = DateTime.Now; NextPhoto(); }
            if (news != null) news.Refresh();   // [news]
            if (details.Visible && tailChanged) RefreshDetails();
            if (finished && !failed && !opened && (DateTime.Now - doneAt).TotalSeconds > 2.5)
            {
                opened = true; OpenLauncher(); Close(); return;
            }
            Invalidate();
        }

        // Found after the download: a big update nobody was asked about yet. Nothing has changed so far.
        void AskBig()
        {
            int mins = bigAsk;
            bigAsk = 0; exitSeen = DateTime.MinValue;
            tick.Stop();
            bool go;
            using (var f = new BigUpdateForm(mins)) go = f.ShowDialog(this) == DialogResult.OK;
            if (!go) { finished = true; OpenLauncher(); Close(); return; }
            bigOk = true;
            if (log != null) { try { log.Dispose(); } catch { } log = null; }
            Step(0, 0.05, T.Get("uw.start"), 20);
            Start();
        }

        void Finish(int code)
        {
            finished = true; doneAt = DateTime.Now;
            if (log != null) { try { log.WriteLine("update.ps1 ended with exit code " + code); } catch { } }
            if (code != 0)
            {
                // update.ps1's own words ("update: close the game first") are for the log; the window says it plainly.
                string f = failMsg.ToLowerInvariant();
                bool net = f.Contains("couldn't reach") || f.Contains("couldn't clone");
                string line = T.Get(f.Contains("close the game") ? "uw.f.game" : net ? (netKind == "cert" ? "up.cert" : netKind == "cut" ? "up.cut" : "up.net") : "uw.f.other");
                Fail(net && !Updater.Pending(P) ? line + " " + T.Get("up.same") : line);
                return;
            }
            within = 1; shown = Math.Max(shown, 0.999);
            step = modsOnly ? T.Get("uw.mdone") : upToDate ? T.Get("uw.uptodate") : label != "" ? string.Format(T.Get(putBack ? "uw.backdone" : "uw.done"), label) : T.Get("uw.donegen");
            sub = T.Get("uw.opening");
        }

        string netKind;                            // what git said when it couldn't fetch (UpdateSteps.NetKind)

        // Segoe UI has no Chinese: Windows then mixes fonts character by character.
        static Font UF(float size, FontStyle st) { return Look.F(size, st); }

        void Fail(string why)
        {
            finished = true; failed = true;
            step = T.Get("uw.failed");
            sub = why.Length > 0 ? char.ToUpperInvariant(why[0]) + why.Substring(1) : why;
            raw = T.Get("uw.log");
            openBtn.Visible = File.Exists(relaunch);
            closeBtn.Visible = true;
            ShowDetails(true);
            Invalidate();
        }

        void ShowDetails(bool on)
        {
            details.Visible = on;
            detailsBtn.Text = T.Get(on ? "uw.hide" : "uw.details");
            if (on) RefreshDetails();
        }

        void RefreshDetails()
        {
            tailChanged = false;
            details.Text = string.Join("\r\n", tail.ToArray());
            details.SelectionStart = details.TextLength; details.ScrollToCaret();
        }

        void OpenLauncher()
        {
            try
            {
                if (!File.Exists(relaunch)) return;
                var psi = new ProcessStartInfo(relaunch) { WorkingDirectory = P.Root, UseShellExecute = true };
                Process.Start(psi);
            }
            catch { }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (!finished && proc != null && !proc.HasExited && e.CloseReason == CloseReason.UserClosing)
            {
                if (MessageBox.Show(this, T.Get("uw.stop"), T.Get("uw.title"), MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                { e.Cancel = true; return; }
                try
                {
                    // update.ps1 and everything it started (git, the build).
                    var k = new ProcessStartInfo("taskkill.exe", "/T /F /PID " + proc.Id) { CreateNoWindow = true, UseShellExecute = false };
                    Process.Start(k).WaitForExit(5000);
                }
                catch { }
                if (log != null) { try { log.WriteLine("stopped from the update window"); } catch { } }
            }
            tick.Stop();
            if (log != null) { try { log.Dispose(); } catch { } log = null; }
            base.OnFormClosing(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
            int W = ClientSize.Width, H = ClientSize.Height;
            // The picture, filling the window.
            if (bg != null)
            {
                float s = Math.Max((float)W / bg.Width, (float)H / bg.Height);
                float iw = bg.Width * s, ih = bg.Height * s;
                g.InterpolationMode = InterpolationMode.HighQualityBilinear;
                g.DrawImage(bg, (W - iw) / 2, (H - ih) / 2, iw, ih);
            }
            else
            {
                using (var b = new LinearGradientBrush(new Rectangle(0, 0, W, H), Color.FromArgb(28, 32, 44), Look.Bg, 90f)) g.FillRectangle(b, 0, 0, W, H);
                if (logo != null && !details.Visible)
                {
                    float lw = 480, lh = lw * logo.Height / logo.Width;
                    g.DrawImage(logo, news != null && news.Showing ? 24 : (W - lw) / 2, 70, lw, lh);   // [news] beside the card
                }
            }
            // A dark band at the bottom for the text.
            var band = new Rectangle(0, H - 210, W, 210);
            using (var b = new LinearGradientBrush(band, Color.FromArgb(0, 8, 9, 12), Color.FromArgb(235, 8, 9, 12), 90f))
                g.FillRectangle(b, band.X, band.Y + 1, band.Width, band.Height);

            using (var f = UF(9.5f, FontStyle.Bold))
            using (var br = new SolidBrush(Color.FromArgb(200, Look.Text)))
                if (!details.Visible) g.DrawString(T.Get(modsOnly ? "uw.mtitle" : "uw.title").ToUpperInvariant(), f, br, 24, 20);
            if (news != null && !details.Visible) news.Draw(g, W, H, T.Get("news.head"), UF, Look.Text, Look.Dim, Look.Blue);   // [news] top right

            // The step, its detail and the time so far.
            using (var f = UF(15f, FontStyle.Bold))
            using (var br = new SolidBrush(failed ? Look.AccentHot : Look.Text))
                g.DrawString(step, f, br, 22, H - 190);
            using (var f = UF(10f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Text))
                g.DrawString(sub, f, br, new RectangleF(24, H - 156, W - 48, 20), new StringFormat { Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap });
            var el = DateTime.Now - t0;
            string right = (finished ? "" : ((int)(shown * 100)).ToString(CultureInfo.InvariantCulture) + "%   ") +
                           string.Format(CultureInfo.InvariantCulture, "{0}:{1:00}", (int)el.TotalMinutes, el.Seconds);
            using (var f = UF(10f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Dim))
            {
                var sz = g.MeasureString(right, f);
                g.DrawString(right, f, br, W - 24 - sz.Width, H - 184);
            }

            // The road and the car.
            float rx = 24, rw = W - 48, ry = H - 92, rh = 10;
            using (var b = new SolidBrush(Color.FromArgb(200, 40, 44, 56))) FillRound(g, b, rx, ry, rw, rh);
            float carLen = 66, x = rx + carLen + (float)shown * (rw - carLen);
            using (var b = new LinearGradientBrush(new RectangleF(rx, ry, rw, rh), Look.Blue, Color.FromArgb(120, 190, 255), 0f))
                if (x - rx > 4) FillRound(g, b, rx, ry, x - rx - 6, rh);
            using (var pen = new Pen(Color.FromArgb(110, 255, 255, 255), 2f) { DashPattern = new float[] { 6f, 6f } })
                g.DrawLine(pen, x + 8, ry + rh / 2, rx + rw - 4, ry + rh / 2);
            DrawCar(g, x, ry, failed ? Look.Dim : Look.Accent);

            using (var f = UF(8.5f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Dim))
                g.DrawString(raw, f, br, new RectangleF(24, H - 70, W - 48 - 290, 18), new StringFormat { Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap });
        }

        static void FillRound(Graphics g, Brush b, float x, float y, float w, float h)
        {
            if (w < h) w = h;
            using (var p = new GraphicsPath())
            {
                p.AddArc(x, y, h, h, 90, 180);
                p.AddArc(x + w - h, y, h, h, 270, 180);
                p.CloseFigure();
                g.FillPath(b, p);
            }
        }

        // A low coupe seen from the side, its nose at x, its wheels on the road at y.
        void DrawCar(Graphics g, float x, float y, Color body)
        {
            float b = y - 1;
            using (var p = new GraphicsPath())
            {
                p.AddBezier(x - 66, b - 6, x - 66, b - 13, x - 60, b - 15, x - 50, b - 16);
                p.AddBezier(x - 50, b - 16, x - 42, b - 26, x - 26, b - 27, x - 16, b - 17);
                p.AddBezier(x - 16, b - 17, x - 6, b - 16, x, b - 12, x, b - 7);
                p.AddLine(x, b - 7, x - 2, b - 3);
                p.AddLine(x - 2, b - 3, x - 64, b - 3);
                p.CloseFigure();
                using (var br = new SolidBrush(body)) g.FillPath(br, p);
            }
            using (var p = new GraphicsPath())   // the side window
            {
                p.AddBezier(x - 46, b - 17, x - 40, b - 24, x - 28, b - 25, x - 21, b - 18);
                p.AddLine(x - 21, b - 18, x - 46, b - 17);
                p.CloseFigure();
                using (var br = new SolidBrush(Color.FromArgb(220, 20, 24, 34))) g.FillPath(br, p);
            }
            foreach (float wx in new[] { x - 52, x - 15 })
            {
                using (var br = new SolidBrush(Color.FromArgb(18, 18, 22))) g.FillEllipse(br, wx - 6.5f, b - 9, 13, 13);
                using (var br = new SolidBrush(Color.FromArgb(170, 176, 190))) g.FillEllipse(br, wx - 3.5f, b - 6, 7, 7);
                using (var pen = new Pen(Color.FromArgb(18, 18, 22), 1.5f))
                {
                    double a = wheel * Math.PI / 180;
                    float dx = (float)(Math.Cos(a) * 3.5), dy = (float)(Math.Sin(a) * 3.5);
                    g.DrawLine(pen, wx - dx, b - 2.5f - dy, wx + dx, b - 2.5f + dy);
                }
            }
        }
    }
}
