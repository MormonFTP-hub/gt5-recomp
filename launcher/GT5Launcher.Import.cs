// GT5 Launcher: a save from RPCS3 (Game page > More > From RPCS3...), with scripts\save_import.py. Built with
// GT5Launcher.cs into one exe (build-launcher.ps1 compiles every GT5Launcher*.cs of this folder). C# 5 only.
//
// RPCS3's folder is only read. The save comes in as a save profile and is switched to; the save that was in the game stays
// as its own profile, with a backup besides. The script looks in the usual places, tells what each save is from and
// whether it fits the game here, compares every copied file, and changes nothing when anything goes wrong.
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Runtime.InteropServices;
using System.Windows.Forms;

namespace Gt5Launcher
{
    partial class LauncherForm
    {
        void OpenSaveImport()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (!ModTools.Ready(P, SaveImportForm.Tool(P))) { strip.Note("mods.saves", "fail.update"); return; }
            string done;
            using (var f = new SaveImportForm(P, delegate { return GameRunning() || running; })) { f.ShowDialog(this); done = f.Done; }
            if (done == "") return;
            RebuildModsPage();
            SaveNewestLine();
            if (playRefresh != null) playRefresh();
            status.Text = done;
        }
    }

    class SaveImportForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        public static string Tool(Paths p) { return Path.Combine(p.Gt5, "scripts", "save_import.py"); }

        readonly Paths P;
        readonly Func<bool> gameRunning;
        readonly ListView list;
        readonly Label state;
        readonly FlatButton bFolder, bGo;
        Dictionary<string, object> here;     // the game installed here: title, version, mod
        bool busy;
        public string Done = "";             // what was brought over, in words; "" = nothing

        public SaveImportForm(Paths p, Func<bool> running)
        {
            P = p; gameRunning = running;
            Text = T.Get("imp.title");
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("imp.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("imp.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(620, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;
            list = new ListView { View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false, ShowItemToolTips = true,
                                  BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(620, 130) };
            list.Columns.Add(T.Get("imp.col.game"), 130); list.Columns.Add(T.Get("imp.col.version"), 150);
            list.Columns.Add(T.Get("imp.col.played"), 150); list.Columns.Add(T.Get("imp.col.level"), 170);
            list.SelectedIndexChanged += delegate { Draw(); };
            Controls.Add(list);
            y += 142;
            state = new Label { ForeColor = Look.Text, Font = Look.F(9.5f, FontStyle.Regular), AutoSize = false, Location = new Point(x, y), Size = new Size(620, 60),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            y += 68;
            bGo = new FlatButton(T.Get("imp.go"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(x, y), Size = new Size(200, 34) };
            bGo.Click += delegate { Go(); };
            bFolder = new FlatButton(T.Get("hdp.esr.path"), Look.Panel, Look.NavHot) { Location = new Point(x + 210, y), Size = new Size(200, 34) };
            bFolder.Click += delegate { Choose(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(x + 500, y), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(bGo); Controls.Add(bFolder); Controls.Add(close);
            ClientSize = new Size(660, y + 50);
            // A copy that is being made finishes first.
            FormClosing += delegate (object s, FormClosingEventArgs e) { if (busy && copying && e.CloseReason == CloseReason.UserClosing) e.Cancel = true; };
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } Look_(null); };
        }
        bool copying;

        Dictionary<string, object> Picked()
        {
            return list.SelectedItems.Count == 1 ? list.SelectedItems[0].Tag as Dictionary<string, object> : null;
        }

        static string Version(Dictionary<string, object> s)
        {
            string v = ModTools.Str(s, "version");
            return v == "" ? "?" : ModTools.True(s, "master_mod") ? v + " Master Mod" : v;
        }

        // What the picked save means here, in words ("" = it fits).
        public static string Words(Dictionary<string, object> s, Dictionary<string, object> here)
        {
            string ours = ModTools.Str(here, "version");
            switch (ModTools.Str(s, "fits"))
            {
                case "title": return string.Format(T.Get("imp.f.title"), ModTools.Str(s, "title"), ModTools.Str(here, "title"));
                case "newer": return string.Format(T.Get("imp.f.newer"), Version(s), ours);
                case "mod": return T.Get("imp.f.mod");
                case "unread": return T.Get("imp.f.unread");
                case "maybe": return string.Format(T.Get("imp.f.maybe"), Version(s), ours);
            }
            return "";
        }
        static bool Can(Dictionary<string, object> s) { string f = ModTools.Str(s, "fits"); return f == "yes" || f == "maybe"; }

        void Draw()
        {
            var s = Picked();
            bFolder.Enabled = !busy;
            bGo.Enabled = !busy && s != null && Can(s);
            if (!busy && s != null) state.Text = Words(s, here);
        }

        // The saves of a chosen folder, or (null) of the RPCS3 folders in the usual places.
        void Look_(string folder)
        {
            if (busy) return;
            busy = true; Draw();
            state.Text = T.Get("imp.looking");
            var args = new List<string> { Tool(P), "--json" };
            if (folder == null) args.Add("find"); else { args.Add("--"); args.Add("look"); args.Add(folder); }
            ModTools.Run(this, P, args, delegate (int code, string o, string e)
            {
                busy = false;
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok")) { state.Text = Why(r, o, e); Draw(); return; }
                var found = folder == null ? ModTools.Rows(r, "found") : new List<Dictionary<string, object>> { r };
                list.BeginUpdate();
                list.Items.Clear();
                foreach (var f in found)
                {
                    object h;
                    if (f.TryGetValue("here", out h)) here = h as Dictionary<string, object>;
                    foreach (var s in ModTools.Rows(f, "saves"))
                    {
                        s["root"] = ModTools.Str(f, "folder");
                        long cr;
                        string money = long.TryParse(ModTools.Str(s, "credits"), out cr) ? "Cr. " + cr.ToString("N0", CultureInfo.CurrentCulture) : "";
                        var it = new ListViewItem(ModTools.Str(s, "title")) { Tag = s, ToolTipText = ModTools.Str(s, "folder") };
                        it.SubItems.Add(Version(s));
                        it.SubItems.Add(ModTools.Str(s, "played"));
                        it.SubItems.Add(money == "" ? "" : "A-Spec " + ModTools.Str(s, "aspec_level") + ", " + money);
                        list.Items.Add(it);
                    }
                }
                list.EndUpdate();
                state.Text = list.Items.Count > 0 ? "" : T.Get(folder == null ? "imp.none" : "imp.nosave");
                if (list.Items.Count > 0) list.Items[0].Selected = true;
                Draw();
            });
        }

        void Choose()
        {
            using (var dlg = new FolderBrowserDialog { Description = T.Get("imp.pick"), ShowNewFolderButton = false })
                if (dlg.ShowDialog(this) == DialogResult.OK) Look_(dlg.SelectedPath);
        }

        void Go()
        {
            var s = Picked();
            if (busy || s == null || !Can(s)) return;
            if (gameRunning != null && gameRunning()) { state.Text = T.Get("fail.game"); return; }
            bool maybe = ModTools.Str(s, "fits") == "maybe";
            if (maybe && MessageBox.Show(this, Words(s, here) + " " + T.Get("imp.anyway"), T.Get("imp.title"),
                                         MessageBoxButtons.YesNo, MessageBoxIcon.None) != DialogResult.Yes) return;
            busy = copying = true; Draw();
            state.Text = T.Get("sp.working");
            var args = new List<string> { Tool(P), "--json", "--title", ModTools.Str(s, "title"), "--name", T.Get("imp.name") };
            if (ModTools.Str(s, "user") != "") { args.Add("--user"); args.Add(ModTools.Str(s, "user")); }
            if (maybe) args.Add("--anyway");
            args.Add("--"); args.Add("bring"); args.Add(ModTools.Str(s, "root"));
            ModTools.Run(this, P, args, delegate (int code, string o, string e)
            {
                busy = copying = false;
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok")) { Draw(); state.Text = Why(r, o, e); return; }
                Done = string.Format(T.Get("imp.done"), ModTools.Str(r, "from"));
                list.SelectedItems.Clear();
                Draw();
                state.Text = Done;
            });
        }

        static string Why(Dictionary<string, object> r, string o, string e)
        {
            string w = ModTools.Str(r, "why");
            if (w == "changed" || w == "differs" || w == "nothing") return T.Get("imp." + (w == "nothing" ? "nosave" : w));
            return SaveProfiles.Why(r, o, e);
        }
    }
}
