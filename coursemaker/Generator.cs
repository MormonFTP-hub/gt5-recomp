// GT5 Course Maker: the preview. The game builds the real track from the settings and the seed with its own
// generator; this one draws a track of the same kind from the same numbers, so changes can be seen at once:
// each section's curviness sets how many corners it has and how far they swing, its sharpness how tight they
// are, its width the road, the scenery the hills. The same seed always gives the same preview.
//
// How: corner points are laid around a centre in angle order (a loop never crosses itself that way), each
// section owning its own slice and its own random numbers, so editing one section leaves the others alone.
// Every corner is then rounded with an arc, which leaves straights between them, like a real circuit.
using System;
using System.Collections.Generic;

namespace Gt5CourseMaker
{
    class TrackStats
    {
        public double Length, LongestStraight, HeightDiff, MaxGrade, MinRadius;
        public int Corners;
    }

    class Corner
    {
        public int Number, Section, Severity;     // severity 0 = fast, 1 = medium, 2 = tight
        public double S, X, Y, OutX, OutY, Radius, Turn;
    }

    class Issue
    {
        public bool Warning;                       // a warning (amber), else a note
        public double S, X, Y;
        public string Text;
    }

    class Piece
    {
        public bool Arc;
        public int Sec;
        public double S0, S1, R, Turn;             // R and Turn for arcs (Turn signed, radians; + = left)
        public double Ax, Ay, Bx, By, Cx, Cy, A0;  // straight from A to B; arc centre C, start angle A0
    }

    class TrackGeometry
    {
        public int N;
        public double[] X, Y, Z, S, K, W, Bank;
        public int[] Sec;
        public bool Closed;
        public double Length;
        public List<Piece> Pieces = new List<Piece>();
        public List<Corner> Corners = new List<Corner>();
        public List<Issue> Issues = new List<Issue>();
        public double[] SectionStart, SectionEnd;
        public bool FromRoad;                      // the game's stored road, not the preview
        public double[] LX, LY, RX, RY, VLX, VLY, VRX, VRY;   // road edges and verge edges, left and right of travel
        public void AllocEdges()
        {
            LX = new double[N]; LY = new double[N]; RX = new double[N]; RY = new double[N];
            VLX = new double[N]; VLY = new double[N]; VRX = new double[N]; VRY = new double[N];
        }
        public TrackStats Stats = new TrackStats();
        public double MinX, MinY, MaxX, MaxY;

        // The sample nearest to a distance along the track.
        public int IndexAt(double s)
        {
            if (N == 0) return 0;
            if (Closed) { s %= Length; if (s < 0) s += Length; }
            s = Math.Max(0, Math.Min(Length, s));
            int lo = 0, hi = N - 1;
            while (hi - lo > 1) { int m = (lo + hi) / 2; if (S[m] <= s) lo = m; else hi = m; }
            return (s - S[lo] < S[hi] - s) ? lo : hi;
        }
    }

    static class Generator
    {
        const double MinRadius = 12, MaxRadius = 320;

        class Vtx { public double X, Y; public int Sec; public bool End; public Vtx(double x, double y, int sec) { X = x; Y = y; Sec = sec; } }

        public static TrackGeometry Build(TrackProject p)
        {
            if (p.Road != null) return RoadGeometry.Build(p);
            var v = Corners(p);
            double target = p.PreviewKm * 1000;
            Scale(v, target / Math.Max(1e-6, Perimeter(v, p.Circuit)));
            var g = Trace(v, p);
            // Rounding the corners shortened it (more on a short track with many tight corners): again, to the length asked.
            for (int k = 0; k < 6 && Math.Abs(g.Length - target) > 0.002 * target; k++)
            {
                Scale(v, target / Math.Max(1e-6, g.Length));
                g = Trace(v, p);
            }
            Finish(g, p);
            return g;
        }

        static void Finish(TrackGeometry g, TrackProject p)
        {
            Elevation(g, p);
            Analyse(g, p);
            g.MinX = g.MinY = double.MaxValue; g.MaxX = g.MaxY = double.MinValue;
            for (int i = 0; i < g.N; i++)
            {
                g.MinX = Math.Min(g.MinX, g.X[i]); g.MaxX = Math.Max(g.MaxX, g.X[i]);
                g.MinY = Math.Min(g.MinY, g.Y[i]); g.MaxY = Math.Max(g.MaxY, g.Y[i]);
            }
        }

        // ---- the corner points ------------------------------------------------------------------------------
        static List<Vtx> Corners(TrackProject p)
        {
            int n = p.Sections.Count;
            var rb = new Rng(Rng.Mix(p.Seed, p.Circuit ? 0xC1u : 0xA2u));
            double span = p.Circuit ? Math.PI * 2 : rb.Range(2.5, 4.3);
            var a = new double[4]; var ph = new double[4];
            for (int k = 1; k < 4; k++) { a[k] = rb.Range(-1, 1) * (0.34 / (k + 1)); ph[k] = rb.Range(0, Math.PI * 2); }
            double stretch = rb.Range(1.0, 1.8), rot = rb.Range(0, Math.PI * 2);
            bool mirror = rb.Next() < 0.5;
            var w = new double[n]; double sum = 0;
            for (int i = 0; i < n; i++) { w[i] = 0.7 + 0.6 * rb.Next(); sum += w[i]; }

            Func<double, double> r0 = delegate(double t)
            {
                double r = 1;
                for (int k = 1; k < 4; k++) r += a[k] * Math.Cos((k + 1) * t + ph[k]);
                return r;
            };

            var pts = new List<Vtx>();
            var polar = new List<double[]>();
            if (!p.Circuit) { polar.Add(new double[] { 0, r0(0), 0, 1 }); }
            double at = 0;
            for (int i = 0; i < n; i++)
            {
                double a0 = at, a1 = at + span * w[i] / sum; at = a1;
                var rs = new Rng(Rng.Mix(p.Seed, 1000u + (uint)i));
                var sp = p.Sections[i];
                double c = sp.Curvy;
                int m = Math.Max(1, Math.Min(4, 1 + (int)Math.Floor(c * 3.2 + rs.Next() * 0.8)));
                double amp = 0.04 + c * 0.40;
                double flip = rs.Next() < 0.5 ? 1 : -1;
                for (int j = 0; j < m; j++)
                {
                    double jt = rs.Range(-0.26, 0.26), jr = rs.Range(0.35, 1.0);
                    double t = (j + 0.5 + jt) / m;
                    double ang = a0 + (a1 - a0) * t;
                    double dir = ((j % 2 == 0) ? 1 : -1) * flip;
                    double r = r0(ang) * (1 + amp * jr * dir);
                    polar.Add(new double[] { ang, Math.Max(0.2, r), i, 0 });
                }
            }
            if (!p.Circuit) { polar.Add(new double[] { span, r0(span), n - 1, 1 }); }
            double cr = Math.Cos(rot), sr = Math.Sin(rot);
            foreach (var q in polar)
            {
                double x = q[1] * Math.Cos(q[0]) * stretch, y = q[1] * Math.Sin(q[0]);
                if (mirror) y = -y;
                var vx = new Vtx(x * cr - y * sr, x * sr + y * cr, (int)q[2]);
                vx.End = q[3] > 0;
                pts.Add(vx);
            }
            return pts;
        }

        static double Perimeter(List<Vtx> v, bool closed)
        {
            double L = 0;
            for (int i = 1; i < v.Count; i++) L += Dist(v[i - 1], v[i]);
            if (closed && v.Count > 1) L += Dist(v[v.Count - 1], v[0]);
            return L;
        }

        static void Scale(List<Vtx> v, double f) { foreach (var q in v) { q.X *= f; q.Y *= f; } }
        static double Dist(Vtx a, Vtx b) { return Math.Sqrt((a.X - b.X) * (a.X - b.X) + (a.Y - b.Y) * (a.Y - b.Y)); }

        // ---- corners rounded, then sampled ------------------------------------------------------------------
        class Fillet { public bool On; public double Ax, Ay, Bx, By, Cx, Cy, R, Turn, A0; }

        static TrackGeometry Trace(List<Vtx> v, TrackProject p)
        {
            bool closed = p.Circuit;
            int V = v.Count;
            var f = new Fillet[V];
            for (int i = 0; i < V; i++)
            {
                f[i] = new Fillet();
                bool endpoint = !closed && (i == 0 || i == V - 1);
                if (endpoint) { f[i].Ax = f[i].Bx = v[i].X; f[i].Ay = f[i].By = v[i].Y; continue; }
                var pv = v[(i - 1 + V) % V]; var nx = v[(i + 1) % V]; var c = v[i];
                double l1 = Dist(pv, c), l2 = Dist(c, nx);
                if (l1 < 1e-9 || l2 < 1e-9) { f[i].Ax = f[i].Bx = c.X; f[i].Ay = f[i].By = c.Y; continue; }
                double d1x = (c.X - pv.X) / l1, d1y = (c.Y - pv.Y) / l1, d2x = (nx.X - c.X) / l2, d2y = (nx.Y - c.Y) / l2;
                double turn = Math.Atan2(d1x * d2y - d1y * d2x, d1x * d2x + d1y * d2y);
                if (Math.Abs(turn) < 0.01) { f[i].Ax = f[i].Bx = c.X; f[i].Ay = f[i].By = c.Y; continue; }
                double sharp = p.Sections[Math.Min(p.Sections.Count - 1, c.Sec)].Sharpness;
                double want = MinRadius * Math.Pow(MaxRadius / MinRadius, 1 - sharp);
                double tn = Math.Tan(Math.Abs(turn) / 2);
                bool prevEnd = !closed && i == 1, nextEnd = !closed && i == V - 2;
                double maxT = Math.Min(l1 * (prevEnd ? 0.9 : 0.5), l2 * (nextEnd ? 0.9 : 0.5));
                double t = Math.Min(want * tn, maxT);
                double R = t / tn;
                var q = f[i];
                q.On = true; q.R = R; q.Turn = turn;
                q.Ax = c.X - d1x * t; q.Ay = c.Y - d1y * t; q.Bx = c.X + d2x * t; q.By = c.Y + d2y * t;
                double sgn = turn > 0 ? 1 : -1;
                q.Cx = q.Ax - d1y * R * sgn; q.Cy = q.Ay + d1x * R * sgn;
                q.A0 = Math.Atan2(q.Ay - q.Cy, q.Ax - q.Cx);
            }

            var g = new TrackGeometry { Closed = closed };
            var pieces = g.Pieces;
            Action<double, double, double, double, int> straight = delegate(double ax, double ay, double bx, double by, int sec)
            {
                double len = Math.Sqrt((bx - ax) * (bx - ax) + (by - ay) * (by - ay));
                if (len < 1e-6) return;
                pieces.Add(new Piece { Arc = false, Sec = sec, Ax = ax, Ay = ay, Bx = bx, By = by, S1 = len });
            };
            // Between two corners the road is straight; where the sections change it is split at the middle.
            Action<int, int> edge = delegate(int i, int j)
            {
                double ax = f[i].Bx, ay = f[i].By, bx = f[j].Ax, by = f[j].Ay;
                double mx = (v[i].X + v[j].X) / 2, my = (v[i].Y + v[j].Y) / 2;
                if (v[i].Sec == v[j].Sec) { straight(ax, ay, bx, by, v[i].Sec); return; }
                straight(ax, ay, mx, my, v[i].Sec);
                straight(mx, my, bx, by, v[j].Sec);
            };
            Action<int> corner = delegate(int i)
            {
                var q = f[i];
                if (!q.On) return;
                pieces.Add(new Piece { Arc = true, Sec = v[i].Sec, R = q.R, Turn = q.Turn, Cx = q.Cx, Cy = q.Cy, A0 = q.A0,
                                       Ax = q.Ax, Ay = q.Ay, Bx = q.Bx, By = q.By, S1 = q.R * Math.Abs(q.Turn) });
            };
            if (closed)
            {
                // From the middle of the last edge (the start line, where the last section meets the first) round the loop.
                double mx = (v[V - 1].X + v[0].X) / 2, my = (v[V - 1].Y + v[0].Y) / 2;
                straight(mx, my, f[0].Ax, f[0].Ay, v[0].Sec);
                for (int i = 0; i < V; i++)
                {
                    corner(i);
                    if (i < V - 1) edge(i, i + 1);
                }
                straight(f[V - 1].Bx, f[V - 1].By, mx, my, v[V - 1].Sec);
            }
            else
            {
                for (int i = 0; i < V; i++)
                {
                    corner(i);
                    if (i < V - 1) edge(i, i + 1);
                }
            }

            double total = 0;
            foreach (var pc in pieces) { pc.S0 = total; total += pc.S1; pc.S1 = total; }
            double ds = Math.Max(1.5, Math.Min(6, total / 1600));
            var X = new List<double>(); var Y = new List<double>(); var Sx = new List<double>(); var K = new List<double>(); var Sec = new List<int>();
            for (int pi = 0; pi < pieces.Count; pi++)
            {
                var pc = pieces[pi];
                double len = pc.S1 - pc.S0;
                int steps = Math.Max(1, (int)Math.Ceiling(len / ds));
                for (int k = (pi == 0 ? 0 : 1); k <= steps; k++)
                {
                    double u = (double)k / steps, x, y;
                    if (pc.Arc)
                    {
                        double ang = pc.A0 + pc.Turn * u;
                        x = pc.Cx + pc.R * Math.Cos(ang); y = pc.Cy + pc.R * Math.Sin(ang);
                    }
                    else { x = pc.Ax + (pc.Bx - pc.Ax) * u; y = pc.Ay + (pc.By - pc.Ay) * u; }
                    X.Add(x); Y.Add(y); Sx.Add(pc.S0 + len * u);
                    K.Add(pc.Arc && k < steps ? Math.Sign(pc.Turn) / pc.R : (pc.Arc && k == steps ? Math.Sign(pc.Turn) / pc.R : 0));
                    Sec.Add(pc.Sec);
                }
            }
            g.N = X.Count;
            g.X = X.ToArray(); g.Y = Y.ToArray(); g.S = Sx.ToArray(); g.K = K.ToArray(); g.Sec = Sec.ToArray();
            g.Length = total;
            g.W = new double[g.N]; g.Bank = new double[g.N]; g.Z = new double[g.N];
            for (int i = 0; i < g.N; i++)
            {
                var sp = p.Sections[Math.Min(p.Sections.Count - 1, g.Sec[i])];
                g.W[i] = Limits.WidthMetres(sp.Width); g.Bank[i] = sp.Bank;
            }
            g.AllocEdges();
            for (int i = 0; i < g.N; i++)
            {
                int a = i > 0 ? i - 1 : (closed ? g.N - 2 : 0), b = i < g.N - 1 ? i + 1 : (closed ? 1 : g.N - 1);
                double tx = g.X[b] - g.X[a], ty = g.Y[b] - g.Y[a], tl = Math.Sqrt(tx * tx + ty * ty);
                if (tl < 1e-9) { tx = 1; ty = 0; tl = 1; }
                double nx = -ty / tl, ny = tx / tl, h = g.W[i] / 2;
                g.LX[i] = g.X[i] + nx * h; g.LY[i] = g.Y[i] + ny * h; g.RX[i] = g.X[i] - nx * h; g.RY[i] = g.Y[i] - ny * h;
                g.VLX[i] = g.X[i] + nx * (h + 3); g.VLY[i] = g.Y[i] + ny * (h + 3); g.VRX[i] = g.X[i] - nx * (h + 3); g.VRY[i] = g.Y[i] - ny * (h + 3);
            }
            int n = p.Sections.Count;
            g.SectionStart = new double[n]; g.SectionEnd = new double[n];
            for (int i = 0; i < n; i++) { g.SectionStart[i] = double.MaxValue; g.SectionEnd[i] = 0; }
            foreach (var pc in pieces)
            {
                g.SectionStart[pc.Sec] = Math.Min(g.SectionStart[pc.Sec], pc.S0);
                g.SectionEnd[pc.Sec] = Math.Max(g.SectionEnd[pc.Sec], pc.S1);
            }
            for (int i = 0; i < n; i++) if (g.SectionStart[i] == double.MaxValue) { g.SectionStart[i] = 0; g.SectionEnd[i] = 0; }
            return g;
        }

        // ---- the hills ------------------------------------------------------------------------------------------
        static void Elevation(TrackGeometry g, TrackProject p)
        {
            var sc = Scenery.Find(p.Theme);
            var rz = new Rng(Rng.Mix(p.Seed, 0xE1E7u));
            double L = Math.Max(1, g.Length);
            var A = new double[6]; var ph = new double[6];
            for (int k = 1; k <= 5; k++) { A[k] = rz.Range(0.3, 1.0) / Math.Pow(k, 1.3); ph[k] = rz.Range(0, Math.PI * 2); }
            double climb = (rz.Next() < 0.5 ? -1 : 1) * sc.Climb * rz.Range(0.5, 1.0);
            double want = sc.Hills * rz.Range(0.55, 1.0) * Math.Max(0.6, Math.Min(1.5, Math.Sqrt(L / 4000)));
            var hills = new double[g.N];
            double lo = double.MaxValue, hi = double.MinValue;
            for (int i = 0; i < g.N; i++)
            {
                double u = g.S[i] / L, z = 0;
                for (int k = 1; k <= 5; k++) z += A[k] * Math.Sin(2 * Math.PI * k * u + ph[k]);
                if (!p.Circuit) z *= Math.Sin(Math.PI * u) * 0.5 + 0.5;
                hills[i] = z; lo = Math.Min(lo, z); hi = Math.Max(hi, z);
            }
            double f = hi - lo > 1e-9 ? want / (hi - lo) : 0;
            for (int i = 0; i < g.N; i++)
                g.Z[i] = (hills[i] - lo) * f + (p.Circuit ? 0 : climb * g.S[i] / L);
            // No climb steeper than 11 %, measured over 25 m.
            double mg = Grade(g);
            if (mg > 0.11) { double k = 0.11 / mg; for (int i = 0; i < g.N; i++) g.Z[i] *= k; }
            double zmin = double.MaxValue;
            for (int i = 0; i < g.N; i++) zmin = Math.Min(zmin, g.Z[i]);
            for (int i = 0; i < g.N; i++) g.Z[i] -= zmin;
        }

        static double Grade(TrackGeometry g)
        {
            double mg = 0; int j = 0;
            for (int i = 0; i < g.N; i++)
            {
                while (j < g.N - 1 && g.S[j] - g.S[i] < 25) j++;
                double ds = g.S[j] - g.S[i];
                if (ds > 5) mg = Math.Max(mg, Math.Abs(g.Z[j] - g.Z[i]) / ds);
            }
            return mg;
        }

        // ---- corners, straights, checks -------------------------------------------------------------------
        static void Analyse(TrackGeometry g, TrackProject p)
        {
            var st = g.Stats;
            st.Length = g.Length;
            double zlo = double.MaxValue, zhi = double.MinValue;
            for (int i = 0; i < g.N; i++) { zlo = Math.Min(zlo, g.Z[i]); zhi = Math.Max(zhi, g.Z[i]); }
            st.HeightDiff = g.N > 0 ? zhi - zlo : 0;

            // Corners: arcs one after another in the same direction with less than 30 m of straight between are one corner.
            var groups = new List<List<Piece>>();
            List<Piece> cur = null; double gap = 0; int dir = 0;
            foreach (var pc in g.Pieces)
            {
                if (!pc.Arc) { gap += pc.S1 - pc.S0; continue; }
                int d = Math.Sign(pc.Turn);
                if (cur != null && d == dir && gap < 30) cur.Add(pc);
                else { cur = new List<Piece> { pc }; groups.Add(cur); dir = d; }
                gap = 0;
            }
            if (g.Closed && groups.Count > 1)
            {
                // The loop: the last corner may run on into the first across the start line.
                double lead = groups[0][0].S0, tail = g.Length - groups[groups.Count - 1][groups[groups.Count - 1].Count - 1].S1;
                if (lead + tail < 30 && Math.Sign(groups[0][0].Turn) == Math.Sign(groups[groups.Count - 1][0].Turn))
                {
                    groups[groups.Count - 1].AddRange(groups[0]); groups.RemoveAt(0);
                }
            }
            st.MinRadius = double.MaxValue;
            foreach (var grp in groups)
            {
                double turn = 0, minR = double.MaxValue; Piece apex = grp[0];
                foreach (var pc in grp)
                {
                    turn += pc.Turn;
                    if (pc.R < minR) minR = pc.R;
                    if (Math.Abs(pc.Turn) > Math.Abs(apex.Turn)) apex = pc;
                }
                if (Math.Abs(turn) < 0.26) continue;          // under 15 degrees: a kink, not a corner
                double mid = apex.A0 + apex.Turn / 2;
                var c = new Corner
                {
                    Section = apex.Sec, Radius = minR, Turn = turn,
                    X = apex.Cx + apex.R * Math.Cos(mid), Y = apex.Cy + apex.R * Math.Sin(mid),
                    OutX = Math.Cos(mid), OutY = Math.Sin(mid), S = (apex.S0 + apex.S1) / 2,
                    Severity = minR < 40 ? 2 : minR < 110 ? 1 : 0
                };
                g.Corners.Add(c);
                st.MinRadius = Math.Min(st.MinRadius, minR);
            }
            g.Corners.Sort(delegate(Corner a, Corner b) { return a.S.CompareTo(b.S); });
            for (int i = 0; i < g.Corners.Count; i++) g.Corners[i].Number = i + 1;
            st.Corners = g.Corners.Count;
            if (st.MinRadius == double.MaxValue) st.MinRadius = 0;

            // Longest straight: road that bends less than a 500 m radius.
            double best = 0, run = 0, first = -1;
            for (int i = 1; i < g.N; i++)
            {
                double ds = g.S[i] - g.S[i - 1];
                if (Math.Abs(g.K[i]) < 1.0 / 500 && Math.Abs(g.K[i - 1]) < 1.0 / 500) run += ds;
                else { if (first < 0) first = run; best = Math.Max(best, run); run = 0; }
            }
            if (g.Closed && first >= 0) best = Math.Max(best, run + first);
            else best = Math.Max(best, run);
            st.LongestStraight = best;

            FinishChecks(g, p);
        }

        public static void FinishChecks(TrackGeometry g, TrackProject p)
        {
            g.MinX = g.MinY = double.MaxValue; g.MaxX = g.MaxY = double.MinValue;
            for (int i = 0; i < g.N; i++)
            {
                g.MinX = Math.Min(g.MinX, g.X[i]); g.MaxX = Math.Max(g.MaxX, g.X[i]);
                g.MinY = Math.Min(g.MinY, g.Y[i]); g.MaxY = Math.Max(g.MaxY, g.Y[i]);
            }
            g.Stats.MaxGrade = Grade(g);
            Checks(g, p);
        }

        static void Checks(TrackGeometry g, TrackProject p)
        {
            double cell = 32;
            var grid = new Dictionary<long, List<int>>();
            Func<double, double, long> key = delegate(double x, double y) { return ((long)Math.Floor(x / cell) << 32) ^ (long)(uint)(int)Math.Floor(y / cell); };
            for (int i = 0; i < g.N; i++)
            {
                long k = key(g.X[i], g.Y[i]);
                List<int> l;
                if (!grid.TryGetValue(k, out l)) { l = new List<int>(); grid[k] = l; }
                l.Add(i);
            }
            Func<int, int, double> along = delegate(int i, int j)
            {
                double d = Math.Abs(g.S[i] - g.S[j]);
                return g.Closed ? Math.Min(d, g.Length - d) : d;
            };
            var crossings = new List<Issue>();
            var touches = new List<Issue>();
            for (int i = 0; i < g.N - 1; i++)
            {
                int cx = (int)Math.Floor(g.X[i] / cell), cy = (int)Math.Floor(g.Y[i] / cell);
                for (int dx = -1; dx <= 1; dx++)
                    for (int dy = -1; dy <= 1; dy++)
                    {
                        List<int> l;
                        if (!grid.TryGetValue(((long)(cx + dx) << 32) ^ (long)(uint)(cy + dy), out l)) continue;
                        foreach (int j in l)
                        {
                            if (j <= i + 1 || j >= g.N - 1) continue;
                            double sep = along(i, j);
                            if (sep < 3 * (g.S[1] - g.S[0]) + 1) continue;
                            double ix, iy;
                            if (Intersect(g.X[i], g.Y[i], g.X[i + 1], g.Y[i + 1], g.X[j], g.Y[j], g.X[j + 1], g.Y[j + 1], out ix, out iy))
                            {
                                if (!Near(crossings, ix, iy, 40)) crossings.Add(new Issue { Warning = true, X = ix, Y = iy, S = g.S[i], Text = S.Get("chk.cross") });
                                continue;
                            }
                            double need = (g.W[i] + g.W[j]) / 2 + 2;
                            if (sep < Math.Max(60, 4 * (g.W[i] + g.W[j]))) continue;
                            double ddx = g.X[i] - g.X[j], ddy = g.Y[i] - g.Y[j];
                            if (ddx * ddx + ddy * ddy < need * need)
                            {
                                double mx = (g.X[i] + g.X[j]) / 2, my = (g.Y[i] + g.Y[j]) / 2;
                                if (!Near(touches, mx, my, 60)) touches.Add(new Issue { Warning = true, X = mx, Y = my, S = g.S[i], Text = S.Get("chk.touch") });
                            }
                        }
                    }
            }
            foreach (var c in crossings) g.Issues.Add(c);
            foreach (var t in touches) if (!Near(crossings, t.X, t.Y, 60)) g.Issues.Add(t);
            if (g.Closed && g.N > 1)
            {
                double gx = g.X[g.N - 1] - g.X[0], gy = g.Y[g.N - 1] - g.Y[0];
                if (gx * gx + gy * gy > 1) g.Issues.Add(new Issue { Warning = true, X = g.X[0], Y = g.Y[0], S = 0, Text = S.Get("chk.open") });
            }
            // Very tight corners: each one when there are a few, else one note at the tightest.
            var tight = g.Corners.FindAll(delegate(Corner c) { return c.Radius < 15; });
            if (tight.Count > 0 && tight.Count <= 3)
                foreach (var c in tight)
                    g.Issues.Add(new Issue { Warning = false, X = c.X, Y = c.Y, S = c.S, Text = string.Format(S.Get("chk.tight"), c.Number, Math.Round(c.Radius)) });
            else if (tight.Count > 3)
            {
                var c = tight[0];
                foreach (var t in tight) if (t.Radius < c.Radius) c = t;
                g.Issues.Add(new Issue { Warning = false, X = c.X, Y = c.Y, S = c.S, Text = string.Format(S.Get("chk.tightN"), tight.Count, Math.Round(c.Radius)) });
            }
            if (g.Stats.MaxGrade > 0.10)
            {
                int at = SteepestAt(g);
                g.Issues.Add(new Issue { Warning = false, X = g.X[at], Y = g.Y[at], S = g.S[at], Text = string.Format(S.Get("chk.steep"), Math.Round(g.Stats.MaxGrade * 100)) });
            }
            if (!g.Closed && g.N > 1)
            {
                double ex = g.X[g.N - 1] - g.X[0], ey = g.Y[g.N - 1] - g.Y[0];
                if (ex * ex + ey * ey < 150 * 150)
                    g.Issues.Add(new Issue { Warning = false, X = g.X[g.N - 1], Y = g.Y[g.N - 1], S = g.Length, Text = S.Get("chk.ends") });
            }
            g.Issues.Sort(delegate(Issue a, Issue b) { return a.S.CompareTo(b.S); });
        }

        static int SteepestAt(TrackGeometry g)
        {
            double mg = -1; int at = 0, j = 0;
            for (int i = 0; i < g.N; i++)
            {
                while (j < g.N - 1 && g.S[j] - g.S[i] < 25) j++;
                double ds = g.S[j] - g.S[i];
                if (ds > 5) { double gr = Math.Abs(g.Z[j] - g.Z[i]) / ds; if (gr > mg) { mg = gr; at = (i + j) / 2; } }
            }
            return at;
        }

        static bool Near(List<Issue> l, double x, double y, double d)
        {
            foreach (var i in l) if ((i.X - x) * (i.X - x) + (i.Y - y) * (i.Y - y) < d * d) return true;
            return false;
        }

        static bool Intersect(double ax, double ay, double bx, double by, double cx, double cy, double dx, double dy, out double ix, out double iy)
        {
            ix = iy = 0;
            double rx = bx - ax, ry = by - ay, sx = dx - cx, sy = dy - cy;
            double den = rx * sy - ry * sx;
            if (Math.Abs(den) < 1e-12) return false;
            double t = ((cx - ax) * sy - (cy - ay) * sx) / den, u = ((cx - ax) * ry - (cy - ay) * rx) / den;
            if (t < 0 || t > 1 || u < 0 || u > 1) return false;
            ix = ax + rx * t; iy = ay + ry * t;
            return true;
        }
    }
}
