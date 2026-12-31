// A car of the player's own: a folder in GT5\mods with a car.txt (gt5_owncar.h reads it), a mod.json for its switch, and what the player
// adds: thumb.png, badge.png, body.glb. It begins as a car of the game; what isn't filled in stays that car's.
using System;
using System.Collections.Generic;
using System.IO;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // car.txt: "key = value" lines. What the player wrote by hand stays, in its place.
    class CarText
    {
        readonly string file; readonly List<string> lines = new List<string>(); string bad;
        public CarText(string dir) { file = Path.Combine(dir, "car.txt"); bad = Read(); }
        // null when it is read (or there is none), else why not: then nothing here writes over it.
        string Read()
        {
            for (int i = 0; ; i++)
                try { lines.Clear(); if (File.Exists(file)) lines.AddRange(File.ReadAllLines(file, Encoding.UTF8)); return null; }
                catch (Exception e) { if (i >= 3) return e.Message; Thread.Sleep(40); }
        }
        static string KeyOf(string line) { int q = line.IndexOf('='); return q < 0 || line.TrimStart().StartsWith("#", StringComparison.Ordinal) ? "" : line.Substring(0, q).Trim().ToLowerInvariant(); }
        public string Get(string key) { string v = ""; foreach (string l in lines) if (KeyOf(l) == key) { string s = l.Substring(l.IndexOf('=') + 1).Trim(); if (s != "") v = s; } return v; }
        // null when it is written, else why not.
        public string Set(string key, string value)
        {
            if (bad != null && (bad = Read()) != null) return bad;
            string s = Regex.Replace(value ?? "", "[\0-\x1f]+", " ").Trim(); int at = lines.FindIndex(delegate (string l) { return KeyOf(l) == key; }); lines.RemoveAll(delegate (string l) { return KeyOf(l) == key; });
            if (s != "") lines.Insert(at < 0 || at > lines.Count ? lines.Count : at, key + " = " + s);
            try { Settings.WriteWhole(file, string.Join("\r\n", lines.ToArray()) + "\r\n"); return null; } catch (Exception e) { return e.Message; }
        }
    }

    static class OwnCars
    {
        const string Pictures = "*.png;*.jpg;*.jpeg;*.bmp";
        public static bool May() { return File.Exists(Path.Combine(Environment.SystemDirectory, "winsqlite3.dll")); }       // the game keeps the save with it (gt5_owncar_save.h)
        public static bool Is(string dir) { return File.Exists(Path.Combine(dir, "car.txt")); }
        public static bool Theirs(Car c) { return !c.Label.StartsWith("own_", StringComparison.Ordinal); }                  // a car of the game's

        static List<ModInfo> All(Hub A) { return A.Mods.List().FindAll(delegate (ModInfo m) { return Is(m.Dir); }); }
        // Where the game's side keeps what it made for a car (gt5_owncar.h, plain_id): GT5\owncars\<the car's id>.
        static string Made(string dir) { string id = new CarText(dir).Get("id"); return Path.Combine(Path.GetDirectoryName(Path.GetDirectoryName(dir)), "owncars", PlainId(id == "" ? Path.GetFileName(dir) : id)); }
        static uint Hash(string s) { uint h = 2166136261; foreach (byte c in Encoding.UTF8.GetBytes(s)) h = unchecked((h ^ c) * 16777619); return h; }
        internal static string PlainId(string s)
        {
            string o = Regex.Replace(s, "[A-Z]", delegate (Match m) { return m.Value.ToLowerInvariant(); }); o = Regex.Replace(o, "[^a-z0-9]+", "_").Trim('_');
            if (o == "") o = "c" + Hash(s).ToString("x8");
            o = Regex.Replace(o, "(?<=.)_([0-9][0-9])$", "$1");
            if (o.Length > 24) o = o.Substring(0, 18) + (Hash(o) & 0xFFFFFF).ToString("x6");
            return Regex.IsMatch(o, "^(con|aux|nul|prn|com[0-9]|lpt[0-9])$") ? o + "_car" : o;
        }
        // The car's own picture, or the one drawn from its body.glb.
        public static string Picture(string dir)
        {
            try { string f = Path.Combine(dir, "thumb.png"); if (File.Exists(f)) return f; if (!Is(dir)) return null; f = Path.Combine(Made(dir), "thumb.png"); return File.Exists(f) ? f : null; } catch { return null; }
        }
        public static BitmapSource Thumb(string dir)
        {
            string f = Picture(dir); if (f == null) return null;
            try { using (var m = new MemoryStream(File.ReadAllBytes(f))) { var i = new BitmapImage(); i.BeginInit(); i.CacheOption = BitmapCacheOption.OnLoad; i.DecodePixelWidth = 672; i.StreamSource = m; i.EndInit(); i.Freeze(); return i; } } catch { return null; }
        }

        public static void Show(Shell s, Action<string> shot)
        {
            Open(s); shot("owncars"); s.CloseAll(); var c = s.A.Cars.Of("s14_silvia_qs_aero_96") ?? (s.A.Cars.List().Count > 0 ? s.A.Cars.List()[0] : null);
            if (c != null) { Sheet(s, null, "", c.Label, delegate { }); shot("owncar_one"); s.CloseAll(); }
        }

        public static void Open(Shell s)
        {
            var A = s.A; A.Cars.Want(); Layer l = null; string title = T.Get("g.owncar"); Action change = null;
            if (A.Cars.List().Count == 0) { l = s.Sheet2(title, A.Cars.None(s, delegate { s.Close(l); Open(s); }), 1048, 640, null); return; }
            var p = new StackPanel { Margin = new Thickness(4, 0, 12, 20) }; var place = new Grid();
            Action fill = delegate
            {
                int mark = Kept.Of(s, p); p.Children.Clear(); place.Children.Clear(); var all = All(A); Action make = delegate { New(s, change); };
                if (all.Count == 0) { place.Children.Add(new Nothing(T.Get("oc.none"), new Btn(T.Get("oc.new"), Look2.Main, make), "owncar", new Btn(T.Get("m.add"), Look2.Plain, delegate { Add(A, change); }))); s.Settle(); s.PutFirst(place); return; }
                var top = new Grid { Margin = new Thickness(0, 0, 0, 14) }; top.Children.Add(CarCard.Head(T.Get("es.yours"))); var two = new StackPanel { Orientation = Orientation.Horizontal, HorizontalAlignment = HorizontalAlignment.Right }; two.Children.Add(new Btn(T.Get("m.add"), Look2.Plain, delegate { Add(A, change); }) { Margin = new Thickness(0, 0, 8, 0) }); two.Children.Add(new Btn(T.Get("oc.new"), Look2.Main, make)); top.Children.Add(two); p.Children.Add(top);
                var w = new WrapPanel(); p.Children.Add(w); foreach (var x in all) w.Children.Add(One(s, x, change)); place.Children.Add(new Scroll(p)); s.Settle(); Kept.Back(s, p, mark);
            };
            change = fill; fill(); s.Sheet2(title, place, 1048, 640, null); s.PutFirst(place);
        }
        static CarCard One(Shell s, ModInfo m, Action again)
        {
            var A = s.A; var t = new CarText(m.Dir); string name = t.Get("name"), donor = t.Get("donor"); var c = A.Cars.Of(donor); if (name == "") name = m.Folder;
            double kg = c == null ? 0 : CarMod.After(c.Kg, t.Get("weight")), ps = c == null ? 0 : CarMod.After((A.Cars.Of(t.Get("engine")) ?? c).Ps, t.Get("power"));
            var card = new CarCard(A.P, new CarGrid.Item { C = c, Pic = Thumb(m.Dir), Name = name, Corner = A.Mods.IsOn(m) ? "" : T.Get("off"), Under = ps > 0 && kg > 0 ? CarLook.Num(ps) + " PS  \u00b7  " + CarLook.Num(kg) + " kg" : donor }, delegate { Edit(s, m, again); });
            card.Menu = delegate
            {
                var e = new List<Entry>(); if (Mods.CanShare(m)) e.Add(new Entry(T.Get("b.share"), delegate { A.Mods.Share(m); }));
                e.Add(new Entry(T.Get("b.folder"), delegate { A.OpenFolder(m.Dir); })); e.Add(new Entry(T.Get("b.remove"), delegate { Remove(s, m, name, c, again); })); return e.ToArray();
            };
            return card;
        }
        // A car somebody shared: the zip the menu's Share makes.
        static void Add(Hub A, Action again) { if (A.Look) return; string f = Files2.One("Zip|*.zip"); if (f != null) A.Mods.Add(f, again); }
        static void Remove(Shell s, ModInfo m, string name, Car donor, Action again)
        {
            s.Ask(string.Format(T.Get("sure.remove"), name), string.Format(T.Get("oc.gone"), donor == null ? "" : donor.Full), T.Get("b.remove"), T.Get("b.cancel"), delegate { string why = s.A.Mods.Remove(m); if (why != null) s.A.Say(why); again(); }, null);
        }

        // The car it begins as, then its folder. Four letters at the end: two players' cars never have the same one.
        static void New(Shell s, Action again)
        {
            CarBook.Open(s, T.Get("oc.from"), Theirs, delegate (Car c)
            {
                if (s.A.Look) return;
                string part = Regex.Replace(c.Label.ToLowerInvariant(), "[^a-z0-9]+", "-").Trim('-'); if (part.Length > 12) part = part.Substring(0, 12).Trim('-');
                string id = "car-" + part + "-" + Guid.NewGuid().ToString("N").Substring(0, 4), dir = Path.Combine(s.A.P.Mods, id), why;
                try
                {
                    Directory.CreateDirectory(dir); var t = new CarText(dir); why = t.Set("donor", c.Label) ?? t.Set("name", T.Get("oc.mine"));
                    var d = new Dictionary<string, object> { { "name", id }, { "title", T.Get("oc.mine") }, { "description", "Made in the launcher." }, { "default", true } };
                    if (why == null) Settings.WriteWhole(Path.Combine(dir, "mod.json"), ModFile.Json(d, 0) + "\n");
                }
                catch (Exception e) { why = e.Message; }
                s.A.Mods.Touch(); again(); if (why != null) { s.A.Say(why); return; }
                var m = s.A.Mods.List().Find(delegate (ModInfo x) { return x.Folder == id; }); if (m != null) Edit(s, m, again);
            });
        }
        public static void Edit(Shell s, ModInfo m, Action again) { Sheet(s, m, m.Dir, new CarText(m.Dir).Get("donor"), again); }

        static void Sheet(Shell s, ModInfo m, string dir, string donor, Action again)
        {
            var A = s.A; var c = A.Cars.Of(donor); var t = new CarText(dir); var w = new CarFile(s, c);
            Action<string, string> set = delegate (string k, string v) { if (A.Look || v == t.Get(k)) return; string why = t.Set(k, v); if (why != null) A.Say(why); if (k == "name") Title(A, dir, v); };
            w.Fill = delegate
            {
                var own = Thumb(dir); if (own != null) { var b = (Border)w.Left.Children[0]; b.Child = new Image { Source = own, Stretch = Stretch.Uniform }; RenderOptions.SetBitmapScalingMode(b.Child, BitmapScalingMode.HighQuality); }
                w.Under(string.Format(T.Get("oc.begins"), c == null ? donor : c.Full)); var e = A.Cars.Of(t.Get("engine")) ?? c;
                if (c != null && c.Ps > 0 && c.Kg > 0)
                {
                    double ps = CarMod.After(e.Ps, t.Get("power")), nm = CarMod.After(e.Ps > 0 ? e.Kgfm * ps / e.Ps : e.Kgfm, t.Get("torque")), kg = CarMod.After(c.Kg, t.Get("weight")); var g = w.Figures();
                    g.Children.Add(CarLook.Change(c.Ps, ps, "PS", CarMod.Short("cs.power"), false)); g.Children.Add(CarLook.Change(c.Kgfm, nm, "kgfm", CarMod.Short("cs.torque"), false)); g.Children.Add(CarLook.Change(c.Kg, kg, "kg", CarMod.Short("cs.weight"), true));
                    if (kg > 0) w.Left.Children.Add(CarMod.LikeRow(A, ps * 1000 / kg, ""));
                }
                Func<string, string, int, FieldValue> words = delegate (string k, string hint, int most) { return RowList.Typed(t.Get(k), hint, most, delegate (string v) { set(k, v); return true; }); };
                w.Rows.Add(T.Get("rm.name"), null, words("name", "", 60)); w.Rows.Add(T.Get("oc.maker"), null, words("maker", c == null ? "" : c.Maker, 40));
                w.Rows.Add(T.Get("sl.year"), null, RowList.Typed(t.Get("year"), c == null || c.Year == 0 ? "" : c.Year.ToString(), 4, delegate (string v) { int n; if (v.Trim() != "" && (!int.TryParse(v, out n) || n < 1800 || n > 2200)) return false; set("year", v); return true; }));
                Action<string, string, double, double> figure = delegate (string k, string label, double now, double most)
                {
                    w.Rows.Add(T.Get(label), null, CarMod.Typed(A, t.Get(k), now > 0 ? CarLook.Num(now) : T.Get("original"), delegate (string v) { if (v == t.Get(k)) return; set(k, v); A.Later(w.Again); }, most));
                };
                figure("price", "cs.price", c == null ? 0 : c.Price, 20000000); figure("power", "cs.power", e == null ? 0 : e.Ps, 65535); figure("torque", "cs.torque", e == null ? 0 : e.Kgfm, 0); figure("weight", "cs.weight", c == null ? 0 : c.Kg, 65535);
                Action<string> engine = delegate (string label)
                {
                    string old = t.Get("engine");      // the weight and the balance go with the engine, unless they are the player's own
                    foreach (string f in new[] { "weight", "front_weight" }) { string v = t.Get(f); if (old == "" ? v == "" : v != "" && v == EngineSwaps.With(c, A.Cars.Of(old), f)) set(f, EngineSwaps.With(c, A.Cars.Of(label), f)); }
                    set("engine", label); set("gearbox", label); set("engine_sound", label); A.Later(w.Again);
                };
                string from = t.Get("engine");
                w.Rows.Add(T.Get("es.donor"), null, new Goes(delegate
                {
                    Action pick = delegate { CarBook.Open(s, T.Get("es.whose"), delegate (Car x) { return Theirs(x) && x.Label != donor && x.Ps > 0; }, delegate (Car x) { engine(x.Label); }); };
                    if (from == "") pick(); else s.Ask(A.Cars.Name(from), null, T.Get("es.other"), T.Get("es.sound.own"), pick, delegate { engine(""); });
                }, from == "" ? T.Get("original") : A.Cars.Name(from)));
                w.Rows.Add(T.Get("oc.thumb"), null, FileRow(A, w, dir, "thumb.png")); w.Rows.Add(T.Get("oc.badge"), null, FileRow(A, w, dir, "badge.png"));
                w.Rows.Add(T.Get("oc.body"), Why(dir), FileRow(A, w, dir, "body.glb"));
                if (m != null) { var on = new OnOff(A.Mods.IsOn(m), T.Get("on"), T.Get("off")); on.S.Changed += delegate (bool v) { A.Mods.Set(m, v); }; w.Rows.Add(T.Get("oc.on"), null, on); }
            };
            w.Open(T.Get("g.owncar"), delegate { A.Mods.Touch(); again(); });
        }
        // Why the game's side could not take body.glb (gt5_owncar.cpp writes it); null: nothing is wrong, or it isn't known yet.
        static string Why(string dir)
        {
            try
            {
                string f = Path.Combine(Made(dir), "why.txt"), body = Path.Combine(dir, "body.glb");
                if (!File.Exists(body) || !File.Exists(f) || File.GetLastWriteTimeUtc(f) < File.GetLastWriteTimeUtc(body)) return null; string line = File.ReadAllLines(f, Encoding.UTF8)[0].Trim(); return line == "" ? null : line;
            }
            catch { return null; }
        }
        static Value FileRow(Hub A, CarFile w, string dir, string name)
        {
            string at = Path.Combine(dir, name); bool there = dir != "" && File.Exists(at), model = name == "body.glb"; var l = new List<Btn>();
            l.Add(new Btn(T.Get(there ? "oc.other" : "oc.file"), Look2.Plain, delegate
            {
                if (A.Look) return; string f = Files2.One(model ? T.Get("oc.body") + "|*.glb" : T.Get("op.picture") + "|" + Pictures); if (f == null) return;
                try { if (model) { if (!Path.GetFullPath(f).Equals(Path.GetFullPath(at), StringComparison.OrdinalIgnoreCase)) File.Copy(f, at, true); File.SetLastWriteTimeUtc(at, DateTime.UtcNow); } else Png(f, at); A.Say(T.Get("f.restart")); } catch (Exception e) { A.Say(e.Message); }
                A.Later(w.Again);
            }));
            if (there) l.Add(new Btn(T.Get("b.remove"), Look2.Plain, delegate { try { File.Delete(at); } catch (Exception e) { A.Say(e.Message); } A.Later(w.Again); }));
            return new Buttons(l.ToArray());
        }
        // Any picture as a PNG of a sane size.
        static void Png(string from, string to)
        {
            BitmapSource b; using (var m = new MemoryStream(File.ReadAllBytes(from))) b = BitmapFrame.Create(m, BitmapCreateOptions.None, BitmapCacheOption.OnLoad);
            double most = Math.Max(b.PixelWidth, b.PixelHeight); if (most > 768) b = new TransformedBitmap(b, new ScaleTransform(768 / most, 768 / most)); b = new FormatConvertedBitmap(b, PixelFormats.Bgra32, null, 0);
            var e = new PngBitmapEncoder(); e.Frames.Add(BitmapFrame.Create(b)); using (var o = new MemoryStream()) { e.Save(o); File.WriteAllBytes(to, o.ToArray()); }
        }
        // The list of installed mods shows the car's name.
        static void Title(Hub A, string dir, string name)
        {
            string f = Path.Combine(dir, "mod.json"); try { var d = ModFile.Read(File.ReadAllText(f)); if (d == null) return; d["title"] = name; Settings.WriteWhole(f, ModFile.Json(d, 0) + "\n"); } catch { }
        }
    }
}
