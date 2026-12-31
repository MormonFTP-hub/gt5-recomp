// What the game sees of the liveries that are worn: a picture for each car (textures\replace\(Liveries on cars)) and the list of these cars
// (liveries\.cars\worn.txt, read by gt5_modfiles.cpp). Brought up to date after every change and before the game starts, on a thread of its own;
// what is still right stays. A car wears one livery: of two, the one saved last.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Threading;

namespace Gt5Launcher
{
    static class PaintWorn
    {
        public const string Pack = "(Liveries on cars)"; const string Made = "2";      // (another way of making the pictures: all are made again)
        static readonly object gate = new object(); static readonly List<Action> wait = new List<Action>(); static bool on, again;
        static string Folder(Paths p) { return Path.Combine(p.Gt5, "textures", "replace", Pack); }

        class Job { public string Dir, Model, Stamp, File; public PaintCar Car; }
        // Each car with the livery it wears. lost: cars that have to be read from the disc first.
        static List<Job> Jobs(Paths p, List<string> lost)
        {
            var o = new List<Job>(); string root = Path.Combine(p.Gt5, "liveries"), from = null; if (!Directory.Exists(root)) return o; var time = new Dictionary<string, DateTime>(); var best = new Dictionary<string, Job>();
            foreach (string d in Directory.GetDirectories(root))
            {
                string n = Path.GetFileName(d); if (n.StartsWith(".", StringComparison.Ordinal) || n.Equals("off", StringComparison.OrdinalIgnoreCase) || !PaintDoc.Is(d)) continue; var doc = PaintDoc.Read(d); if (doc == null || !PaintCars.Good(doc.Car)) continue;
                var t = File.GetLastWriteTimeUtc(Path.Combine(d, "livery.json")); DateTime had; if (time.TryGetValue(doc.Car, out had) && had >= t) continue; time[doc.Car] = t; best[doc.Car] = new Job { Dir = d, Model = doc.Car, Stamp = n + "|" + t.Ticks };
            }
            foreach (var j in best.Values)
            {
                if (from == null) from = PaintCars.From(p); j.Car = PaintCars.Find(p, j.Model, from); if (j.Car == null) { if (lost != null) lost.Add(j.Model); continue; } if (j.Car.No) continue;
                j.File = j.Car.Picture + "_" + j.Model + ".dds"; j.Stamp = Made + "|" + j.File + "|" + File.GetLastWriteTimeUtc(Path.Combine(j.Car.Dir, "body")).Ticks + "|" + j.Stamp; o.Add(j);
            }
            o.Sort(delegate (Job a, Job b) { return string.CompareOrdinal(a.Model, b.Model); }); return o;
        }
        static string Stamps(Paths p) { return Path.Combine(PaintCars.Root(p), "made.txt"); }
        static string List(Paths p) { return Path.Combine(PaintCars.Root(p), "worn.txt"); }
        static HashSet<string> Read(string f) { var o = new HashSet<string>(StringComparer.Ordinal); try { if (File.Exists(f)) foreach (string l in File.ReadAllLines(f, Encoding.UTF8)) o.Add(l); } catch { } return o; }
        static string Text(Paths p, List<Job> l) { if (l.Count == 0) return ""; var b = new StringBuilder(PaintCars.From(p)).Append('\n'); foreach (var j in l) b.Append(j.Model).Append('\n'); return b.ToString(); }
        static string Had(string f) { try { return File.Exists(f) ? File.ReadAllText(f) : ""; } catch { return ""; } }

        // Something isn't as it should be.
        static bool Due(Paths p)
        {
            var l = Jobs(p, null); var s = Read(Stamps(p)); foreach (var j in l) if (!s.Contains(j.Stamp) || !File.Exists(Path.Combine(Folder(p), j.File))) return true;
            int n = Directory.Exists(Folder(p)) ? Directory.GetFiles(Folder(p)).Length : 0; return n != l.Count || Had(List(p)) != Text(p, l);
        }
        static void Work(Paths p, List<string> lost)
        {
            var l = Jobs(p, lost); var s = Read(Stamps(p)); string to = Folder(p); var keep = new HashSet<string>(StringComparer.OrdinalIgnoreCase); var done = new List<Job>(); if (l.Count > 0) { Directory.CreateDirectory(to); Directory.CreateDirectory(PaintCars.Root(p)); }
            foreach (var j in l)
            {
                string f = Path.Combine(to, j.File); keep.Add(j.File); if (s.Contains(j.Stamp) && File.Exists(f)) { done.Add(j); continue; }
                try
                {
                    var d = PaintDoc.Read(j.Dir); var b = PaintCars.Body(j.Car); if (d == null || b == null) throw new InvalidDataException("the livery or its car can't be read"); d.Fit(new[] { b.Width, b.Height, b.Length });
                    var data = PaintBake.Make(d, b, PaintBake.Side); File.WriteAllBytes(f + ".new", data); if (File.Exists(f)) File.Delete(f); File.Move(f + ".new", f); done.Add(j);
                }
                catch (Exception e) { ProblemReport.Log(p, "livery: " + Path.GetFileName(j.Dir) + " is not on its car: " + e.Message); try { File.Delete(f + ".new"); } catch { } }
            }
            if (Directory.Exists(to)) { foreach (string f in Directory.GetFiles(to)) if (!keep.Contains(Path.GetFileName(f))) try { File.Delete(f); } catch { } if (keep.Count == 0) try { Directory.Delete(to); } catch { } }
            if (l.Count > 0 || File.Exists(Stamps(p))) { var b = new StringBuilder(); foreach (var j in done) b.Append(j.Stamp).Append('\n'); Settings.WriteWhole(Stamps(p), b.ToString()); }
            string text = Text(p, done); if (Had(List(p)) != text) { if (text == "") File.Delete(List(p)); else Settings.WriteWhole(List(p), text); }
        }

        // done: on the window's thread, once everything that was changed until now is in. A car that has to be read from the disc is read, when nothing is in the way.
        public static void Make(Hub A, Action done)
        {
            if (A.Look) return; lock (gate) { if (done != null) wait.Add(done); if (on) { again = true; return; } on = true; again = false; }
            var t = new Thread(delegate ()
            {
                var lost = new List<string>();
                for (;;)
                {
                    lost.Clear(); try { Work(A.P, lost); } catch (Exception e) { ProblemReport.Log(A.P, "livery: " + e.Message); }
                    lock (gate) { if (again) { again = false; continue; } on = false; var all = wait.ToArray(); wait.Clear(); A.Later(delegate { foreach (var x in all) x(); if (lost.Count > 0) Fetch(A, lost); }); break; }
                }
            }) { IsBackground = true, Priority = ThreadPriority.BelowNormal }; t.SetApartmentState(ApartmentState.STA); t.Start();
        }
        static readonly HashSet<string> asked = new HashSet<string>();
        static void Fetch(Hub A, List<string> lost) { lost.RemoveAll(delegate (string m) { return !asked.Add(m); }); if (lost.Count == 0 || A.Busy || A.Game.Up || A.Cars.Pass.On) return; PaintCars.Make(A, lost, delegate { Make(A, null); }); }

        // The game is about to start. true: what is still missing is made now, then it starts.
        static bool once;
        public static bool First(Hub A, Action then)
        {
            if (A.Look || once) { once = false; return false; } try { bool busy; lock (gate) busy = on; if (!busy && !Due(A.P)) return false; } catch { return false; } once = true; Make(A, then); return true;
        }
    }
}
