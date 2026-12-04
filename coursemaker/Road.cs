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

        // Pull the road at row `at` by (dx, dy) on the map (metres; y up on the map is -z in the game).
        public static StoredRoad Pull(StoredRoad b, int at, double dx, double dy, double reach)
        {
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
            return Finish(b, Recentre(b, centre, touched));
        }

        // Raise or lower the road at row `at` by dz metres.
        public static StoredRoad Lift(StoredRoad b, int at, double dz, double reach)
        {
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
            return Finish(b, r);
        }

        // Even out the bends near row `at`: each centre point moves part of the way to the middle of its neighbours.
        public static StoredRoad Smooth(StoredRoad b, int at, double reach, double strength)
        {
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
            return Finish(b, Recentre(b, centre, touched));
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
            var r = new StoredRoad { Rows = rows.ToArray(), Segments = segs, Flags = g.Closed ? 1u : 0u, FromPreview = true };
            var cum = r.Cumulative();
            r.Length = (float)cum[r.N - 1];
            r.StartDistance = g.Closed ? (float)lead : 0f;
            r.GoalDistance = g.Closed ? (float)lead : r.Length;
            for (int k = 1; k < p.Sections.Count; k++) r.SectionBounds.Add((float)((g.SectionStart[k] + lead) % Math.Max(1e-6, r.Length)));
            r.SectionBounds.Sort();                         // the game's bounds rise from the start line
            r.DateTime = p.StartDateTime;                   // the game's own tracks keep the start time here too
            r.Zones = MakeZones(r, p.Seed);
            return r;
        }

        // Zones in the pattern of the game's own tracks: a run of 2..10 stretches over the whole road (9 over the
        // first 800 m, 10 for 100 m around each section bound), then longer and shorter marked stretches.
        public static List<RoadZone> MakeZones(StoredRoad r, uint seed)
        {
            var z = new List<RoadZone>();
            var rng = new Rng(Rng.Mix(seed, 0x2077u));
            double L = r.Length;
            var marks = new List<double[]>();
            foreach (var b in r.SectionBounds) marks.Add(new double[] { b - 50, b + 50 });
            double at = 0;
            double first = Math.Min(800, L * 0.2);
            z.Add(new RoadZone { Kind = 9, Start = 0, End = (float)first }); at = first;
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
        // of: its scenery code and the rest, and its zones, stretched to this road's length.
        public static StoredRoad Adopt(StoredRoad mine, StoredRoad theirs)
        {
            var r = mine.Copy();
            r.TemplateCode = theirs.TemplateCode; r.UnknownDc = theirs.UnknownDc; r.Version = theirs.Version; r.ParamVersion = theirs.ParamVersion;
            r.FrameTag = theirs.FrameTag; r.FrameSub = theirs.FrameSub; r.FrameTail = theirs.FrameTail;
            r.Vec94 = new List<float[]>(theirs.Vec94);
            if (theirs.Length > 0 && theirs.Zones.Count > 0)
            {
                double f = r.Length / theirs.Length;
                r.Zones = new List<RoadZone>();
                foreach (var z in theirs.Zones) r.Zones.Add(new RoadZone { Kind = z.Kind, Start = (float)(z.Start * f), End = (float)(z.End * f) });
            }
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
