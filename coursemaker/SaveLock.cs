// GT5 Course Maker: one program at a time changes a save.
// GT5 Course Maker and the install's helpers (GT5\scripts\course_tracks.py and ghosts.py, which the launcher's
// Tracks and Ghosts windows run) lock the first byte of <USRDIR>\save_tools.lock while they write to that save.
// A helper this program runs while it holds the lock is told so (GT5_SAVE_LOCK_HELD) and goes ahead.
using System;
using System.Collections.Generic;
using System.IO;
using System.Threading;

namespace Gt5CourseMaker
{
    sealed class SaveLock : IDisposable
    {
        public const string FileName = "save_tools.lock";
        const int WaitMs = 20000;   // as the helpers wait
        static readonly Dictionary<string, SaveLock> held = new Dictionary<string, SaveLock>(StringComparer.OrdinalIgnoreCase);

        readonly string path;
        FileStream fs;
        int uses = 1;

        SaveLock(string path, FileStream fs) { this.path = path; this.fs = fs; }

        static string PathFor(string usrDir) { return Path.GetFullPath(Path.Combine(usrDir, FileName)); }

        // Waits up to 20 s for another program to finish; then a plain IOException (nothing has been changed yet).
        public static SaveLock Take(string usrDir)
        {
            string p = PathFor(usrDir);
            lock (held)
            {
                SaveLock l;
                if (held.TryGetValue(p, out l)) { l.uses++; return l; }
            }
            var f = new FileStream(p, FileMode.OpenOrCreate, FileAccess.ReadWrite, FileShare.ReadWrite | FileShare.Delete);
            DateTime until = DateTime.UtcNow.AddMilliseconds(WaitMs);
            while (true)
            {
                try { f.Lock(0, 1); break; }
                catch (IOException)
                {
                    if (DateTime.UtcNow >= until) { f.Dispose(); throw new IOException(S.Get("err.savebusy")); }
                    Thread.Sleep(250);
                }
            }
            var mine = new SaveLock(p, f);
            lock (held) held[p] = mine;
            return mine;
        }

        // The lock file's path when this program holds the lock for that save (for the helpers it runs), else null.
        public static string HeldPath(string usrDir)
        {
            string p = PathFor(usrDir);
            lock (held) return held.ContainsKey(p) ? p : null;
        }

        public void Dispose()
        {
            lock (held)
            {
                if (fs == null || --uses > 0) return;
                held.Remove(path);
            }
            try { fs.Unlock(0, 1); } catch { }
            fs.Dispose();
            fs = null;
        }
    }
}
