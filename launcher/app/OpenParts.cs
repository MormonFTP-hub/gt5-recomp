// The rows that open something of their own.
using System;
using System.Windows;

namespace Gt5Launcher
{
    static class OpenParts
    {
        public static void Open(Hub A, string id)
        {
            if (A.Shell == null) return;
            switch (id)
            {
                case "keys": KeysPart.Open(A); break;
                case "wheel": WheelPart.Open(A); break;
                case "pad": PadPart.Open(A); break;
                case "music": MusicPart.Open(A); break;
                case "version": VersionPart.Open(A); break;
                case "reset": Reset(A); break;
                default: Parts(A, id); break;
            }
        }
        // The parts of a row (settings.toml, place = "parts") in a window as high as they are.
        static void Parts(Hub A, string id)
        {
            var of = Array.Find(SettingsTable.Rows, delegate (SetRow r) { return r.Id == id; }); if (of == null) return;
            var s = A.Shell; var rows = new RowList { Margin = new Thickness(0) }; Action fill = null;
            fill = delegate
            {
                var was = s.Current as Row; string at = was == null ? null : was.Id;
                rows.Children.Clear();
                foreach (var x in A.Rows.Of("parts"))
                {
                    if (x.Of != id) continue;
                    var r = x; Row row = null; Value v = A.Rows.Make(r, delegate { row.Changed = A.Rows.Changed(r); });
                    row = rows.Add(T.Of(r.Name), null, v); row.Id = r.Id; row.Changed = A.Rows.Changed(r); row.Undo = delegate { A.Rows.Undo(r); fill(); };
                    if (r.Id == at) { s.Settle(); s.Put(row, s.ByKeys); }
                }
            };
            fill();
            if (rows.Children.Count > 0) s.Sheet2(T.Of(of.Name), rows, 760, -600, null);
        }
        // Every row as it comes. A wheel's or controller's own file keeps its buttons; what a row of Settings shows from it goes back too.
        static void Reset(Hub A)
        {
            foreach (var r in SettingsTable.Rows) if (r.Key != "" && Settings.Resets(r.Key)) A.Controls.Take(r.Key, "");
            A.S.Reset(); A.Care.Values(false); A.Save(); A.Shell.RefreshAll();
        }
    }
}
