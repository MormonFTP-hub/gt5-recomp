// GT5 Course Maker: the road the game races, as its track file stores it, and the changes made to it here.
//
// The file keeps the road as rows across it, a few metres apart, each with five points: the outer edge of the
// left verge, the left road edge, the centre, the right road edge and the outer edge of the right verge (left as
// seen in the direction of travel). x and z are flat on the ground, y is the height. On a loop the last row is
// the first one again. Segments group the rows into straights (radius 0) and corners (radius, negative to the
// right); zones mark stretches along the road in metres; section bounds are where the editor's sections meet.
//
// A StoredRoad is never changed once made: each edit makes a new one, so Undo can keep the old ones cheaply.
using System;
using System.Collections.Generic;

namespace Gt5CourseMaker
{
    class RoadSegment { public int Points, Start; public float Radius; public RoadSegment Copy() { return (RoadSegment)MemberwiseClone(); } }
    class RoadZone { public uint Kind; public float Start, End; public RoadZone Copy() { return (RoadZone)MemberwiseClone(); } }

    class StoredRoad
    {
        public float[][] Rows;
        public List<RoadSegment> Segments = new List<RoadSegment>();
        public List<float[]> Vec94 = new List<float[]>();
        public List<float> SectionBounds = new List<float>();
        public List<RoadZone> Zones = new List<RoadZone>();
        public float Length, StartDistance, GoalDistance;
        public uint Flags = 1, Version = PwyFormat.CurrentVersion, ParamVersion = PwyFormat.CurrentVersion, UnknownDc = 1, DateTime;
        public ulong TemplateCode = 0x0000002900000101UL;
        public bool HasParams = true;
        public byte FrameTag = 0x0A, FrameSub = 0x06;
        public byte[] FrameTail = { 0 };
        public byte[] PayloadTail;
        public bool FromPreview;      // built here from the preview: its zones are a stand-in until it replaces a game track
        public bool Edited;           // reshaped by hand here
        public string Circuit;        // built from a real circuit (Circuits.cs): its id, for the OSM credit
        public float[][] LockRows;    // the start/finish stretch's rows as they were before any edit (RoadEdit.Locked)
        public int LockFrom;          // ... from this row on

        public bool Closed { get { return (Flags & 1) != 0; } }
        public int N { get { return Rows.Length; } }

        // A copy that shares the rows (they are never changed in place).
        public StoredRoad Copy()
        {
            var r = (StoredRoad)MemberwiseClone();
            r.Rows = (float[][])Rows.Clone();
            r.Segments = new List<RoadSegment>(); foreach (var s in Segments) r.Segments.Add(s.Copy());
            r.Zones = new List<RoadZone>(); foreach (var z in Zones) r.Zones.Add(z.Copy());
            r.SectionBounds = new List<float>(SectionBounds);
            r.Vec94 = new List<float[]>(Vec94);
            return r;
        }

        public double[] Cumulative()
        {
            var c = new double[N];
            for (int i = 1; i < N; i++)
            {
                double dx = Rows[i][6] - Rows[i - 1][6], dy = Rows[i][7] - Rows[i - 1][7], dz = Rows[i][8] - Rows[i - 1][8];
                c[i] = c[i - 1] + Math.Sqrt(dx * dx + dy * dy + dz * dz);
            }
            return c;
        }
    }

    static class RoadGeometry
    {
        // The stored road as the map, profile and numbers see it (world X = x, Y = -z, so north is up as in the
        // game's own track pictures).
        public static TrackGeometry Build(TrackProject p)
        {
            var r = p.Road;
            int n = r.N;
            var g = new TrackGeometry { Closed = r.Closed, FromRoad = true };
            g.N = n;
            g.X = new double[n]; g.Y = new double[n]; g.Z = new double[n]; g.S = new double[n]; g.K = new double[n];
            g.W = new double[n]; g.Bank = new double[n]; g.Sec = new int[n];
            g.AllocEdges();
            var cum = r.Cumulative();
            for (int i = 0; i < n; i++)
            {
                var row = r.Rows[i];
                g.X[i] = row[6]; g.Y[i] = -row[8]; g.Z[i] = row[7]; g.S[i] = cum[i];
                g.VLX[i] = row[0]; g.VLY[i] = -row[2]; g.LX[i] = row[3]; g.LY[i] = -row[5];
                g.RX[i] = row[9]; g.RY[i] = -row[11]; g.VRX[i] = row[12]; g.VRY[i] = -row[14];
                double ex = row[3] - row[9], ez = row[5] - row[11];
                g.W[i] = Math.Sqrt(ex * ex + ez * ez);
                g.Bank[i] = row[4] - row[10];
            }
            g.Length = n > 0 ? cum[n - 1] : 0;
            // Curvature from the turn between neighbours (signed, + to the left).
            for (int i = 0; i < n; i++)
            {
                int a = Math.Max(0, i - 2), b = Math.Min(n - 1, i + 2);
                if (g.Closed) { a = i - 2; b = i + 2; }
                int ia = Wrap(a, n, g.Closed), im = i, ib = Wrap(b, n, g.Closed);
                double t1 = Math.Atan2(g.Y[im] - g.Y[ia], g.X[im] - g.X[ia]), t2 = Math.Atan2(g.Y[ib] - g.Y[im], g.X[ib] - g.X[im]);
                double dt = Angle(t2 - t1);
                double ds = Dist(g, ia, im) + Dist(g, im, ib);
                g.K[i] = ds > 1e-6 ? dt / (ds / 2) : 0;
            }
            // Sections: the bounds stored with the road; without them, even shares of the length.
            int ns = p.Sections.Count;
            var bounds = new List<double>();
            if (r.SectionBounds.Count == ns - 1) foreach (var f in r.SectionBounds) bounds.Add(f);
            else for (int k = 1; k < ns; k++) bounds.Add(g.Length * k / ns);
            g.SectionStart = new double[ns]; g.SectionEnd = new double[ns];
            for (int k = 0; k < ns; k++)
            {
                g.SectionStart[k] = k == 0 ? 0 : bounds[k - 1];
                g.SectionEnd[k] = k == ns - 1 ? g.Length : bounds[k];
            }
            for (int i = 0, k = 0; i < n; i++)
            {
                while (k < ns - 1 && g.S[i] >= g.SectionEnd[k]) k++;
                g.Sec[i] = k;
            }
            // The game's own corners and straights: its segments.
            var st = g.Stats;
            st.Length = r.Length > 0 ? r.Length : g.Length;
            double zlo = double.MaxValue, zhi = double.MinValue;
            for (int i = 0; i < n; i++) { zlo = Math.Min(zlo, g.Z[i]); zhi = Math.Max(zhi, g.Z[i]); }
            st.HeightDiff = n > 0 ? zhi - zlo : 0;
            st.MinRadius = 0;
            int num = 0;
            foreach (var s in r.Segments)
            {
                int i0 = Math.Max(0, Math.Min(n - 1, s.Start)), i1 = Math.Max(0, Math.Min(n - 1, s.Start + s.Points - 1));
                double len = cum[i1] - cum[i0];
                var pc = new Piece { Arc = s.Radius != 0, Sec = g.Sec[(i0 + i1) / 2], S0 = cum[i0], S1 = cum[i1], R = Math.Abs(s.Radius) };
                g.Pieces.Add(pc);
                if (s.Radius == 0) { st.LongestStraight = Math.Max(st.LongestStraight, len); continue; }
                int mid = (i0 + i1) / 2;
                double turn = 0;
                for (int i = i0 + 1; i < i1; i++)
                    turn += Angle(Math.Atan2(g.Y[i + 1] - g.Y[i], g.X[i + 1] - g.X[i]) - Math.Atan2(g.Y[i] - g.Y[i - 1], g.X[i] - g.X[i - 1]));
                pc.Turn = turn;
                double tx = g.X[Math.Min(n - 1, mid + 1)] - g.X[Math.Max(0, mid - 1)], ty = g.Y[Math.Min(n - 1, mid + 1)] - g.Y[Math.Max(0, mid - 1)];
                double tl = Math.Sqrt(tx * tx + ty * ty);
                if (tl < 1e-9) tl = 1;
                double side = s.Radius > 0 ? -1 : 1;        // outward: away from the inside of the corner
                double R = Math.Abs(s.Radius);
                var c = new Corner
                {
                    Number = ++num, Section = g.Sec[mid], Radius = R, Turn = turn, S = cum[mid], X = g.X[mid], Y = g.Y[mid],
                    OutX = -ty / tl * side, OutY = tx / tl * side, Severity = R < 40 ? 2 : R < 110 ? 1 : 0
                };
                g.Corners.Add(c);
                st.MinRadius = st.MinRadius == 0 ? R : Math.Min(st.MinRadius, R);
            }
            st.Corners = num;
            Generator.FinishChecks(g, p);
            return g;
        }

        static int Wrap(int i, int n, bool closed)
        {
            if (!closed) return Math.Max(0, Math.Min(n - 1, i));
            int m = n - 1;                  // the last row is the first one again
            return ((i % m) + m) % m;
        }
        static double Dist(TrackGeometry g, int a, int b) { double dx = g.X[a] - g.X[b], dy = g.Y[a] - g.Y[b]; return Math.Sqrt(dx * dx + dy * dy); }
        public static double Angle(double a) { while (a > Math.PI) a -= 2 * Math.PI; while (a < -Math.PI) a += 2 * Math.PI; return a; }
    }

    // Reshaping the stored road.
    static class RoadEdit
    {
        // How much a row follows the pull: all of it at the grabbed row, fading to nothing at the brush's reach.
        static double Falloff(double d, double reach) { return d >= reach ? 0 : 0.5 * (1 + Math.Cos(Math.PI * d / reach)); }

        static double Along(double[] cum, int i, int a, bool closed, double L)
        {
            double d = Math.Abs(cum[i] - cum[a]);
            return closed ? Math.Min(d, L - d) : d;
        }

        // ---- the start/finish stretch ------------------------------------------------------------------------
        // The game builds the start gantry, the pits, the tents and the guardrails along them from the start/finish
        // unit (the kind-9 zone) and they don't follow the road: on a road pulled sideways there, a guardrail stood
        // across the lane (wip_v0102\course\VALIDATION.md, track A). So the rows of that stretch stay as they are, and
        // an edit near it reaches no closer than LockGap.
        public const uint StartUnit = 9;
        public const double UnitLength = 800, UnitLine = 299;        // the unit on the game's own tracks: 0..800 m, its line at 299 m
        public const double StartRatio = UnitLine / UnitLength;      // the line's place in the unit, whatever its length
        public const double LockGap = 12, MinReach = 30;             // metres
        public const double P2PStartMin = 250, P2PGoalMargin = 200;   // point to point: start this far in, finish this far before the end

        // The stretch, in metres along the road: false when the road has no start/finish unit.
        public static bool Locked(StoredRoad r, out double from, out double to)
        {
            from = to = 0;
            if (r == null) return false;
            foreach (var z in r.Zones)
                if (z.Kind == StartUnit && z.End > z.Start) { from = z.Start; to = z.End; return true; }
            return false;
        }

        // How far along the road `s` is from the stretch: 0 inside it, MaxValue when there is none.
        public static double ToLocked(StoredRoad r, double s, double L)
        {
            double a, b;
            if (!Locked(r, out a, out b)) return double.MaxValue;
            if (s >= a && s <= b) return 0;
            if (!r.Closed) return s < a ? a - s : s - b;
            double ahead = ((a - s) % L + L) % L, behind = ((s - b) % L + L) % L;   // the loop's last row is its first
            return Math.Min(ahead, behind);
        }

        // The reach an edit at row `at` may have: short of the stretch, 0 (no edit) on it or too close to it.
        public static double ReachAt(StoredRoad r, int at, double reach)
        {
            if (r == null || r.N < 2) return reach;
            var cum = r.Cumulative();
            double gap = ToLocked(r, cum[Math.Max(0, Math.Min(r.N - 1, at))], cum[r.N - 1]);
            if (gap == double.MaxValue) return reach;
            double most = gap - LockGap;
            if (most < MinReach) return 0;
            return Math.Min(reach, most);
        }

        // The stretch's rows as they are now, kept with the road so Check can tell if anything moved them.
        public static void Snapshot(StoredRoad from, StoredRoad into)
        {
            double a, b;
            into.LockRows = null; into.LockFrom = 0;
            if (from.N < 2 || !Locked(from, out a, out b)) return;
            var cum = from.Cumulative();
            int i0 = 0, i1 = from.N - 1;
            while (i0 < from.N - 1 && cum[i0] < a) i0++;
            while (i1 > 0 && cum[i1] > b) i1--;
            if (i1 < i0) return;
            into.LockFrom = i0;
            into.LockRows = new float[i1 - i0 + 1][];
            Array.Copy(from.Rows, i0, into.LockRows, 0, into.LockRows.Length);
        }

        static StoredRoad KeepLock(StoredRoad before, StoredRoad r)
        {
            if (before.LockRows == null) Snapshot(before, r);
            return r;
        }

        // Pull the road at row `at` by (dx, dy) on the map (metres; y up on the map is -z in the game).
        public static StoredRoad Pull(StoredRoad b, int at, double dx, double dy, double reach)
        {
            reach = ReachAt(b, at, reach);
            if (reach <= 0) return b;
            int n = b.N;
            var cum = b.Cumulative();
            double L = cum[n - 1];
            var centre = new double[n][];
            var touched = new bool[n];
            for (int i = 0; i < n; i++)
            {
                var row = b.Rows[i];
                double w = Falloff(Along(cum, i, at, b.Closed, L), reach);
                centre[i] = new double[] { row[6] + dx * w, row[7], row[8] - dy * w };
                touched[i] = w > 0;
            }
            if (b.Closed) { centre[n - 1] = centre[0]; touched[n - 1] = touched[0]; }
            return KeepLock(b, Finish(b, Recentre(b, centre, touched)));
        }

        // Raise or lower the road at row `at` by dz metres.
        public static StoredRoad Lift(StoredRoad b, int at, double dz, double reach)
        {
            reach = ReachAt(b, at, reach);
            if (reach <= 0) return b;
            int n = b.N;
            var cum = b.Cumulative();
            double L = cum[n - 1];
            var r = b.Copy();
            for (int i = 0; i < n; i++)
            {
                double w = Falloff(Along(cum, i, at, b.Closed, L), reach);
                if (w <= 0) continue;
                var row = (float[])b.Rows[i].Clone();
                for (int k = 0; k < 5; k++) row[3 * k + 1] = (float)(row[3 * k + 1] + dz * w);
                r.Rows[i] = row;
            }
            if (b.Closed) r.Rows[n - 1] = r.Rows[0];
            r.Edited = true;
            return KeepLock(b, Finish(b, r));
        }

        // Even out the bends near row `at`: each centre point moves part of the way to the middle of its neighbours.
        public static StoredRoad Smooth(StoredRoad b, int at, double reach, double strength)
        {
            reach = ReachAt(b, at, reach);
            if (reach <= 0) return b;
            int n = b.N;
            var cum = b.Cumulative();
            double L = cum[n - 1];
            var centre = new double[n][];
            var touched = new bool[n];
            for (int i = 0; i < n; i++)
            {
                var row = b.Rows[i];
                centre[i] = new double[] { row[6], row[7], row[8] };
                double w = Falloff(Along(cum, i, at, b.Closed, L), reach) * strength;
                if (w <= 0 || (!b.Closed && (i == 0 || i == n - 1))) continue;
                var a = b.Rows[Prev(i, n, b.Closed)]; var c = b.Rows[Next(i, n, b.Closed)];
                double mx = (a[6] + c[6]) / 2, my = (a[7] + c[7]) / 2, mz = (a[8] + c[8]) / 2;
                centre[i] = new double[] { row[6] + (mx - row[6]) * w, row[7] + (my - row[7]) * w, row[8] + (mz - row[8]) * w };
                touched[i] = true;
            }
            if (b.Closed) { centre[n - 1] = centre[0]; touched[n - 1] = touched[0]; }
            return KeepLock(b, Finish(b, Recentre(b, centre, touched)));
        }

        static int Prev(int i, int n, bool closed) { return i > 0 ? i - 1 : (closed ? n - 2 : 0); }
        static int Next(int i, int n, bool closed) { return i < n - 1 ? i + 1 : (closed ? 1 : n - 1); }

        // New centre points: the other four points of each row follow, at the same distances across the road and
        // the same heights relative to the centre, square to the new direction (the game's rows are square to it).
        static StoredRoad Recentre(StoredRoad b, double[][] centre, bool[] touched)
        {
            int n = b.N;
            var r = b.Copy();
            for (int i = 0; i < n; i++)
            {
                bool near = touched[i] || touched[Prev(i, n, b.Closed)] || touched[Next(i, n, b.Closed)];
                if (!near) continue;
                var o = b.Rows[i];
                var pa = b.Rows[Prev(i, n, b.Closed)]; var pb = b.Rows[Next(i, n, b.Closed)];
                var ca = centre[Prev(i, n, b.Closed)]; var cb = centre[Next(i, n, b.Closed)];
                double otx = pb[6] - pa[6], otz = pb[8] - pa[8], ol = Math.Sqrt(otx * otx + otz * otz);
                if (ol < 1e-9) { otx = 1; otz = 0; ol = 1; }
                otx /= ol; otz /= ol;
                double tx = cb[0] - ca[0], tz = cb[2] - ca[2], tl = Math.Sqrt(tx * tx + tz * tz);
                if (tl < 1e-9) { tx = otx; tz = otz; tl = 1; } else { tx /= tl; tz /= tl; }
                double onx = -otz, onz = otx, nx = -tz, nz = tx;
                var row = new float[15];
                var c = centre[i];
                for (int k = 0; k < 5; k++)
                {
                    double vx = o[3 * k] - o[6], vz = o[3 * k + 2] - o[8], dyk = o[3 * k + 1] - o[7];
                    double across = vx * onx + vz * onz, along = vx * otx + vz * otz;
                    row[3 * k] = (float)(c[0] + nx * across + tx * along);
                    row[3 * k + 1] = (float)(c[1] + dyk);
                    row[3 * k + 2] = (float)(c[2] + nz * across + tz * along);
                }
                r.Rows[i] = row;
            }
            if (b.Closed) r.Rows[n - 1] = r.Rows[0];
            r.Edited = true;
            return r;
        }

        // After a change: the length, the start and finish, the section bounds and the zones follow the rows they
        // were at; the segments' radii are measured again where the road moved.
        static StoredRoad Finish(StoredRoad before, StoredRoad r)
        {
            int n = r.N;
            var c0 = before.Cumulative(); var c1 = r.Cumulative();
            double L0 = c0[n - 1], L1 = c1[n - 1];
            Func<double, double> map = delegate(double m)
            {
                double extra = 0;
                if (r.Closed && m > L0) { m -= L0; extra = L1; }
                if (m <= 0) return extra + m;
                int lo = 0, hi = n - 1;
                if (m >= L0) return extra + L1 + (m - L0);
                while (hi - lo > 1) { int mid = (lo + hi) / 2; if (c0[mid] <= m) lo = mid; else hi = mid; }
                double f = c0[hi] > c0[lo] ? (m - c0[lo]) / (c0[hi] - c0[lo]) : 0;
                return extra + c1[lo] + f * (c1[hi] - c1[lo]);
            };
            r.Length = (float)L1;
            r.StartDistance = (float)map(before.StartDistance);
            r.GoalDistance = (float)map(before.GoalDistance);
            if (!r.Closed && before.GoalDistance >= L0 - 0.01) r.GoalDistance = (float)L1;
            for (int i = 0; i < r.SectionBounds.Count; i++) r.SectionBounds[i] = (float)map(before.SectionBounds[i]);
            for (int i = 0; i < r.Zones.Count; i++) { r.Zones[i].Start = (float)map(before.Zones[i].Start); r.Zones[i].End = (float)map(before.Zones[i].End); }
            foreach (var s in r.Segments)
            {
                int i0 = Math.Max(0, s.Start), i1 = Math.Min(n - 1, s.Start + s.Points - 1);
                bool moved = false;
                for (int i = i0; i <= i1 && !moved; i++) if (!ReferenceEquals(r.Rows[i], before.Rows[i])) moved = true;
                if (!moved) continue;
                double turn = 0;
                for (int i = i0 + 1; i < i1; i++)
                {
                    var a = r.Rows[i - 1]; var m = r.Rows[i]; var c = r.Rows[i + 1];
                    // In map terms (y up = -z): + is a left turn.
                    double t1 = Math.Atan2(-(m[8] - a[8]), m[6] - a[6]), t2 = Math.Atan2(-(c[8] - m[8]), c[6] - m[6]);
                    turn += RoadGeometry.Angle(t2 - t1);
                }
                double len = c1[i1] - c1[i0];
                if (s.Radius == 0 && Math.Abs(turn) < 0.26) continue;          // still a straight
                if (Math.Abs(turn) < 0.03) { s.Radius = 0; continue; }
                s.Radius = (float)(len / turn);                                 // left turns positive, as the game's
            }
            return r;
        }

        // ---- a road made from the preview -----------------------------------------------------------------------
        // Rows about 4 m apart on straights and 2 m in corners, as the game spaces its own; 3 m verges; corners lean
        // in by the section's banking. Zones are made in the pattern the game's own tracks show until the track
        // replaces a game track, whose zones it then takes.
        public static StoredRoad FromPreview(TrackGeometry g, TrackProject p)
        {
            var pieces = new List<Piece>(g.Pieces);
            double lead = 0;
            if (g.Closed && pieces.Count > 1 && !pieces[pieces.Count - 1].Arc)
            {
                // Begin where the straight through the start line begins, so the start sits on it.
                var last = pieces[pieces.Count - 1];
                pieces.RemoveAt(pieces.Count - 1); pieces.Insert(0, last);
                lead = last.S1 - last.S0;
            }
            var rows = new List<float[]>();
            var segs = new List<RoadSegment>();
            double s = 0;
            RoadSegment cur = null;
            for (int pi = 0; pi < pieces.Count; pi++)
            {
                var pc = pieces[pi];
                double len = pc.S1 - pc.S0;
                int steps = Math.Max(1, (int)Math.Round(len / (pc.Arc ? 2.0 : 4.0)));
                bool newSeg = cur == null || pc.Arc || (cur.Radius != 0);
                if (newSeg)
                {
                    cur = new RoadSegment { Start = Math.Max(0, rows.Count - 1), Points = rows.Count == 0 ? 0 : 1, Radius = pc.Arc ? (float)(Math.Sign(pc.Turn) * pc.R) : 0f };
                    segs.Add(cur);
                }
                var sec = p.Sections[Math.Min(p.Sections.Count - 1, pc.Sec)];
                double width = Limits.WidthMetres(sec.Width);
                for (int k = (rows.Count == 0 ? 0 : 1); k <= steps; k++)
                {
                    double u = (double)k / steps, x, y, tx, ty;
                    if (pc.Arc)
                    {
                        double ang = pc.A0 + pc.Turn * u;
                        x = pc.Cx + pc.R * Math.Cos(ang); y = pc.Cy + pc.R * Math.Sin(ang);
                        double sg = Math.Sign(pc.Turn);
                        tx = -Math.Sin(ang) * sg; ty = Math.Cos(ang) * sg;
                    }
                    else
                    {
                        x = pc.Ax + (pc.Bx - pc.Ax) * u; y = pc.Ay + (pc.By - pc.Ay) * u;
                        double l = Math.Sqrt((pc.Bx - pc.Ax) * (pc.Bx - pc.Ax) + (pc.By - pc.Ay) * (pc.By - pc.Ay));
                        tx = (pc.Bx - pc.Ax) / l; ty = (pc.By - pc.Ay) / l;
                    }
                    double along = g.Closed ? (pc.S0 + len * u) % Math.Max(1e-6, g.Length) : Math.Min(pc.S0 + len * u, g.Length);
                    double z = g.Z[g.IndexAt(along)];
                    double nx = -ty, ny = tx;                       // left of the direction of travel
                    double lean = pc.Arc ? sec.Bank * Math.Min(1, 150 / Math.Max(1, pc.R)) * 4 * Math.PI / 180 : 0;
                    double turnSign = pc.Arc ? Math.Sign(pc.Turn) : 0;
                    var row = new float[15];
                    double[] off = { width / 2 + 3, width / 2, 0, -width / 2, -width / 2 - 3 };
                    for (int q = 0; q < 5; q++)
                    {
                        double px = x + nx * off[q], py = y + ny * off[q];
                        double dz = -turnSign * off[q] * Math.Tan(lean);
                        row[3 * q] = (float)px; row[3 * q + 1] = (float)(z + dz); row[3 * q + 2] = (float)(-py);
                    }
                    rows.Add(row);
                    cur.Points++;
                }
                s += len;
            }
            if (g.Closed) rows[rows.Count - 1] = rows[0];
            var r = new StoredRoad { Rows = rows.ToArray(), Segments = segs, Flags = g.Closed ? 1u : 0u, FromPreview = true,
                                     TemplateCode = Scenery.Find(p.Theme).TemplateCode };
            var cum = r.Cumulative();
            r.Length = (float)cum[r.N - 1];
            r.StartDistance = g.Closed ? (float)lead : 0f;
            r.GoalDistance = g.Closed ? (float)lead : r.Length;
            for (int k = 1; k < p.Sections.Count; k++) r.SectionBounds.Add((float)((g.SectionStart[k] + lead) % Math.Max(1e-6, r.Length)));
            r.SectionBounds.Sort();                         // the game's bounds rise from the start line
            r.DateTime = p.StartDateTime;                   // the game's own tracks keep the start time here too
            PlaceStart(r);
            r.Zones = MakeZones(r, p.Seed);
            Snapshot(r, r);
            return r;
        }

        // The game puts its start gantry on the start/finish unit's line (StartRatio into the kind-9 zone) and counts
        // laps at start_distance, so the two must be one place (VALIDATION.md, track B). Laid out the game's way: a
        // loop's rows begin UnitLine before the start line, as on the game's own tracks; a point-to-point road starts
        // UnitLine in and finishes P2PGoalMargin before its end (a start at 0 with the finish at the very end hangs the
        // game's race load; track C).
        static void PlaceStart(StoredRoad r)
        {
            int n = r.N, m = n - 1;
            if (n < 3) return;
            var cum = r.Cumulative();
            double L = cum[m];
            if (!r.Closed)
            {
                r.StartDistance = (float)Math.Min(UnitLine, L * 0.3);
                r.GoalDistance = (float)Math.Max(r.StartDistance + 1, L - P2PGoalMargin);
                return;
            }
            double S = r.StartDistance;
            Func<double, double> lineFrom = delegate(double c) { return ((S - c) % L + L) % L; };   // the start, seen from a new row 0 at c
            double want = ((S - UnitLine) % L + L) % L;
            int k = 0;
            for (int i = 1; i < m; i++) if (Math.Abs(cum[i] - want) < Math.Abs(cum[k] - want)) k = i;
            // Cut a straight there; never a corner (it would count as two).
            foreach (var sg in r.Segments)
            {
                int a = sg.Start, b = sg.Start + sg.Points - 1;
                if (k <= a || k >= b) continue;
                if (sg.Radius != 0) k = Math.Abs(lineFrom(cum[a]) - UnitLine) <= Math.Abs(lineFrom(cum[b]) - UnitLine) ? a : b;
                break;
            }
            if (k >= m) k = 0;
            if (k == 0) return;
            double c0 = cum[k];
            var rows = new float[n][];
            for (int j = 0; j < m; j++) rows[j] = r.Rows[(k + j) % m];
            rows[m] = rows[0];
            var segs = new List<RoadSegment>();
            foreach (var sg in r.Segments)                  // from row k to the old end ...
            {
                int a = sg.Start, b = sg.Start + sg.Points - 1;
                if (b <= k) continue;
                int a2 = Math.Max(a, k);
                segs.Add(new RoadSegment { Start = a2 - k, Points = b - a2 + 1, Radius = sg.Radius });
            }
            foreach (var sg in r.Segments)                  // ... then from the old start to row k
            {
                int a = sg.Start, b = sg.Start + sg.Points - 1;
                if (a >= k) continue;
                int b2 = Math.Min(b, k);
                segs.Add(new RoadSegment { Start = a + m - k, Points = b2 - a + 1, Radius = sg.Radius });
            }
            r.Rows = rows; r.Segments = segs;
            r.StartDistance = r.GoalDistance = (float)lineFrom(c0);
            for (int i = 0; i < r.SectionBounds.Count; i++)
                r.SectionBounds[i] = (float)Math.Max(1, Math.Min(L - 1, ((r.SectionBounds[i] - c0) % L + L) % L));
            r.SectionBounds.Sort();
        }

        // Zones in the pattern of the game's own tracks: a run of 2..10 stretches over the whole road (9, the
        // start/finish unit, from 0 to where its line falls on the start line; 10 for 100 m around each section bound),
        // then longer and shorter marked stretches, all inside the road.
        public static List<RoadZone> MakeZones(StoredRoad r, uint seed)
        {
            var z = new List<RoadZone>();
            var rng = new Rng(Rng.Mix(seed, 0x2077u));
            double L = r.Length;
            var marks = new List<double[]>();
            foreach (var b in r.SectionBounds) marks.Add(new double[] { b - 50, b + 50 });
            double at = 0;
            double first = r.StartDistance > 1 ? r.StartDistance / StartRatio : Math.Min(UnitLength, L * 0.2);
            first = Math.Min(first, L * 0.45);
            z.Add(new RoadZone { Kind = StartUnit, Start = 0, End = (float)first }); at = first;
            uint[] kinds = { 2, 3, 4, 5, 6, 7, 8 };
            while (at < L - 1)
            {
                double next = at + (rng.Next() < 0.3 ? 97.75 : 195.5);
                foreach (var m in marks)
                    if (m[0] > at + 1 && m[0] < next) next = m[0];
                bool mark = false;
                foreach (var m in marks) if (Math.Abs(m[0] - at) < 0.5) { next = m[1]; mark = true; }
                if (next > L - 40) next = L;
                z.Add(new RoadZone { Kind = mark ? 10u : kinds[(int)(rng.Next() * kinds.Length)], Start = (float)at, End = (float)next });
                at = next;
            }
            for (double s0 = L * 0.18; s0 < L * 0.95; s0 += L * rng.Range(0.12, 0.22))
            {
                double len = rng.Next() < 0.4 ? 400 : 200;
                z.Add(new RoadZone { Kind = 11 + (uint)(rng.Next() * 4), Start = (float)s0, End = (float)Math.Min(L, s0 + len) });
            }
            for (double s0 = L * 0.2; s0 < L * 0.97; s0 += L * rng.Range(0.15, 0.3))
                z.Add(new RoadZone { Kind = 15 + (uint)(rng.Next() * 3), Start = (float)s0, End = (float)Math.Min(L, s0 + 100) });
            return z;
        }

        // A road made here takes on the parts of the game track it replaces that this editor doesn't know the meaning
        // of: its scenery code and the rest. Its zones stay its own, made from its start line: the other track's,
        // stretched to this road, put the game's start gantry 160 m from the timing line and ran past the end of a
        // point-to-point road (VALIDATION.md, tracks B and C).
        public static StoredRoad Adopt(StoredRoad mine, StoredRoad theirs)
        {
            var r = mine.Copy();
            r.TemplateCode = theirs.TemplateCode; r.UnknownDc = theirs.UnknownDc; r.Version = theirs.Version; r.ParamVersion = theirs.ParamVersion;
            r.FrameTag = theirs.FrameTag; r.FrameSub = theirs.FrameSub; r.FrameTail = theirs.FrameTail;
            r.Vec94 = new List<float[]>(theirs.Vec94);
            r.FromPreview = false;
            return r;
        }

        // Just before writing: one section boundary fewer than there are sections (spread evenly along the road if
        // the counts differ). The road's date stays as it is.
        public static StoredRoad ForSave(StoredRoad road, TrackProject p)
        {
            var r = road.Copy();
            int want = Math.Max(0, p.Sections.Count - 1);
            if (r.SectionBounds.Count != want)
            {
                r.SectionBounds = new List<float>();
                for (int k = 1; k <= want; k++) r.SectionBounds.Add((float)(r.Length * k / (want + 1)));
            }
            return r;
        }

        // The game's rules for a stored road (FORMAT.md, "Editing rules for the editor"). Returns plain problems,
        // none when the road is fine.
        public static List<string> Check(StoredRoad r)
        {
            var bad = new List<string>();
            int n = r.Rows == null ? 0 : r.N;
            if (n < 3) { bad.Add(S.Get("rule.rows")); return bad; }
            // every row: five points on one line, square to the road. The road's edges and centre lie on one line;
            // the outer verge points point the same way within a few degrees (the game's own tracks bend them a
            // little where the verge widens).
            int crooked = -1, skew = -1;
            for (int i = 0; i < n && (crooked < 0 || skew < 0); i++)
            {
                var row = r.Rows[i];
                double ax = row[9] - row[3], az = row[11] - row[5], w = Math.Sqrt(ax * ax + az * az);
                if (w < 0.5) { if (crooked < 0) crooked = i; continue; }
                ax /= w; az /= w;
                double mid = Math.Abs((row[6] - row[3]) * az - (row[8] - row[5]) * ax);
                if (mid > Math.Max(0.1, 0.01 * w) && crooked < 0) crooked = i;
                double[] vx = { row[3] - row[0], row[12] - row[9] }, vz = { row[5] - row[2], row[14] - row[11] };
                for (int k = 0; k < 2; k++)
                {
                    double vl = Math.Sqrt(vx[k] * vx[k] + vz[k] * vz[k]);
                    if (vl > 0.05 && Math.Abs(vx[k] * az - vz[k] * ax) / vl > 0.17 && crooked < 0) crooked = i;   // about 10 degrees
                }
                int a = i > 0 ? i - 1 : (r.Closed ? n - 2 : 0), b = i < n - 1 ? i + 1 : (r.Closed ? 1 : n - 1);
                double tx = r.Rows[b][6] - r.Rows[a][6], tz = r.Rows[b][8] - r.Rows[a][8], tl = Math.Sqrt(tx * tx + tz * tz);
                if (tl < 1e-6) continue;
                if (Math.Abs((ax * tx + az * tz) / tl) > 0.1 && skew < 0) skew = i;
            }
            if (crooked >= 0) bad.Add(string.Format(S.Get("rule.line"), crooked));
            if (skew >= 0) bad.Add(string.Format(S.Get("rule.square"), skew));
            // a loop ends on the row it starts with
            if (r.Closed)
                for (int k = 0; k < 15; k++)
                    if (Math.Abs(r.Rows[n - 1][k] - r.Rows[0][k]) > 0.001) { bad.Add(S.Get("rule.loop")); break; }
            // the pieces cover every row, one after another
            bool segs = r.Segments.Count > 0 && r.Segments[0].Start == 0;
            for (int i = 0; segs && i < r.Segments.Count; i++)
            {
                var s = r.Segments[i];
                if (s.Points < 2) segs = false;
                else if (i > 0 && s.Start != r.Segments[i - 1].Start + r.Segments[i - 1].Points - 1) segs = false;
            }
            if (segs) { var last = r.Segments[r.Segments.Count - 1]; segs = last.Start + last.Points - 1 == n - 1; }
            if (!segs) bad.Add(S.Get("rule.segments"));
            // the stored length is the centre line's
            double L = r.Cumulative()[n - 1];
            if (Math.Abs(r.Length - L) > Math.Max(0.5, L * 0.0005))
                bad.Add(string.Format(S.Get("rule.length"), r.Length.ToString("0.0"), L.ToString("0.0")));
            double end = r.Length + 0.5;
            if (r.StartDistance < -0.01 || r.StartDistance > end || r.GoalDistance < -0.01 || r.GoalDistance > end) bad.Add(S.Get("rule.start"));
            // zones 2..10 run from 0 to the end one after another; the others start on the road (on a loop the game's
            // own tracks let them run on past the line)
            var run = new List<RoadZone>();
            bool inside = true;
            foreach (var z in r.Zones)
            {
                if (z.Kind >= 2 && z.Kind <= 10) run.Add(z);
                else if (z.Start < -0.5 || z.End < z.Start || (r.Closed ? z.Start > end || z.End - z.Start > r.Length : z.End > end)) inside = false;
            }
            run.Sort(delegate(RoadZone x, RoadZone y) { return x.Start.CompareTo(y.Start); });
            bool tiled = run.Count > 0 && Math.Abs(run[0].Start) <= 0.5 && Math.Abs(run[run.Count - 1].End - r.Length) <= 1.0;
            for (int i = 1; tiled && i < run.Count; i++) if (Math.Abs(run[i].Start - run[i - 1].End) > 0.5) tiled = false;
            if (!tiled || !inside) bad.Add(S.Get("rule.zones"));
            // section bounds rise and lie inside the road
            double prev = 0;
            foreach (var bnd in r.SectionBounds)
            {
                if (bnd <= prev || bnd >= r.Length) { bad.Add(S.Get("rule.bounds")); break; }
                prev = bnd;
            }
            // point to point: the start well in and the finish well before the end (VALIDATION.md, track C)
            if (!r.Closed && (r.StartDistance < P2PStartMin - 0.5 || r.GoalDistance > r.Length - P2PGoalMargin + 0.5 || r.GoalDistance <= r.StartDistance))
                bad.Add(string.Format(S.Get("rule.p2p"), P2PStartMin, P2PGoalMargin));
            // the start/finish stretch as it was before any edit
            if (r.LockRows != null)
            {
                bool same = r.LockFrom >= 0 && r.LockFrom + r.LockRows.Length <= n;
                for (int k = 0; same && k < r.LockRows.Length; k++)
                {
                    var a = r.Rows[r.LockFrom + k]; var b = r.LockRows[k];
                    if (ReferenceEquals(a, b)) continue;
                    for (int q = 0; q < 15; q++) if (Math.Abs(a[q] - b[q]) > 0.01) { same = false; break; }
                }
                if (!same) bad.Add(S.Get("rule.locked"));
            }
            return bad;
        }

        // Before anything is written: stop with a plain message when the road breaks a rule.
        public static void Require(StoredRoad r)
        {
            var bad = Check(r);
            if (bad.Count > 0) throw new InvalidOperationException(string.Format(S.Get("err.rules"), bad[0]));
        }
    }
}
