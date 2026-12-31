// What older versions copied from the disc's data while you played (scripts/disc_copies.py): offered once at a start when it is much, and
// under ? > Folders from then on until it is gone.
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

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

        // Something may be there: a quick look for the game's own marks.
        public bool Any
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

        public void AtStart() { if (!A.Busy && File.Exists(P.Exe) && Noted == "" && Any && ModTools.Ready(P, Tool)) Look(true); }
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
                if (b < 1048576) { Noted = "gone"; if (!atStart) A.Say(T.Get("copies.none")); return; }
                if (atStart && (b < 500e6 || A.Busy || !A.Shell.Resting || A.Game.State != GameState.Idle)) return;      // little, or something else is going on: another start
                if (atStart) Noted = "asked";
                string size = HdTextures.Size(b);
                Ask(size);
            });
        }
        public void Ask(string size) { A.Shell.Ask(string.Format(T.Get("copies.ask"), size), T.Get("copies.why"), T.Get("b.delete"), T.Get("b.keep"), delegate { Delete(size); }, null); }
        void Delete(string size)
        {
            if (!Can()) return;
            var j = new HelperJob { TitleKey = "j.copies", StartKey = "st.prepare", Script = Runner, Log = "disc_copies" };
            j.Args.AddRange(new[] { "-What", "delete" });
            j.Ended = delegate (bool ok) { if (!ok) return; Noted = "gone"; A.Work.Ready = string.Format(T.Get("copies.done"), size); };
            A.Run(j);
        }
    }
}
