// A livery to give away and to take in: as a picture that carries it, as one small file, or as a line of text. All three hold the same pack:
//
//     "GT5P", 1, the CRC-32 of the rest, then deflated:  length, livery.json;  how many pictures, and for each: length, PNG
//
// Whoever sends one may have put anything into it. So there are no names of files in it (its pictures are numbered), every length is held against
// a limit before anything is read, the sizes of its pictures before they are opened, of a PNG only what draws goes on to Windows, and nothing is
// written before all of it was good. What is wrong with one ends as one line (PaintBad). What the sender had hidden stays with the sender.
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Text.RegularExpressions;
using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // Why it can't be opened: the name of the line that says it.
    class PaintBad : Exception { public PaintBad(string line) : base(line) { } }

    static class PaintShare
    {
        public const string End = ".gt5livery", Mark = "GT5P-", None = "le.f.none", Hurt = "le.f.hurt", Newer = "ssn.t.newer";
        public const int Line = 1900;                                                                     // letters of a code: a message on Discord has 2,000
        const int Json = 512 << 10, Pictures = 7 << 20, One = 6 << 20, Whole = 16 << 20; const long Points = 24000000;       // a file there has 10 MB
        static readonly byte[] Png = { 0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A }, Head = { 0x47, 0x54, 0x35, 0x50, 1 };
        const string Chunk = "liVy";                                                                      // in a PNG: may be left out, our own, may be copied

        // -- out --
        static string Name(int i) { return "p" + (i + 1) + ".png"; }
        // The player's own pictures that can be seen on it, by name; all of them smaller where they would be too much together.
        public static List<KeyValuePair<string, byte[]>> Small(PaintDoc d)
        {
            var names = new List<string>(); foreach (var p in d.L) if (p.Kind == "picture" && !p.Off && d.Picture(p.What) != null && !names.Exists(delegate (string n) { return Same(n, p.What); })) names.Add(p.What);
            for (double k = 1; ; k *= 0.8)
            {
                var o = new List<KeyValuePair<string, byte[]>>(); long all = 0, points = 0;
                foreach (string n in names)
                {
                    var b = d.Picture(n); if (k < 1) b = new TransformedBitmap(b, new ScaleTransform(Math.Max(k, 1.0 / b.PixelWidth), Math.Max(k, 1.0 / b.PixelHeight))); points += (long)b.PixelWidth * b.PixelHeight; if (points > Points) break;
                    int w, h; var f = Clean(PaintCars.Png(b), out w, out h); all += f.Length; if (all > Pictures || f.Length > One) break; o.Add(new KeyValuePair<string, byte[]>(n, f));
                }
                if (o.Count == names.Count) return o;
            }
        }
        static bool Same(string a, string b) { return a.Equals(b, StringComparison.OrdinalIgnoreCase); }
        public static byte[] Pack(PaintDoc d, List<KeyValuePair<string, byte[]>> small)
        {
            var o = new PaintDoc { Title = d.Title, Author = d.Author, Car = d.Car, CarName = d.CarName, Size = (double[])d.Size.Clone(), Coat = d.Coat, Painted = d.Painted };
            foreach (var p in d.L) { if (p.Off) continue; var q = p.Copy(); if (q.Kind == "picture") { int i = small.FindIndex(delegate (KeyValuePair<string, byte[]> x) { return Same(x.Key, q.What); }); if (i < 0) continue; q.What = Name(i); } o.L.Add(q); }
            using (var m = new MemoryStream())
            {
                using (var z = new DeflateStream(m, CompressionLevel.Optimal, true)) { Put(z, Encoding.UTF8.GetBytes(o.Text())); Int(z, small.Count); foreach (var p in small) Put(z, p.Value); }
                byte[] body = m.ToArray(), f = new byte[Head.Length + 4 + body.Length]; Head.CopyTo(f, 0); Set(f, Head.Length, Crc(body, 0, body.Length)); body.CopyTo(f, Head.Length + 4); return f;
            }
        }
        // The picture with the pack in it, just before its end.
        public static byte[] Into(byte[] png, byte[] pack)
        {
            int end = png.Length - 12; var o = new byte[png.Length + 12 + pack.Length]; Array.Copy(png, 0, o, 0, end); Set(o, end, (uint)pack.Length); Encoding.ASCII.GetBytes(Chunk).CopyTo(o, end + 4); pack.CopyTo(o, end + 8); Set(o, end + 8 + pack.Length, Crc(o, end + 4, pack.Length + 4)); Array.Copy(png, end, o, end + 12 + pack.Length, 12); return o;
        }
        // "": too long for a message.
        public static string Code(byte[] pack) { if (pack.Length > Line) return ""; string s = Mark + Convert.ToBase64String(pack).TrimEnd('='); return s.Length > Line ? "" : s; }

        // -- in: a livery, or PaintBad --
        public static PaintDoc File1(string path)
        {
            byte[] f; try { using (var s = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite)) { if (s.Length > Whole) throw new PaintBad(None); f = new byte[s.Length]; int n = 0, k; while (n < f.Length && (k = s.Read(f, n, f.Length - n)) > 0) n += k; if (n < f.Length) throw new PaintBad(Hurt); } } catch (PaintBad) { throw; } catch { throw new PaintBad(None); }
            return Any(f);
        }
        public static PaintDoc Any(byte[] f) { return Starts(f, Png) ? Open(Out(f)) : Starts(f, Encoding.ASCII.GetBytes(Mark)) ? Words(Encoding.ASCII.GetString(f)) : Open(f); }
        // The code, wherever in a text it stands and however it was broken into lines.
        public static PaintDoc Words(string s)
        {
            int at = (s ?? "").IndexOf(Mark, StringComparison.Ordinal); if (at < 0 || s.Length > Whole) throw new PaintBad(None); var b = new StringBuilder();
            for (at += Mark.Length; at < s.Length; at++) { char c = s[at]; if (c >= 'A' && c <= 'Z' || c >= 'a' && c <= 'z' || c >= '0' && c <= '9' || c == '+' || c == '/') b.Append(c); else if (c != '\r' && c != '\n' && c != ' ' && c != '\t' && c != '\u200b') break; }
            byte[] f; try { f = Convert.FromBase64String(b.Append('=', (4 - b.Length % 4) % 4).ToString()); } catch { throw new PaintBad(Hurt); } return Open(f);
        }
        public static PaintDoc Open(byte[] f) { try { return Read(f); } catch (PaintBad) { throw; } catch { throw new PaintBad(Hurt); } }
        static PaintDoc Read(byte[] f)
        {
            if (f == null || f.Length < 5 || f[0] != Head[0] || f[1] != Head[1] || f[2] != Head[2] || f[3] != Head[3]) throw new PaintBad(None); if (f[4] > Head[4] && f[4] < 32) throw new PaintBad(Newer);
            int at = Head.Length + 4; if (f[4] != Head[4] || f.Length <= at || Get(f, Head.Length) != Crc(f, at, f.Length - at)) throw new PaintBad(Hurt);
            using (var z = new DeflateStream(new MemoryStream(f, at, f.Length - at), CompressionMode.Decompress))
            {
                string text = new UTF8Encoding(false, true).GetString(Take(z, Json)); var m = Regex.Match(text, "\"livery\"\\s*:\\s*([0-9]{1,6})\\b"); if (m.Success && int.Parse(m.Groups[1].Value) > 2) throw new PaintBad(Newer); var d = new PaintDoc(); if (!d.Take(text)) throw new PaintBad(Hurt);
                int n = Int(z); if (n < 0 || n > PaintDoc.Most) throw new PaintBad(Hurt); long all = 0, points = 0; var raw = new List<byte[]>();
                for (int i = 0; i < n; i++) { int w, h; var p = Clean(Take(z, (int)Math.Min(One, Pictures - all)), out w, out h); all += p.Length; points += (long)w * h; if (points > Points) throw new PaintBad(Hurt); raw.Add(p); }
                if (z.ReadByte() >= 0) throw new PaintBad(Hurt);
                // Only now, with everything measured, the pictures are opened, and only those a layer shows.
                var there = new HashSet<string>(StringComparer.Ordinal); for (int i = 0; i < n; i++) { string name = Name(i); if (!d.L.Exists(delegate (PaintLayer p) { return p.Kind == "picture" && p.What == name; })) continue; var b = PaintDoc.Png(raw[i]); if (b == null) throw new PaintBad(Hurt); d.Pictures[name] = b; there.Add(name); raw[i] = null; }
                d.L.RemoveAll(delegate (PaintLayer p) { return p.Kind == "picture" && !there.Contains(p.What); }); if (d.L.Count == 0 && !d.Painted) throw new PaintBad(None); return d;
            }
        }

        // -- a PNG --
        // Only the parts that draw it, each held against its own sum; everything else that may be in one (texts, a camera's notes, colour tables) goes.
        static byte[] Clean(byte[] f, out int w, out int h)
        {
            w = h = 0; using (var o = new MemoryStream())
            {
                if (Starts(f, Png) && PaintDoc.Measure(f, out w, out h) && w <= PaintDoc.Side && h <= PaintDoc.Side)
                {
                    o.Write(f, 0, 8); bool data = false;
                    for (int at = 8; at + 12 <= f.Length;)
                    {
                        uint n = Get(f, at); if (n > f.Length - at - 12) break; int len = (int)n; string t = Encoding.ASCII.GetString(f, at + 4, 4); if (at == 8 != (t == "IHDR") || at == 8 && len != 13) break;
                        if (t == "IHDR" || t == "PLTE" || t == "tRNS" || t == "IDAT" || t == "IEND") { if (Get(f, at + 8 + len) != Crc(f, at + 4, len + 4)) break; o.Write(f, at, len + 12); }
                        if (t == "IDAT") data = true; if (t == "IEND") { if (!data) break; return o.ToArray(); } at += len + 12;
                    }
                }
            }
            throw new PaintBad(Hurt);
        }
        // What a picture carries.
        static byte[] Out(byte[] f)
        {
            for (int at = 8; at + 12 <= f.Length;) { uint n = Get(f, at); if (n > f.Length - at - 12) break; string t = Encoding.ASCII.GetString(f, at + 4, 4); if (t == Chunk) { var o = new byte[n]; Array.Copy(f, at + 8, o, 0, o.Length); return o; } if (t == "IEND") break; at += (int)n + 12; } throw new PaintBad(None);
        }

        // -- numbers (the large end first) and lengths --
        static bool Starts(byte[] f, byte[] with) { if (f == null || f.Length < with.Length) return false; for (int i = 0; i < with.Length; i++) if (f[i] != with[i]) return false; return true; }
        static uint Get(byte[] f, int at) { return (uint)f[at] << 24 | (uint)f[at + 1] << 16 | (uint)f[at + 2] << 8 | f[at + 3]; }
        static void Set(byte[] f, int at, uint v) { f[at] = (byte)(v >> 24); f[at + 1] = (byte)(v >> 16); f[at + 2] = (byte)(v >> 8); f[at + 3] = (byte)v; }
        static void Int(Stream z, int v) { var b = new byte[4]; Set(b, 0, (uint)v); z.Write(b, 0, 4); }
        static void Put(Stream z, byte[] b) { Int(z, b.Length); z.Write(b, 0, b.Length); }
        static int Int(Stream z) { return unchecked((int)Get(Bytes(z, 4), 0)); }
        static byte[] Take(Stream z, int most) { int n = Int(z); if (n < 1 || n > most) throw new PaintBad(Hurt); return Bytes(z, n); }
        static byte[] Bytes(Stream z, int n) { var b = new byte[n]; int at = 0, k; while (at < n && (k = z.Read(b, at, n - at)) > 0) at += k; if (at < n) throw new PaintBad(Hurt); return b; }
        static readonly uint[] table = Table();
        static uint[] Table() { var t = new uint[256]; for (uint i = 0; i < 256; i++) { uint c = i; for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? 0xEDB88320 ^ c >> 1 : c >> 1; t[i] = c; } return t; }
        public static uint Crc(byte[] f, int at, int n) { uint c = 0xFFFFFFFF; for (int i = at; i < at + n; i++) c = table[(c ^ f[i]) & 255] ^ c >> 8; return ~c; }
    }
}
