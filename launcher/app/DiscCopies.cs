// What the install holds and the port no longer needs (scripts/disc_copies.py). What older versions copied from the disc's data while you
// played is offered once at a start when it is much; that and the rest (downloads that went in, the disc's own update package, old launchers:
// JohnnyGusta's list) stand under ? > Folders > Free up space until they are gone.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Windows;

namespace Gt5Launcher
{
    class DiscCopies
    {
        readonly Hub A; Paths P { get { return A.P; } }
        public DiscCopies(Hub a) { A = a; }
        string Tool { get { return Path.Combine(P.Gt5, "scripts", "disc_copies.py"); } }
        string Runner { get { return Path.Combine(P.Gt5, "scripts", "disc_copies.ps1"); } }
        string Note { get { return Path.Combine(P.Root, ".gt5", "disc_copies.txt"); } }      // asked, gone
        string Noted { get { try { return File.ReadAllText(Note).Trim(); } catch { return ""; } } set { try { Directory.CreateDirectory(Path.GetDirectoryName(Note)); File.WriteAllText(Note, value); } catch { } } }

        // Something may be there: a quick look, for the game's own marks and by the names.
        public bool Any { get { return P.Root != null && File.Exists(Runner) && (Copied || Rest); } }
        bool Rest
        {
            get { return Has(Path.Combine(P.Root, "downloads", "game-updates"), "*.pkg*") || Has(Path.Combine(P.Root, "downloads", "mods"), "*Master_Mod_*.zip*") || Has(Path.Combine(P.Gt5, "vfs", "PS3_GAME", "INSDIR"), "DATA*.PKG") || Has(P.Root, "GT5*.v*.exe") || Has(P.Root, "GT5*.exe.old*"); }
        }
        static bool Has(string folder, string names) { try { return Directory.Exists(folder) && Directory.EnumerateFiles(folder, names).Any(); } catch { return false; } }
        bool Copied
        {
            get
            {
                if (P.Root == null || A.S.Get("GT5_DISC_COPY") == "1" || Noted == "gone" || !File.Exists(Runner)) return false;
                try
                {
                    foreach (string g in Directory.GetDirectories(Path.Combine(P.Gt5, "hdd0", "game")))
                    {
                        string m = Path.Combine(g, "USRDIR", "PDIPFS_bdmark");
                        if (Directory.Exists(m) && Directory.EnumerateFileSystemEntries(m).Any()) return true;
                    }
                }
                catch { }
                return false;
            }
        }
        bool Can() { return A.Free() && !A.Version.Unfinished("cut"); }

        public void AtStart() { if (!A.Busy && File.Exists(P.Exe) && Noted == "" && Copied && ModTools.Ready(P, Tool)) Look(true); }
        public void Open()
        {
            if (!Can()) return;
            if (!ModTools.Ready(P, Tool)) { A.Say(T.Get("t.missing")); return; }
            Look(false);
        }
        void Look(bool atStart)
        {
            ModTools.Run(null, P, new List<string> { Tool, "look" }, delegate (int code, string o, string e)
            {
                double b; var r = ModTools.Json(o);
                if (r == null || !double.TryParse(ModTools.Str(r, "bytes"), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out b)) { if (!atStart) A.Say(T.Get("e.oops")); return; }
                if (b < 1048576) { Noted = "gone"; b = 0; if (atStart) return; }
                if (!atStart) { object m; r.TryGetValue("more", out m); List(Copied ? b : 0, m as Dictionary<string, object>); return; }
                if (b < 500e6 || A.Busy || !A.Shell.Resting || A.Game.State != GameState.Idle) return;        // little, or something else is going on: another start
                Noted = "asked";
                Ask(HdTextures.Size(b));
            });
        }
        // Each thing with its size; a press asks.
        public void List(double copied, Dictionary<string, object> more)
        {
            var l = new RowList { Margin = new Thickness(0) }; Layer w = null; int n = 0;
            foreach (string id in new[] { "copies", "package", "updates", "mod", "launchers" })
            {
                double b = copied; string what = id;
                if (id != "copies" && !double.TryParse(more == null ? "" : ModTools.Str(more, id), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out b)) continue;
                if (b < 1048576) continue;
                string size = HdTextures.Size(b); n++;
                l.Add(T.Get("sp." + id), null, new Goes(delegate
                {
                    Action go = delegate { A.Shell.Close(w); Delete(what, size); };
                    if (what == "copies") A.Shell.Ask(string.Format(T.Get("copies.ask"), size), T.Get("copies.why"), T.Get("b.delete"), T.Get("b.keep"), go, null);
                    else A.Shell.Ask(T.Get("sp." + what) + ", " + size, what == "launchers" ? null : T.Get("sp." + what + ".l"), T.Get("b.delete"), T.Get("b.keep"), go, null);
                }, size));
            }
            if (n == 0) { A.Say(T.Get("copies.none")); return; }
            w = A.Shell.Sheet2(T.Get("copies"), l, 620, -460, null);
        }
        public void Ask(string size) { A.Shell.Ask(string.Format(T.Get("copies.ask"), size), T.Get("copies.why"), T.Get("b.delete"), T.Get("b.keep"), delegate { Delete("copies", size); }, null); }
        void Delete(string what, string size)
        {
            if (!Can()) return;
            var j = new HelperJob { TitleKey = what == "copies" ? "j.copies" : "j.space", StartKey = "st.prepare", Script = Runner, Log = "disc_copies" };
            j.Args.AddRange(new[] { "-What", "delete" }); if (what != "copies") j.Args.AddRange(new[] { "-Of", what });
            j.Ended = delegate (bool ok) { if (!ok) return; if (what == "copies") Noted = "gone"; A.Work.Ready = string.Format(T.Get("copies.done"), size); };
            A.Run(j);
        }
    }
}
