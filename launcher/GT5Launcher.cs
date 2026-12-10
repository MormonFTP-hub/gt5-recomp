// GT5 Launcher: settings, play, updates and help for the Gran Turismo 5 PC recompilation.
// Built on your PC by launcher\build-launcher.ps1 with the C# compiler that comes with Windows
// (.NET Framework 4), so nothing prebuilt is downloaded. C# 5 only: that is what that compiler takes.
//
// Settings are written to GT5\settings.bat, which GT5\play.bat runs after its own defaults, so the
// launcher and play.bat always start the game the same way. Pictures come from your own disc
// (GT5\vfs\PS3_GAME\ICON0.PNG); nothing from the game is part of this file.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Diagnostics.Eventing.Reader;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Net;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;
using System.Web.Script.Serialization;
using System.Windows.Forms;

[assembly: AssemblyTitle("GT5 Launcher")]
[assembly: AssemblyProduct("Gran Turismo 5 PC recompilation")]
[assembly: AssemblyVersion("1.0.0.0")]

namespace Gt5Launcher
{
    static class Program
    {
        [DllImport("user32.dll")] static extern bool SetProcessDpiAwarenessContext(IntPtr value);
        // --screenshot: the pages are pictures for the README; nothing of this PC (its network address) goes in them.
        public static bool Screenshot;

        [STAThread]
        static void Main(string[] args)
        {
            // The layout is in 100%-scaling pixels. As a DPI-aware program only its text followed the
            // screen's scaling, so on a 4K screen at 200% the text outgrew its boxes and the window was cut
            // off (discussion #9). DPI-unaware with GDI scaling instead (-5): Windows draws the whole window
            // at the screen's scaling and keeps the text sharp (Windows 10 1809 and later; older versions
            // stretch it, or lack the call and stay unaware, which also fits).
            try { SetProcessDpiAwarenessContext(new IntPtr(-5)); } catch { }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            if (args.Length >= 2 && args[0] == "--screenshot")
            {
                // Every page as a PNG in the given folder (for the README and for testing), then exit.
                // A third argument "online" checks GitHub first, to show the Updates page filled in.
                bool online = args.Length > 2 && args[2] == "online";
                Screenshot = true;
                var f = new LauncherForm(!online);
                f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                f.Show(); Application.DoEvents();
                if (online) { var until = DateTime.Now.AddSeconds(8); while (DateTime.Now < until) { Application.DoEvents(); Thread.Sleep(50); } }
                f.SaveScreenshots(args[1]);
                return;
            }
            // --save-report [folder]: the report of the last run (ProblemReport) as a ZIP in that folder (else on the
            // desktop), with no window: for testing, and for a helper that collects a report.
            if (args.Length >= 1 && args[0] == "--fix-shortcut") { FixMovedShortcut(); return; }
            if (args.Length >= 1 && args[0] == "--save-report")
            {
                var p = new Paths();
                try { ProblemReport.Save(p, ProblemReport.Classify(Path.Combine(p.Logs, "play.err"), null, -1), args.Length > 1 ? args[1] : null, null); } catch { }
                return;
            }
            // --update-window <install folder> <launcher> [update.ps1 arguments]: the update window (#39), run
            // by "Update now" from a copy of this exe, so the build can replace GT5Launcher.exe meanwhile.
            if (args.Length >= 3 && args[0] == "--update-window")
            {
                var rest = new string[args.Length - 3];
                Array.Copy(args, 3, rest, 0, rest.Length);
                Application.Run(new UpdateForm(args[1], args[2], rest));
                return;
            }
            // One launcher per install: a second start brings the open one to the front instead (two would each write
            // settings.bat over the other's changes, and an update can't replace an open one).
            bool first;
            string dir = AppDomain.CurrentDomain.BaseDirectory.TrimEnd('\\').ToLowerInvariant();
            uint h = 2166136261;   // FNV-1a of the folder: the same name in every run
            foreach (char c in dir) { h ^= c; h *= 16777619; }
            one = new Mutex(true, "Local\\GT5Launcher-" + h.ToString("x8"), out first);
            if (!first) { ShowOther(dir); return; }
            FixMovedShortcut();
            // Update windows of launchers before #103 ran from %TEMP%\GT5Updater*.exe: those copies go (one still
            // running stays, since it can't be deleted).
            try { foreach (string f in Directory.GetFiles(Path.GetTempPath(), "GT5Updater*.exe")) { try { File.Delete(f); } catch { } } } catch { }
            // --play: press Play straight away (a "play directly" shortcut).
            var form = new LauncherForm(false);
            if (Array.IndexOf(args, "--play") >= 0) form.Shown += delegate { form.PlayNow(); };
            Application.Run(form);
            GC.KeepAlive(one);
        }

        // The install folder was moved (to an SSD, another drive): the desktop shortcut the installer made still points
        // at the old place. Started from the new place, the launcher points it here, and only when the shortcut's own
        // target is gone, so another install's shortcut is never taken over. GT5_INSTALL_LNKDIR (as for the installer)
        // names another folder for the shortcut; "--fix-shortcut" does only this and exits (for testing).
        static void FixMovedShortcut()
        {
            try
            {
                string me = Application.ExecutablePath;
                if (!string.Equals(Path.GetFileName(me), "GT5Launcher.exe", StringComparison.OrdinalIgnoreCase)) return;
                string where = Environment.GetEnvironmentVariable("GT5_INSTALL_LNKDIR");
                if (string.IsNullOrEmpty(where)) where = Environment.GetFolderPath(Environment.SpecialFolder.Desktop);
                string lnk = Path.Combine(where, "Gran Turismo 5 (PC).lnk");
                if (!File.Exists(lnk)) return;
                Type shellType = Type.GetTypeFromProgID("WScript.Shell");
                if (shellType == null) return;
                object shell = Activator.CreateInstance(shellType);
                object sc = shellType.InvokeMember("CreateShortcut", BindingFlags.InvokeMethod, null, shell, new object[] { lnk });
                Type st = sc.GetType();
                string target = st.InvokeMember("TargetPath", BindingFlags.GetProperty, null, sc, null) as string;
                if (string.IsNullOrEmpty(target) || File.Exists(target)) return;
                if (!string.Equals(Path.GetFileName(target), "GT5Launcher.exe", StringComparison.OrdinalIgnoreCase)) return;
                string dir = Path.GetDirectoryName(me);
                st.InvokeMember("TargetPath", BindingFlags.SetProperty, null, sc, new object[] { me });
                st.InvokeMember("WorkingDirectory", BindingFlags.SetProperty, null, sc, new object[] { dir });
                string ico = Path.Combine(Path.Combine(dir, "tools"), "gt5.ico");
                if (File.Exists(ico)) st.InvokeMember("IconLocation", BindingFlags.SetProperty, null, sc, new object[] { ico + ",0" });
                st.InvokeMember("Save", BindingFlags.InvokeMethod, null, sc, null);
            }
            catch { }
        }

        static Mutex one;
        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
        [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
        [DllImport("user32.dll")] static extern bool IsIconic(IntPtr h);

        // The launcher already open from this folder (also one an update renamed while it ran): to the front.
        static void ShowOther(string dir)
        {
            try
            {
                int me = Process.GetCurrentProcess().Id;
                foreach (var p in Process.GetProcesses())
                {
                    try
                    {
                        if (p.Id == me || !p.ProcessName.StartsWith("GT5Launcher", StringComparison.OrdinalIgnoreCase)) continue;
                        if (!string.Equals(Path.GetDirectoryName(p.MainModule.FileName).TrimEnd('\\'), dir, StringComparison.OrdinalIgnoreCase)) continue;
                        IntPtr w = p.MainWindowHandle;
                        if (w == IntPtr.Zero) continue;
                        if (IsIconic(w)) ShowWindow(w, 9);   // SW_RESTORE
                        SetForegroundWindow(w);
                        return;
                    }
                    catch { }
                }
            }
            catch { }
        }
    }

    // ---- Where things are ------------------------------------------------------------------------
    class Paths
    {
        public string Root, Gt5, PlayBat, Settings, Exe, Elf, Logs, Mods, VersionFile, Icon0, Update, Readme, Vol, FixFiles;
        public Paths() : this(AppDomain.CurrentDomain.BaseDirectory) { }
        public Paths(string dir)
        {
            string here = dir.TrimEnd('\\');
            // The launcher sits in the install folder (next to update.ps1); a bare GT5 folder works too.
            if (Directory.Exists(Path.Combine(here, "GT5"))) { Root = here; Gt5 = Path.Combine(here, "GT5"); }
            else { Gt5 = here; Root = Path.GetDirectoryName(here); }
            PlayBat = Path.Combine(Gt5, "play.bat");
            Settings = Path.Combine(Gt5, "settings.bat");
            Exe = Path.Combine(Gt5, "build", "gt5.exe");
            Elf = Path.Combine(Gt5, "input", "EBOOT.elf");
            Logs = Path.Combine(Gt5, "logs");
            Mods = Path.Combine(Gt5, "mods");
            VersionFile = Path.Combine(Root, ".gt5", "version.txt");
            Icon0 = Path.Combine(Gt5, "vfs", "PS3_GAME", "ICON0.PNG");
            Update = Path.Combine(Root, "update.ps1");
            Readme = Path.Combine(Root, "README.md");
            Vol = Path.Combine(Gt5, "vfs", "PS3_GAME", "USRDIR", "GT.VOL");
            FixFiles = Path.Combine(Gt5, "scripts", "fix_game_files.ps1");
        }
        // GT.VOL in pieces (GT.VOL.66600, .66601, ...): a dump made to a FAT32 drive.
        public bool VolInPieces() { return File.Exists(Vol + ".66600"); }
        public string InstalledVersion()
        {
            try { return File.ReadAllLines(VersionFile)[0].Trim(); } catch { return ""; }
        }
    }

    // ---- This PC's graphics cards ------------------------------------------------------------------
    // NVIDIA DLSS runs on an NVIDIA RTX card only, and its frame generation on an RTX 40 series or newer: the
    // launcher offers them only there. The names come from DXGI (every graphics card, also a laptop's NVIDIA chip
    // that drives no screen), else from the display devices.
    class GpuInfo
    {
        public bool Rtx, RtxFrameGen;
        public List<string> Names = new List<string>();

        [ComImport, Guid("770aae78-f26f-4dba-a829-253c83d1b387"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IDXGIFactory1
        {
            void SetPrivateData(); void SetPrivateDataInterface(); void GetPrivateData(); void GetParent();
            void EnumAdapters(); void MakeWindowAssociation(); void GetWindowAssociation(); void CreateSwapChain(); void CreateSoftwareAdapter();
            [PreserveSig] int EnumAdapters1(uint index, out IDXGIAdapter1 adapter);
        }
        [ComImport, Guid("29038f61-3839-4626-91fd-086879011a05"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
        interface IDXGIAdapter1
        {
            void SetPrivateData(); void SetPrivateDataInterface(); void GetPrivateData(); void GetParent();
            void EnumOutputs(); void GetDesc(); void CheckInterfaceSupport();
            [PreserveSig] int GetDesc1(out AdapterDesc1 desc);
        }
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct AdapterDesc1
        {
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string Description;
            public uint VendorId, DeviceId, SubSysId, Revision;
            public UIntPtr DedicatedVideoMemory, DedicatedSystemMemory, SharedSystemMemory;
            public uint LuidLow; public int LuidHigh; public uint Flags;
        }
        [DllImport("dxgi.dll")] static extern int CreateDXGIFactory1(ref Guid riid, [MarshalAs(UnmanagedType.Interface)] out IDXGIFactory1 factory);
        [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
        struct DisplayDevice
        {
            public int cb;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 32)] public string DeviceName;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceString;
            public int StateFlags;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceID;
            [MarshalAs(UnmanagedType.ByValTStr, SizeConst = 128)] public string DeviceKey;
        }
        [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern bool EnumDisplayDevices(string device, uint i, ref DisplayDevice dd, uint flags);

        public static GpuInfo Read()
        {
            var g = new GpuInfo();
            // GT5_LAUNCHER_GPU=<name> (testing): as if that were the only card.
            string test = Environment.GetEnvironmentVariable("GT5_LAUNCHER_GPU");
            if (!string.IsNullOrEmpty(test)) g.Names.Add(test);
            else
            {
                try
                {
                    var iid = typeof(IDXGIFactory1).GUID;
                    IDXGIFactory1 f;
                    if (CreateDXGIFactory1(ref iid, out f) == 0 && f != null)
                    {
                        for (uint i = 0; i < 16; i++)
                        {
                            IDXGIAdapter1 a;
                            if (f.EnumAdapters1(i, out a) != 0 || a == null) break;
                            AdapterDesc1 d;
                            if (a.GetDesc1(out d) == 0 && (d.Flags & 2) == 0 && !string.IsNullOrEmpty(d.Description) && !g.Names.Contains(d.Description.Trim()))
                                g.Names.Add(d.Description.Trim());   // flag 2: a software adapter
                            Marshal.ReleaseComObject(a);
                        }
                        Marshal.ReleaseComObject(f);
                    }
                }
                catch { }
                if (g.Names.Count == 0)
                {
                    try
                    {
                        var dd = new DisplayDevice(); dd.cb = Marshal.SizeOf(typeof(DisplayDevice));
                        for (uint i = 0; EnumDisplayDevices(null, i, ref dd, 0); i++) { if (!g.Names.Contains(dd.DeviceString)) g.Names.Add(dd.DeviceString); dd.cb = Marshal.SizeOf(typeof(DisplayDevice)); }
                    }
                    catch { }
                }
            }
            foreach (var n in g.Names)
            {
                if (n.IndexOf("NVIDIA", StringComparison.OrdinalIgnoreCase) < 0 || !Regex.IsMatch(n, @"\bRTX\b", RegexOptions.IgnoreCase)) continue;
                g.Rtx = true;
                // RTX 40 / 50 series (GeForce "RTX 4070", laptops too), and the Ada and Blackwell workstation cards.
                Match m = Regex.Match(n, @"\bRTX\s+(\d\d)\d\d\b", RegexOptions.IgnoreCase);
                if (Regex.IsMatch(n, @"\b(Ada|Blackwell)\b", RegexOptions.IgnoreCase) ||
                    (m.Success && n.IndexOf("Quadro", StringComparison.OrdinalIgnoreCase) < 0 && int.Parse(m.Groups[1].Value) >= 40))
                    g.RtxFrameGen = true;
            }
            return g;
        }
    }

    // ---- Text in two languages ---------------------------------------------------------------------
    static class T
    {
        public static bool Zh;
        static readonly Dictionary<string, string[]> S = new Dictionary<string, string[]>
        {
            { "subtitle", new[] { "PC recompilation", "PC 重编译版" } },
            { "nav.play", new[] { "Play", "开始" } },
            { "nav.display", new[] { "Display", "画面" } },
            { "nav.controls", new[] { "Controls", "操控" } },
            { "nav.detail", new[] { "Detail", "细节" } },
            { "detail.title", new[] { "Detail: for slow PCs", "细节：适合较慢的电脑" } },
            { "detail.intro", new[] { "On most PCs the processor sets the pace of this game. Each row here takes work away from it, and the picture gets simpler. Nothing changes until you pick something; every row is also in the game's menu (F1).",
                                      "在大多数电脑上，决定本游戏速度的是处理器。这里的每一项都会减轻它的负担，画面也会随之简化。在你选择之前不会有任何改变；每一项在游戏菜单（F1）中也有。" } },
            { "detail.more", new[] { "Resolution (down to 240p), anti-aliasing, shadows and the 30 fps game are on the Display page; the old-console picture is under Colours there.",
                                     "分辨率（最低 240p）、抗锯齿、阴影和 30 帧模式在“画面”页；老主机画面在该页的“色彩”下。" } },
            { "detail", new[] { "Detail", "细节" } },
            { "detail.help", new[] { "How much of the picture to give up for speed, in one step. Lighter: simpler cars sooner, plain shadows. Light: also a simpler track, shorter shadows, no cars in reflections, no spectators. Very light: also no car shadows, fewer shadow layers, no rain on the glass, reflections redrawn less often, 720p, half-size textures, the 30 fps game. 1999: the lowest of everything, no mirror, 240p, big pixels. Each step sets the other rows; change one of them and this says Custom.",
                                     "一步决定为速度放弃多少画面。较轻：车辆更早简化，普通阴影。轻：赛道也简化，阴影更短，反射中不显示车辆，无观众。很轻：车辆不投射阴影，阴影层更少，车窗无雨滴，反射重绘更少，720p，贴图减半，30 帧模式。1999：一切最低，无后视镜，240p，大像素。每一档都会设置其他各项；改动其中任何一项后，这里显示“自定义”。" } },
            { "detail.orig", new[] { "Original", "原始" } },
            { "detail.lighter", new[] { "Lighter", "较轻" } },
            { "detail.light", new[] { "Light", "轻" } },
            { "detail.vlight", new[] { "Very light", "很轻" } },
            { "detail.custom", new[] { "Custom", "自定义" } },
            { "autodetail", new[] { "Automatic detail", "自动细节" } },
            { "autodetail.help", new[] { "While you drive, the game lowers the least noticeable detail for a while when your PC can't keep up, and brings it back when it can. Your own settings stay as they are.",
                                         "驾驶时，如果电脑跟不上，游戏会暂时降低最不显眼的细节，跟得上时再恢复。你自己的设置保持不变。" } },
            { "det.200", new[] { "200 % (more detail)", "200 %（更多细节）" } },
            { "det.50", new[] { "50 % (faster)", "50 %（更快）" } },
            { "det.10", new[] { "10 % (simplest)", "10 %（最简）" } },
            { "cardetail", new[] { "Car detail", "车辆细节" } },
            { "cardetail.help", new[] { "How far away cars switch to simpler models. Lower: simpler cars sooner, less work for the processor.",
                                        "车辆切换为简化模型的距离。越低：车辆越早简化，处理器负担越小。" } },
            { "worlddetail", new[] { "Track detail", "赛道细节" } },
            { "worlddetail.help", new[] { "How far away the track's objects switch to simpler models. Lower: simpler scenery sooner, less work for the processor.",
                                          "赛道物体切换为简化模型的距离。越低：景物越早简化，处理器负担越小。" } },
            { "shadowdist", new[] { "Shadow distance", "阴影距离" } },
            { "shadowdist.help", new[] { "How far from the camera a track's sun shadows reach. Lower: fewer things in the shadow pass, less work for the processor.",
                                         "赛道上太阳阴影离镜头多远为止。越低：阴影绘制的物体越少，处理器负担越小。" } },
            { "shadowlayers", new[] { "Shadow layers", "阴影层数" } },
            { "shadowlayers.help", new[] { "A track's sun shadow is drawn in several layers, near to far. Fewer layers: less work, rougher shadows further away. Off: no sun shadows on the track, the least work.",
                                           "赛道的太阳阴影由近到远分几层绘制。层数越少：负担越小，远处阴影越粗糙。关：赛道上没有太阳阴影，负担最小。" } },
            { "lampshadows", new[] { "Shadows from lamps", "灯光阴影" } },
            { "lampshadows.help", new[] { "How many of a track's own lamps cast shadows (night tracks). Fewer: less work for the processor.",
                                          "赛道自身的灯有多少盏投射阴影（夜间赛道）。越少：处理器负担越小。" } },
            { "lampshadows.one", new[] { "One lamp", "一盏灯" } },
            { "roughest", new[] { "Simplest models", "最简模型" } },
            { "roughest.help", new[] { "On a track everything, the cars too, is drawn as its simplest model at any distance. The plainest picture, the least work.",
                                       "在赛道上，所有物体（包括车辆）在任何距离都用最简模型绘制。画面最朴素，负担最小。" } },
            { "shadowrate", new[] { "Sun shadows redrawn", "太阳阴影重绘" } },
            { "shadowrate.help", new[] { "How often the sun's shadows are redrawn. Less often: less work for the processor, but in a race the shadows of moving cars jump at each redraw and can look like they flicker.",
                                         "太阳阴影多久重绘一次。次数越少，处理器负担越小，但比赛中移动车辆的阴影会在每次重绘时跳动，看起来像闪烁。" } },
            { "envrate", new[] { "Reflections redrawn", "反射重绘" } },
            { "envrate.help", new[] { "How often the surroundings mirrored in the cars' paint are redrawn. Less often: less work for the processor; the reflections lag a little.",
                                      "车漆上映出的周围环境多久重绘一次。次数越少，处理器负担越小；反射会略有滞后。" } },
            { "redraw.every", new[] { "Every frame", "每帧" } },
            { "redraw.30", new[] { "30 times a second", "每秒 30 次" } },
            { "redraw.15", new[] { "15 times a second", "每秒 15 次" } },
            { "redraw.8", new[] { "8 times a second", "每秒 8 次" } },
            { "nointerior", new[] { "No car interiors", "不加载车内饰" } },
            { "nointerior.help", new[] { "The cars of a race are loaded without their cockpit interior, the game's own lighter setting. From the next race. Experimental: the cockpit view may look empty.",
                                         "比赛中的车辆不加载座舱内饰，这是游戏自带的轻量设置。从下一场比赛起生效。实验性：座舱视角可能显得空荡。" } },
            { "racecars", new[] { "Cars in a race", "比赛车辆数" } },
            { "racecars.help", new[] { "The most cars a race starts with: fewer cars is the biggest saving on a slow processor. From the next race. Licence tests, missions and other events that name their own cars keep them. Not in LAN play.",
                                       "一场比赛起步时最多有多少辆车：车越少，对慢速处理器的帮助越大。从下一场比赛起生效。驾照考试、任务等自带车辆名单的赛事保持原样。局域网对战中无效。" } },
            { "nomirror", new[] { "No rear-view mirror", "无后视镜" } },
            { "nomirror.help", new[] { "The picture in the rear-view mirrors of the cockpit view and the bumper view is not drawn, so the game no longer draws the track a second time looking back. The mirror housings are part of the car and still show.",
                                       "不绘制车内视角和保险杠视角后视镜中的画面，游戏不必再向后把赛道绘制一遍。后视镜外壳属于车身，仍会显示。" } },
            { "nocrowd", new[] { "No spectators", "无观众" } },
            { "nocrowd.help", new[] { "The crowd at the trackside is not drawn.", "不绘制赛道边的观众。" } },
            { "noglassfx", new[] { "No rain and dirt on the glass", "车窗无雨滴和污渍" } },
            { "noglassfx.help", new[] { "The cockpit view's rain drops and dirt on the car windows are not run: less work for the processor in that view. The glass itself is still drawn, wet tracks included.",
                                        "不运行座舱视角车窗上的雨滴和污渍效果：该视角下处理器负担更小。车窗玻璃本身照常绘制，湿滑赛道上也一样。" } },
            { "carshadownear", new[] { "Car shadows", "车辆阴影" } },
            { "carshadownear.help", new[] { "Which cars cast a shadow. Fewer: less work for the processor. Your car keeps its shadow; the cars furthest away lose theirs first.",
                                            "哪些车辆投射阴影。越少：处理器负担越小。你的车始终保留阴影；离得最远的车最先失去阴影。" } },
            { "carshadowdist", new[] { "Car shadow distance", "车辆阴影距离" } },
            { "carshadowdist.help", new[] { "Cars further from the camera than this cast no shadow. Your car keeps its shadow.",
                                            "比这更远的车辆不投射阴影。你的车始终保留阴影。" } },
            { "csn.all", new[] { "Every car", "所有车辆" } },
            { "csn.5", new[] { "Yours and the 5 nearest", "你的车和最近的 5 辆" } },
            { "csn.3", new[] { "Yours and the 3 nearest", "你的车和最近的 3 辆" } },
            { "csn.1", new[] { "Yours and the nearest", "你的车和最近的 1 辆" } },
            { "csn.0", new[] { "Only yours", "只有你的车" } },
            { "csd.any", new[] { "Any distance", "任何距离" } },
            { "carnoshadow", new[] { "Cars cast no shadows", "车辆不投射阴影" } },
            { "carnoshadow.help", new[] { "The cars are left out of the shadow pass: less work for the processor. The track's own shadows stay.",
                                          "车辆不参与阴影绘制：减轻处理器负担。赛道自身的阴影保留。" } },
            { "carnoreflect", new[] { "No cars in reflections", "反射中不显示车辆" } },
            { "carnoreflect.help", new[] { "Other cars don't show in a car's paint and glass: less work for the processor. The track still does.",
                                           "车漆和玻璃的反射中不再出现其他车辆：减轻处理器负担。赛道仍会反射。" } },
            { "texdetail", new[] { "Texture detail", "贴图细节" } },
            { "texdetail.help", new[] { "Smaller textures on cars and tracks: a little less work for a slow graphics chip, and the look of an older game.",
                                        "车辆和赛道使用更小的贴图：略微减轻较慢显卡的负担，并带来老游戏的观感。" } },
            { "texdetail.full", new[] { "Full", "完整" } },
            { "texdetail.half", new[] { "Half", "一半" } },
            { "texdetail.quarter", new[] { "Quarter", "四分之一" } },
            { "texdetail.eighth", new[] { "Eighth", "八分之一" } },
            { "texfilter", new[] { "Texture filtering", "贴图过滤" } },
            { "texfilter.help", new[] { "Sharp pixels: the textures on cars and tracks are not smoothed, as on a 1990s console. Only a look.",
                                        "锐利像素：车辆和赛道的贴图不做平滑处理，如同 1990 年代的主机。仅是画面风格。" } },
            { "texfilter.smooth", new[] { "Smooth", "平滑" } },
            { "texfilter.sharp", new[] { "Sharp pixels", "锐利像素" } },
            { "nav.game", new[] { "Game", "游戏" } },
            { "nav.updates", new[] { "Updates", "更新" } },
            { "nav.help", new[] { "Help", "帮助" } },
            { "play", new[] { "PLAY", "开始游戏" } },
            { "running", new[] { "RUNNING", "运行中" } },
            { "ready", new[] { "Ready.", "就绪。" } },
            { "notbuilt", new[] { "The game isn't installed yet: run the installer.", "游戏尚未安装：请运行安装程序。" } },
            { "noelf", new[] { "The install isn't finished: run the installer again.", "安装尚未完成：请再次运行安装程序。" } },
            { "novol", new[] { "The game's data is missing: run the installer again and choose your game.", "缺少游戏数据：请再次运行安装程序并选择你的游戏。" } },
            { "volparts.page", new[] { "The game's data is in pieces: Play joins them first (a few minutes, 12 GB free space).", "游戏数据被分成了多个部分：按“开始游戏”会先合并（几分钟，需 12 GB 可用空间）。" } },
            { "already", new[] { "The game is already running.", "游戏已经在运行。" } },
            { "started", new[] { "Starting the game...", "正在启动游戏..." } },
            { "stopped", new[] { "The game has closed.", "游戏已关闭。" } },
            // The game ended on its own with an exit code that isn't one of its own (0, or 20 / 21 / 22, where it has told
            // the player itself): what Windows recorded goes to GT5\logs\play.err, not here. The report line's buttons
            // follow it (ProblemReport).
            { "crashed", new[] { "The game stopped unexpectedly.", "游戏意外停止。" } },
            // After a freeze or a start that showed nothing, the same line (ProblemReport).
            { "rep.freeze", new[] { "The game stopped responding.", "游戏停止响应。" } },
            { "rep.nostart", new[] { "The game didn't start properly.", "游戏未能正常启动。" } },
            { "rep.save", new[] { "Save a report", "保存报告" } },
            { "rep.page", new[] { "Open the report page", "打开报告页面" } },
            { "rep.hide", new[] { "Hide", "隐藏" } },
            { "rep.saved", new[] { "Report saved: attach it on the report page.", "报告已保存：请在报告页面附上它。" } },
            { "rep.notsaved", new[] { "The report couldn't be saved.", "无法保存报告。" } },
            { "nostart", new[] { "The game couldn't be started.", "无法启动游戏。" } },
            // The game stopped at its start: it was built on a PC with another processor (src/gt5_cpuguard.c, exit code
            // 22, after the install folder moved here). Update now builds it for this one (update.ps1 reads the same line).
            { "cpu.status", new[] { "The game was built for another processor: Update now builds it for this PC.", "游戏是为另一种处理器构建的：点击“立即更新”即可为这台电脑重新构建。" } },
            { "cpu.ask", new[] { "Build the game for this PC?", "为这台电脑构建游戏？" } },
            { "cpu.text", new[] { "This copy of the game was built on a PC with another processor. Update now builds it for this one; it takes a while, like the first install. Saves and settings stay.", "此游戏副本是在另一种处理器的电脑上构建的。“立即更新”会为这台电脑重新构建，与首次安装一样需要一些时间。存档和设置会保留。" } },
            { "cpu.old", new[] { "This PC's processor is too old for the game.", "这台电脑的处理器太旧，无法运行本游戏。" } },
            // The last update was stopped before the game was built (update.ps1's note .gt5\build-pending.txt).
            { "upd.unfinished", new[] { "The last update didn't finish: Update now completes it.", "上次更新没有完成：点击“立即更新”即可完成。" } },
            { "version", new[] { "Version", "版本" } },
            { "devbuild", new[] { "development build", "开发版本" } },
            // Display. The rows say what the game's own menu says (ps3recomp runtime\settings\gt5_settings_table.h).
            { "res", new[] { "Resolution", "分辨率" } },
            { "aa", new[] { "Anti-aliasing", "抗锯齿" } },
            { "aa.off", new[] { "Off", "关" } },
            { "aa.smaa", new[] { "SMAA", "SMAA" } },
            { "aa.dlaa", new[] { "DLAA", "DLAA" } },
            { "aa.q", new[] { "DLSS: Quality", "DLSS：质量" } },
            { "aa.b", new[] { "DLSS: Balanced", "DLSS：平衡" } },
            { "aa.p", new[] { "DLSS: Performance", "DLSS：性能" } },
            { "aa.u", new[] { "DLSS: Ultra Performance", "DLSS：超级性能" } },
            { "aa.c", new[] { "DLSS: custom scale", "DLSS：自定义比例" } },
            { "aa.fsr_aa", new[] { "FSR: Native AA", "FSR：原生抗锯齿" } },
            { "aa.fsr_q", new[] { "FSR: Quality", "FSR：质量" } },
            { "aa.fsr_b", new[] { "FSR: Balanced", "FSR：平衡" } },
            { "aa.fsr_p", new[] { "FSR: Performance", "FSR：性能" } },
            { "shadows", new[] { "Shadows", "阴影" } },
            { "shadows.standard", new[] { "Standard", "标准" } },
            { "shadows.high", new[] { "High", "高" } },
            { "shadows.ultra", new[] { "Ultra", "极高" } },
            // New shaders (LD_SHADERS), as the game's menu says it (gt5_settings_table.h, k_ch_shaders).
            { "shaders", new[] { "Asynchronous shader loading", "异步着色器加载" } },
            { "shaders.wait", new[] { "Off", "关" } },
            { "shaders.bg", new[] { "On", "开" } },
            // The NVIDIA DLSS row under Anti-aliasing (an add-on: see class Addon). [[...]] is the link.
            { "dlss.name", new[] { "NVIDIA DLSS", "NVIDIA DLSS" } },
            { "dlss.note", new[] { "From NVIDIA, about 60 MB. Adding it accepts [[NVIDIA's licence]].", "来自 NVIDIA，约 60 MB。添加即表示接受 [[NVIDIA 的许可协议]]。" } },
            { "dlss.note.added", new[] { "NVIDIA's software, under [[NVIDIA's licence]].", "NVIDIA 的软件，适用 [[NVIDIA 的许可协议]]。" } },
            { "dlss.title.add", new[] { "Adding NVIDIA DLSS", "正在添加 NVIDIA DLSS" } },
            { "dlss.title.remove", new[] { "Removing NVIDIA DLSS", "正在移除 NVIDIA DLSS" } },
            { "dlss.ask.remove", new[] { "Remove NVIDIA DLSS?", "移除 NVIDIA DLSS？" } },
            { "dlss.ask.remove.text", new[] { "Anti-aliasing goes back to Off. You can add it again any time.", "抗锯齿会改回关闭。之后可随时再次添加。" } },
            { "dlss.added", new[] { "NVIDIA DLSS is ready: pick a mode in Anti-aliasing.", "NVIDIA DLSS 已就绪：在“抗锯齿”中选择模式即可。" } },
            { "dlss.notadded", new[] { "NVIDIA DLSS wasn't added.", "未添加 NVIDIA DLSS。" } },
            { "dlss.removed", new[] { "NVIDIA DLSS is removed.", "已移除 NVIDIA DLSS。" } },
            { "dlss.notremoved", new[] { "NVIDIA DLSS wasn't removed.", "未能移除 NVIDIA DLSS。" } },
            { "dlss.first", new[] { "Add NVIDIA DLSS first (the button below).", "请先添加 NVIDIA DLSS（下面的按钮）。" } },
            { "addon.add", new[] { "Add", "添加" } },
            { "addon.adding", new[] { "Adding...", "正在添加…" } },
            { "addon.added", new[] { "Added", "已添加" } },
            { "addon.remove", new[] { "Remove", "移除" } },
            { "addon.removing", new[] { "Removing...", "正在移除…" } },
            { "shape", new[] { "Screen shape", "画面比例" } },
            { "shape.help", new[] { "", "" } },
            { "shape.auto", new[] { "Auto (your monitor)", "自动（跟随显示器）" } },
            { "vmode", new[] { "Game's video mode", "游戏视频模式" } },
            { "vmode.help", new[] { "On a screen wider than 16:9, the game's 720p mode draws races at the full width, so they are sharper across. Not every screen is drawn wide, and the screens before a race take more graphics card time. Resolution sets how sharp either mode is drawn.", "在比 16:9 更宽的屏幕上，游戏的 720p 模式会按全宽绘制比赛画面，横向更清晰。并非每个画面都按宽屏绘制，赛前画面也更占显卡。两种模式的清晰度都由“分辨率”决定。" } },
            { "vmode.1080", new[] { "1080p (default)", "1080p（默认）" } },
            { "vmode.720", new[] { "720p, drawn wide on wide screens", "720p（宽屏时按全宽绘制）" } },
            { "fill", new[] { "Fill the screen", "铺满画面" } },
            { "fill.on", new[] { "On (no black border)", "开（无黑边）" } },
            { "fill.off", new[] { "Off (sharper, black border)", "关（更清晰，有黑边）" } },
            { "conv", new[] { "Smooth the final picture (test)", "平滑最终画面（测试）" } },
            { "conv.help", new[] { "The game's last copy of the 3D picture to the screen is read smoothed, as RPCS3 reads it. Off reads it sharp, as before, which can turn small bright details such as rain drops on the windscreen into hard squares. A test: the picture may look a little softer. From the next start.", "游戏把 3D 画面最后复制到屏幕时进行平滑读取，与 RPCS3 相同。关闭则与以前一样锐利读取，挡风玻璃上的雨滴等细小明亮的细节可能变成硬方块。测试功能：画面可能稍微柔和一些。下次启动生效。" } },
            { "window", new[] { "Window", "窗口" } },
            { "window.help", new[] { "", "" } },
            { "window.windowed", new[] { "Window", "窗口模式" } },
            { "window.max", new[] { "Maximized window", "最大化窗口" } },
            { "window.borderless", new[] { "Borderless full screen", "无边框全屏" } },
            { "monitor", new[] { "Monitor", "显示器" } },
            { "monitor.help", new[] { "", "" } },
            { "monitor.mouse", new[] { "Where the mouse is", "鼠标所在的显示器" } },
            { "monitor.main", new[] { "(main)", "（主）" } },
            { "size", new[] { "Window size", "窗口大小" } },
            { "size.help", new[] { "", "" } },
            { "size.default", new[] { "Default", "默认" } },
            { "speed", new[] { "Frame rate", "帧率" } },
            { "intro", new[] { "Skip the opening movie", "跳过开场动画" } },
            { "intro.help", new[] { "", "" } },
            // LAN play (BuildLanPage): two or more PCs on one network race each other (the Master Mod's LAN Battle).
            { "nav.lan", new[] { "LAN play", "局域网对战" } },
            { "lan.on", new[] { "Play on a local network", "在局域网中对战" } },
            { "lan.on.help", new[] { "Race other PCs on the same network: in the game, Online Race > LAN Battle.", "与同一网络中的其他电脑比赛：在游戏中选择 Online Race > LAN Battle。" } },
            { "lan.need", new[] { "Needs game update 2.11 with the Master Mod (Help > GT5 Master Mod).", "需要游戏更新 2.11 和 Master Mod（帮助 > GT5 Master Mod）。" } },
            { "lan.name.help", new[] { "The others see it in the room with the last number of this PC's address, like Jess-23. Letters A-Z, digits, - and _ only.", "其他人在房间里会看到这个名字，后面加上这台电脑地址的最后一个数字，例如 Jess-23。只能使用英文字母、数字、- 和 _。" } },
            { "lan.ip", new[] { "This PC", "这台电脑" } },
            { "lan.ip.help", new[] { "The network the other PCs are on. Give them this address.", "其他电脑所在的网络。把这个地址告诉他们。" } },
            { "lan.ip.none", new[] { "No network found", "未找到网络" } },
            { "lan.peers", new[] { "Other PCs", "其他电脑" } },
            { "lan.peers.help", new[] { "Their addresses, when their rooms don't show up. Separate them with commas.", "如果看不到他们的房间，在这里填写他们的地址，用逗号分隔。" } },
            { "lan.pw", new[] { "LAN password", "局域网密码" } },
            { "lan.pw.help", new[] { "Optional. With one, what the game sends on the network is encrypted, and only PCs with the same password see each other's rooms. Every PC needs the same one. Letters, digits, spaces, - and _.", "可选。设置后，游戏在网络上发送的数据会被加密，只有密码相同的电脑才能看到彼此的房间。每台电脑都要填写相同的密码。只能使用英文字母、数字、空格、- 和 _。" } },
            { "lan.fw", new[] { "Windows may ask once whether the game may use the network: allow it.", "Windows 可能会询问一次是否允许游戏使用网络：请允许。" } },
            // Online parties (BuildPartyPage): LAN play over the internet, a player hosting, through GT5Link.exe.
            { "nav.party", new[] { "Online parties", "在线联机" } },
            { "party.show", new[] { "Online parties (test version)", "在线联机（测试版）" } },
            { "party.show.help", new[] { "Adds the Online parties page: LAN play over the internet, with a party list to find each other. New, and not yet tried between two real PCs.", "添加“在线联机”页面：通过互联网进行局域网对战，并用派对列表找到彼此。这是新功能，还没有在两台真实电脑之间试过。" } },
            { "party.intro", new[] { "Race players over the internet. One player hosts, the race goes straight between your PCs, and the party list only brings you together.", "通过互联网与其他玩家比赛。由一名玩家做主机，比赛数据直接在你们的电脑之间传输，派对列表只负责让你们找到彼此。" } },
            { "party.list", new[] { "Open parties", "开放的派对" } },
            { "party.refresh", new[] { "Refresh", "刷新" } },
            { "party.loading", new[] { "Loading the parties...", "正在载入派对…" } },
            { "party.none", new[] { "No open parties right now. Open one below and share its code.", "现在没有开放的派对。可以在下面开一个，并分享它的代码。" } },
            { "party.offline", new[] { "The party list can't be reached right now.", "现在无法连接派对列表。" } },
            { "party.code", new[] { "Code", "代码" } },
            { "party.pw", new[] { "Password", "密码" } },
            { "party.join", new[] { "Join", "加入" } },
            { "party.open", new[] { "Open a party", "开一个派对" } },
            { "party.name", new[] { "Name", "名称" } },
            { "party.defname", new[] { "{0}'s party", "{0} 的派对" } },
            // The name an unnamed party gets when "Show my name" is unticked: the host's name stays out of public lists.
            { "party.defname.hidden", new[] { "Online party", "在线派对" } },
            { "party.slots", new[] { "Players", "人数" } },
            { "party.note", new[] { "Note", "备注" } },
            { "party.openbtn", new[] { "Open party", "开派对" } },
            { "party.other", new[] { "another version", "版本不同" } },
            { "party.full", new[] { "full", "已满" } },
            { "party.host", new[] { "host", "主机" } },
            { "party.you", new[] { "you", "你" } },
            { "party.leave", new[] { "Leave", "离开" } },
            { "party.invite", new[] { "Copy invite", "复制邀请" } },
            { "party.copied", new[] { "Invite copied: paste it in Discord.", "邀请已复制：粘贴到 Discord 即可。" } },
            { "party.info", new[] { "Code {0}  ·  you are player {1}", "代码 {0}  ·  你是第 {1} 位玩家" } },
            { "party.st.direct", new[] { "connected", "已连接" } },
            { "party.st.via", new[] { "connected through {0}", "经由 {0} 连接" } },
            { "party.st.connecting", new[] { "connecting", "连接中" } },
            { "party.st.reconnecting", new[] { "reconnecting", "重新连接中" } },
            { "party.starting", new[] { "Getting into the party...", "正在进入派对…" } },
            { "party.inplay", new[] { "Press Play to start the game in this party. In the game: Online Race > LAN Battle. The host makes the room and the others join it.", "按“开始游戏”在这个派对中启动游戏。在游戏中选择 Online Race > LAN Battle。主机创建房间，其他人加入。" } },
            { "party.ping", new[] { "Your ping to the host: {0} ms", "你到主机的延迟：{0} 毫秒" } },
            { "party.ishost", new[] { "You are the host.", "你是主机。" } },
            { "party.better", new[] { "{0} would be a better host: the highest ping in the party would be {1} ms instead of {2} ms.", "{0} 做主机会更好：派对中最高的延迟会是 {1} 毫秒，而不是 {2} 毫秒。" } },
            { "party.options", new[] { "If each player hosted (highest ping / average):", "如果由每位玩家做主机（最高延迟 / 平均）：" } },
            { "party.err.gone", new[] { "The party has closed.", "派对已关闭。" } },
            { "party.err.unreach", new[] { "The party list can't be reached right now. Check the internet connection and try again.", "现在无法连接派对列表。请检查网络连接后再试。" } },
            { "party.err.refused", new[] { "Couldn't join: {0}", "无法加入：{0}" } },
            { "party.err.code", new[] { "A party code has 6 letters and digits.", "派对代码由 6 个字母和数字组成。" } },
            { "party.err.nolink", new[] { "GT5Link.exe isn't there yet: run Update.bat once.", "还没有 GT5Link.exe：请运行一次 Update.bat。" } },
            { "party.nobat", new[] { "play.bat couldn't be prepared for the party.", "无法为派对准备 play.bat。" } },
            { "party.fw", new[] { "Windows may ask once whether GT5Link may use the network: allow it.", "Windows 可能会询问一次是否允许 GT5Link 使用网络：请允许。" } },
            { "party.help", new[] { "Help", "帮助" } },
            { "party.tips.title", new[] { "Online parties: how it works", "在线联机：使用方法" } },
            { "party.tips", new[] {
                "Hosting\r\n" +
                "•  Open a party here, press Play, then in the game: Online Race > LAN Battle > Create New.\r\n" +
                "•  Copy invite and paste the line in Discord, or tell your friends the 6-character code.\r\n\r\n" +
                "Joining\r\n" +
                "•  Pick a party in the list (or type its code) and Join. Press Play, then Online Race > LAN Battle and pick the host's room (Triangle refreshes the list).\r\n\r\n" +
                "Everyone needs\r\n" +
                "•  Game update 2.11 with the same Master Mod version, and a car in the garage. Parties on another version are greyed in the list.\r\n" +
                "•  The game started with Play while in the party. Windows may ask once whether GT5Link may use the network: allow it.\r\n\r\n" +
                "Ping\r\n" +
                "•  Each player's ping shows in the party. Under 80 ms is smooth; over 150 ms other cars may jump.\r\n" +
                "•  The page lists how the highest and average ping would look with each player as the host. If another player would be clearly better, the host can Leave and that player opens a new party.\r\n\r\n" +
                "If something doesn't work\r\n" +
                "•  \"Reconnecting\": that player's connection dropped. It keeps trying, through another player when it can, and a PC that restarts gets its place back within 2 minutes.\r\n" +
                "•  No room in the game: check that everyone is in the same party and started the game from here, and has the same game version.\r\n" +
                "•  Still stuck: Save logs, then ask on Discord with the zip file.",
                "做主机\r\n" +
                "•  在这里开一个派对，按“开始游戏”，然后在游戏中选择 Online Race > LAN Battle > Create New。\r\n" +
                "•  点“复制邀请”并粘贴到 Discord，或把 6 位代码告诉朋友。\r\n\r\n" +
                "加入\r\n" +
                "•  在列表中选择派对（或输入代码）并点“加入”。按“开始游戏”，然后选择 Online Race > LAN Battle，选主机的房间（三角键刷新列表）。\r\n\r\n" +
                "每个人都需要\r\n" +
                "•  游戏更新 2.11 和相同版本的 Master Mod，车库里至少有一辆车。版本不同的派对在列表中显示为灰色。\r\n" +
                "•  在派对中用“开始游戏”启动游戏。Windows 可能会询问一次是否允许 GT5Link 使用网络：请允许。\r\n\r\n" +
                "延迟\r\n" +
                "•  派对中会显示每位玩家的延迟。低于 80 毫秒很流畅；高于 150 毫秒时其他车可能会跳动。\r\n" +
                "•  页面会列出由每位玩家做主机时的最高和平均延迟。如果另一位玩家明显更合适，主机可以离开，由那位玩家开新的派对。\r\n\r\n" +
                "遇到问题时\r\n" +
                "•  “重新连接中”：那位玩家的连接断了。它会一直重试，能的话经由其他玩家连接；电脑重启后 2 分钟内会回到原来的位置。\r\n" +
                "•  游戏里看不到房间：确认大家在同一个派对、都从这里启动游戏，并且游戏版本相同。\r\n" +
                "•  仍然不行：保存日志，然后带着压缩文件到 Discord 提问。" } },
            { "party.ask", new[] { "Ask on Discord", "到 Discord 提问" } },
            { "party.close", new[] { "Close", "关闭" } },
            { "party.tip.list", new[] { "Open parties. Double-click one to join it. Greyed: another game version, or full.", "开放的派对。双击即可加入。灰色：游戏版本不同，或已满。" } },
            { "party.tip.code", new[] { "The party's 6-character code, from the list or from an invite.", "派对的 6 位代码，来自列表或邀请。" } },
            { "party.tip.pw", new[] { "Only for a party with a padlock: the host gives you the password.", "只有带锁的派对需要：密码由主机告诉你。" } },
            { "party.tip.slots", new[] { "How many players can join, you included.", "最多可加入的人数，包括你自己。" } },
            { "party.tip.note", new[] { "Shown in the list: the cars, the rules, a time.", "显示在列表中：用什么车、规则、时间等。" } },
            { "party.tip.open", new[] { "Opens a party with you as the host. Then press Play and create the room in the game.", "开一个由你做主机的派对。然后按“开始游戏”，在游戏中创建房间。" } },
            { "party.tip.invite", new[] { "Copies a line with the code to paste in Discord.", "复制一行带代码的文字，可以粘贴到 Discord。" } },
            { "party.tip.leave", new[] { "Leaves the party. If you are the host, the party closes for everyone.", "离开派对。如果你是主机，派对会为所有人关闭。" } },
            { "party.tip.members", new[] { "Everyone in the party, with their connection and ping to you.", "派对中的每个人，以及他们的连接和到你的延迟。" } },
            { "party.vis", new[] { "Who can find it", "谁能找到它" } },
            { "party.public", new[] { "Public (listed)", "公开（显示在列表中）" } },
            { "party.private", new[] { "Private (code only)", "私密（只能凭代码加入）" } },
            { "party.showname", new[] { "Show my name in public lists", "在公开列表中显示我的名字" } },
            { "party.hidden", new[] { "Hidden driver", "隐藏的车手" } },
            { "party.totals", new[] { "{0} open  ·  {1} players", "{0} 个开放  ·  {1} 位玩家" } },
            { "party.drivers", new[] { "Drivers: {0}", "车手：{0}" } },
            { "party.needpw", new[] { "This party has a password: type it next to Password, then press Join.", "这个派对有密码：在“密码”旁输入后，再按“加入”。" } },
            { "party.info.hidden", new[] { "your name is hidden in public lists", "你的名字在公开列表中隐藏" } },
            { "party.st.lobby", new[] { "through the lobby relay", "经由大厅中继" } },
            { "party.st.unreach", new[] { "can't be reached yet", "暂时无法连接" } },
            { "party.unreach", new[] { "Can't reach {0} yet: no direct path has worked so far. The link keeps trying by itself. If it stays like this, the help (?) on this page has what to try.",
                                       "暂时无法连接 {0}：到目前为止还没有可用的直接连接。连接程序会自己继续尝试。如果一直这样，可以看看本页的帮助 (?)。" } },
            { "party.unreach.relay", new[] { "Can't reach {0} yet: there is no direct path, and the lobby relay isn't available right now. The link keeps trying by itself.",
                                             "暂时无法连接 {0}：没有直接连接，大厅中继现在也不可用。连接程序会自己继续尝试。" } },
            { "party.tip.vis", new[] { "Public: the party is in the list for everyone. Private: it isn't in any list, and players join with its code (Copy invite puts it on the clipboard).",
                                       "公开：所有人都能在列表中看到这个派对。私密：它不在任何列表中，玩家凭代码加入（“复制邀请”会复制代码）。" } },
            { "party.tip.showname", new[] { "Untick to show as \"Hidden driver\" in public lists. The members of your party still see your name.",
                                            "取消勾选后，你在公开列表中显示为“隐藏的车手”。派对里的成员仍然能看到你的名字。" } },
            // The host's Kick (a button on each other player's row, or a right-click), and why a player is out of a party.
            { "party.kick", new[] { "Kick", "踢出" } },
            { "party.kick.menu", new[] { "Kick {0} from the party", "将 {0} 踢出派对" } },
            { "party.kick.title", new[] { "Kick a player", "踢出玩家" } },
            { "party.kick.ask", new[] { "Kick {0} from the party? They can't join this party again from the same internet connection for 30 minutes.",
                                        "要将 {0} 踢出派对吗？30 分钟内，对方无法从同一网络连接再次加入这个派对。" } },
            { "party.kick.done", new[] { "{0} was kicked from the party.", "{0} 已被踢出派对。" } },
            { "party.kick.fail", new[] { "Couldn't kick {0}: {1}", "无法踢出 {0}：{1}" } },
            { "party.tip.members.host", new[] { "Everyone in the party, with their connection and ping to you. As the host, you can kick a player with the Kick button on their row, or with a right-click.",
                                                "派对中的每个人，以及他们的连接和到你的延迟。作为主机，你可以用该行的“踢出”按钮或右键单击踢出玩家。" } },
            { "party.err.kicked", new[] { "The host removed you from the party. You can join other parties right away, and this one again after 30 minutes.",
                                          "主机把你移出了派对。你可以马上加入其他派对，30 分钟后也可以再次加入这个派对。" } },
            { "party.err.removed", new[] { "You were removed from the party.", "你已被移出派对。" } },
            { "party.err.closed", new[] { "This party was closed.", "这个派对已关闭。" } },
            { "party.err.expired", new[] { "Your place in the party was given up: this PC was out of touch for more than 2 minutes.", "你在派对中的位置已被释放：这台电脑超过 2 分钟没有联系。" } },
            { "party.err.host", new[] { "Couldn't open the party: {0}", "无法开派对：{0}" } },
            // The lobby relay when it says no: what happens and when it works again ({0}: this PC's time of 00:00 UTC).
            { "party.relay.flood", new[] { "The lobby relay is paused for you for 10 minutes: too much was sent through it at once. Direct connections still work, and the relay comes back by itself.",
                                           "大厅中继对你暂停 10 分钟：一次通过它发送的数据太多。直接连接仍然可用，中继之后会自动恢复。" } },
            { "party.relay.party", new[] { "This party has used its share of the lobby relay for today. It works again at {0}. Direct connections still work.",
                                           "这个派对今天的大厅中继额度已用完。{0} 后恢复。直接连接仍然可用。" } },
            { "party.relay.address", new[] { "Your internet connection has used its share of the lobby relay for today. It works again at {0}. Direct connections still work.",
                                             "你的网络连接今天的大厅中继额度已用完。{0} 后恢复。直接连接仍然可用。" } },
            { "party.relay.day", new[] { "The lobby relay has reached today's limit for everyone. It works again at {0}. Direct connections still work.",
                                         "大厅中继今天的总额度已用完。{0} 后恢复。直接连接仍然可用。" } },
            { "party.relay.busy", new[] { "The lobby relay isn't available right now. The link tries again by itself.", "大厅中继现在不可用。连接程序会自己再试。" } },
            // The party list's answers when hosting or joining is refused (its English sentences, in the player's language).
            { "party.no.hostban", new[] { "Parties can't be opened from this internet connection.", "无法从这个网络连接开派对。" } },
            { "party.no.joinban", new[] { "Parties can't be joined from this internet connection.", "无法从这个网络连接加入派对。" } },
            { "party.no.open3", new[] { "This internet connection already has 3 open parties. Close one first.", "这个网络连接已经开了 3 个派对。请先关闭一个。" } },
            { "party.no.hour", new[] { "Too many new parties from this internet connection in the last hour. Try again later.", "这个网络连接在过去一小时内开的派对太多了。请稍后再试。" } },
            { "party.no.joins", new[] { "Too many tries to join from this internet connection. Wait a few minutes and try again.", "这个网络连接尝试加入的次数太多了。请等几分钟再试。" } },
            { "party.no.kicked", new[] { "The host removed you from this party. You can join it again after 30 minutes.", "主机把你移出了这个派对。30 分钟后可以再次加入。" } },
            { "party.no.pwparty", new[] { "Too many wrong passwords for this party. Wait a few minutes and try again.", "这个派对的密码错误次数太多了。请等几分钟再试。" } },
            { "party.no.pwaddr", new[] { "Too many wrong passwords from this internet connection. Wait a few minutes and try again.", "这个网络连接输错密码的次数太多了。请等几分钟再试。" } },
            { "party.no.seats", new[] { "Too many players from this internet connection are in parties already.", "这个网络连接已经有太多玩家在派对中了。" } },
            { "party.no.pw", new[] { "Wrong password.", "密码错误。" } },
            { "party.no.code", new[] { "There is no open party with that code.", "没有使用这个代码的开放派对。" } },
            { "party.no.full", new[] { "The party is full.", "派对已满。" } },
            { "party.no.lobbyfull", new[] { "The party list is full right now. Try again later.", "派对列表现在已满。请稍后再试。" } },
            { "uname", new[] { "Player name", "玩家名称" } },
            { "uname.help", new[] { "The name the game shows on GT Life and beside the other drivers in a race, up to 16 characters. Empty: User. Used from the next start of the game.",
                                    "游戏在 GT Life 和比赛中与其他车手并列显示的名字，最多 16 个字符。留空为 User。下次启动游戏时生效。" } },
            { "speed.full", new[] { "60 fps", "60 fps" } },
            { "speed.30", new[] { "30 fps", "30 fps" } },
            { "framegen", new[] { "Frame generation", "帧生成" } },
            { "fgmult", new[] { "Multiplier", "倍数" } },
            { "fg.off", new[] { "Off", "关" } },
            { "fg.on", new[] { "On", "开" } },
            { "fgmethod", new[] { "Generator", "生成器" } },
            { "fgmethod.auto", new[] { "Auto (best available)", "自动（最佳可用）" } },
            { "fgmethod.builtin", new[] { "Built-in", "内置" } },
            { "vsync", new[] { "Vertical sync", "垂直同步" } },
            { "vsync.on", new[] { "On", "开" } },
            { "vsync.off", new[] { "Off", "关" } },
            // The AMD FSR 3 row (an add-on, like NVIDIA DLSS).
            { "fsr.name", new[] { "AMD FSR 3", "AMD FSR 3" } },
            { "fsr.note", new[] { "From AMD, about 70 MB.", "来自 AMD，约 70 MB。" } },
            { "fsr.note.added", new[] { "", "" } },
            { "fsr.title.add", new[] { "Adding AMD FSR 3", "正在添加 AMD FSR 3" } },
            { "fsr.title.remove", new[] { "Removing AMD FSR 3", "正在移除 AMD FSR 3" } },
            { "fsr.ask.remove", new[] { "Remove AMD FSR 3?", "移除 AMD FSR 3？" } },
            { "fsr.ask.remove.text", new[] { "Frame generation will use another generator, and FSR anti-aliasing goes off. You can add it again any time.", "帧生成将改用其他生成器，FSR 抗锯齿也会关闭。之后可随时再次添加。" } },
            { "fsr.added", new[] { "AMD FSR 3 is ready.", "AMD FSR 3 已就绪。" } },
            { "fsr.notadded", new[] { "AMD FSR 3 wasn't added.", "未添加 AMD FSR 3。" } },
            { "fsr.removed", new[] { "AMD FSR 3 is removed.", "已移除 AMD FSR 3。" } },
            { "fsr.notremoved", new[] { "AMD FSR 3 wasn't removed.", "未能移除 AMD FSR 3。" } },
            { "fsr.first", new[] { "Add AMD FSR 3 first (the button below).", "请先添加 AMD FSR 3（下面的按钮）。" } },
            { "renderer", new[] { "Renderer", "渲染器" } },
            { "renderer.dx12", new[] { "DirectX 12", "DirectX 12" } },
            { "renderer.vk", new[] { "Vulkan (experimental)", "Vulkan（实验性）" } },
            // Under Renderer while Vulkan is chosen: the rows it does nothing with yet are greyed.
            { "renderer.dx12only", new[] { "Greyed settings need DirectX 12.", "灰色的设置需要 DirectX 12。" } },
            { "camera", new[] { "Camera", "视角" } },
            { "cockpit.game", new[] { "As in the game", "游戏原样" } },
            { "cpreset", new[] { "Camera preset", "视角预设" } },
            { "cpreset.help", new[] { "A preset is the camera settings below under one name: pick one to apply it, then change anything you like. Save keeps the settings as they are now as a preset of your own.",
                                      "预设是下面这些视角设置的一个组合：选择即可应用，之后仍可随意调整。“保存”会把当前设置存为你自己的预设。" } },
            { "cpreset.custom", new[] { "Your own settings", "自定义设置" } },
            { "cpreset.sim", new[] { "Steering wheel: narrow and steady", "方向盘：窄视野、稳定" } },
            { "cpreset.wide", new[] { "Wide view", "宽视野" } },
            { "cpreset.steady", new[] { "Steady view", "稳定视角" } },
            { "cpreset.turns", new[] { "Controller: look into turns", "手柄：转弯时看向弯道" } },
            { "cpreset.saveas", new[] { "Save as a preset", "保存为预设" } },
            { "cfov", new[] { "Cockpit field of view", "车内视野" } },
            { "cfov.help", new[] { "", "" } },
            { "ofov", new[] { "Outside views' field of view", "车外视野" } },
            { "ofov.help", new[] { "Bumper, roof and chase views.", "保险杠、车顶和追尾视角。" } },
            { "chdist", new[] { "Chase view distance", "追尾视角距离" } },
            { "chdist.help", new[] { "Against each car's own. Lower is closer.", "以每辆车自己的距离为准。数值越低越近。" } },
            { "chhigh", new[] { "Chase view height", "追尾视角高度" } },
            { "chhigh.help", new[] { "Against each car's own. Lower is nearer the road.", "以每辆车自己的高度为准。数值越低越贴近路面。" } },
            { "orbit", new[] { "Look around with the right stick", "右摇杆环视" } },
            { "orbit.help", new[] { "The controller's right stick swings the chase camera around your car and turns the bumper, cockpit and roof views to the side; let go and it swings back.", "手柄右摇杆让追尾镜头绕车转动，并让保险杠、车内和车顶视角转向侧面，松开后回到原位。" } },
            { "cfov.wider", new[] { "{0}° wider", "加宽 {0}°" } },
            { "cfov.narrower", new[] { "{0}° narrower", "缩小 {0}°" } },
            { "cseat", new[] { "Seat forward / back", "座椅前后" } },
            { "cseat.help", new[] { "", "" } },
            { "cseat.fwd", new[] { "{0} cm forward", "向前 {0} 厘米" } },
            { "cseat.back", new[] { "{0} cm back", "向后 {0} 厘米" } },
            { "cheight", new[] { "Seat height", "座椅高度" } },
            { "cheight.up", new[] { "{0} cm higher", "升高 {0} 厘米" } },
            { "cheight.down", new[] { "{0} cm lower", "降低 {0} 厘米" } },
            { "chead", new[] { "Head movement", "头部晃动" } },
            { "chead.help", new[] { "How much the driver's head moves with braking, corners and bumps.", "刹车、过弯和颠簸时驾驶员头部的晃动幅度。" } },
            { "chead.none", new[] { "None", "无" } },
            { "clevel", new[] { "Keep the horizon level", "保持地平线水平" } },
            { "clevel.help", new[] { "The cockpit view turns with the car but never tilts sideways.", "车内视角随车转动，但不会左右倾斜。" } },
            { "clook", new[] { "Look into turns", "转弯时看向弯道" } },
            { "clook.help", new[] { "The cockpit view turns toward the steering (wheel, mouse steering or stick), this far at full lock.", "车内视角随转向（方向盘、鼠标转向或摇杆）转动，满舵时转到此角度。" } },
            { "clook.off", new[] { "Off", "关" } },
            // The game's trophies (TrophiesForm, the Play page's line).
            { "tro.title", new[] { "Trophies", "奖杯" } },
            { "tro.button", new[] { "Trophies...", "奖杯..." } },
            { "tro.line", new[] { "Trophies: {0} of {1}", "奖杯：{0} / {1}" } },
            { "tro.count", new[] { "{0} of {1} earned", "已获得 {0} / {1}" } },
            { "tro.intro", new[] { "The game's own trophies, earned as you play. They are kept on this PC (GT5\\gamedata\\trophies) and are not sent to PlayStation Network.", "游戏自带的奖杯，随游玩获得。它们只保存在这台电脑上（GT5\\gamedata\\trophies），不会发送到 PlayStation Network。" } },
            { "tro.hidden", new[] { "Hidden trophy", "隐藏奖杯" } },
            { "tro.hidden.detail", new[] { "Keep playing to find out.", "继续游玩即可揭晓。" } },
            { "tro.earned", new[] { "Earned", "已获得" } },
            { "tro.p", new[] { "Platinum", "白金" } },
            { "tro.g", new[] { "Gold", "金" } },
            { "tro.s", new[] { "Silver", "银" } },
            { "tro.b", new[] { "Bronze", "铜" } },
            { "htrack", new[] { "Head tracking", "头部追踪" } },
            { "htrack.help", new[] { "Your own head turns the driver's in the cockpit view. Needs OpenTrack on this PC (or a phone app) with its output set to \"UDP over network\", address 127.0.0.1 (a phone: this PC's address), and the port below. README: Head tracking.", "在车内视角中，你的头部带动驾驶员的头部。需要本机上的 OpenTrack（或手机应用），输出设为“UDP over network”，地址 127.0.0.1（手机：本机地址），端口见下。详见 README：Head tracking。" } },
            { "htrack.off", new[] { "Off", "关" } },
            { "htrack.pc", new[] { "On: a tracker on this PC", "开：本机上的追踪软件" } },
            { "htrack.net", new[] { "On: from the network too (phone app)", "开：也接收网络（手机应用）" } },
            { "htport", new[] { "Head tracking port", "头部追踪端口" } },
            { "colours", new[] { "Colours", "色彩" } },
            { "collook", new[] { "Colour look", "色彩风格" } },
            { "collook.help", new[] { "Changes the colours of the whole picture, the game's own menus included. The four numbers below work on top of it. DirectX 12 only, and not with frame generation. README: Colour look.", "改变整个画面的色彩，包括游戏自带的菜单。下面四个数值在此基础上叠加。仅限 DirectX 12，开启帧生成时无效。README：Colour look。" } },
            { "collook.vivid", new[] { "Vivid", "鲜艳" } },
            { "collook.warm", new[] { "Warm", "暖色" } },
            { "collook.cool", new[] { "Cool", "冷色" } },
            { "collook.soft", new[] { "Soft", "柔和" } },
            { "collook.mono", new[] { "Black and white", "黑白" } },
            { "lcolour", new[] { "Colour strength", "色彩浓度" } },
            { "lcontrast", new[] { "Contrast", "对比度" } },
            { "lbright", new[] { "Brightness", "亮度" } },
            { "lwarm", new[] { "Warmth", "色温" } },
            { "lnums.help", new[] { "Colour strength and Contrast: 100 is the game's own. Brightness and Warmth: 0 is the game's own; a higher Warmth is more red, a lower one more blue.", "色彩浓度和对比度：100 为游戏原样。亮度和色温：0 为游戏原样；色温越高越偏红，越低越偏蓝。" } },
            { "inrace", new[] { "In a race", "比赛中" } },
            { "hinputs", new[] { "Show pedals and steering", "显示踏板和转向" } },
            { "hinputs.help", new[] { "In a race, bottom right: the steering above, the brake to the left and the accelerator to the right.", "比赛中显示在右下角：上方为转向，左侧为刹车，右侧为油门。" } },
            { "hdelta", new[] { "Show lap time difference", "显示圈速差" } },
            { "hradar", new[] { "Radar", "雷达" } },
            { "hradar.help", new[] { "In a race, a small view from above: your car red in the middle, the cars around it blue (amber when beside you), rings at half the range and at the range.", "比赛中显示一个小俯视图：你的车为红色位于中间，周围的车为蓝色（在你旁边时为琥珀色），圆环分别表示一半范围和完整范围。" } },
            { "hradar.off", new[] { "Off", "关" } },
            { "hradar.on", new[] { "While driving", "驾驶时" } },
            { "hradar.near", new[] { "Only with a car close by", "仅在附近有车时" } },
            { "hradarr", new[] { "Radar range", "雷达范围" } },
            { "hradarr.help", new[] { "How far the radar looks around your car. Cars farther away are left out.", "雷达在你的车周围探测的距离。更远的车不显示。" } },
            { "hradarp", new[] { "Radar position", "雷达位置" } },
            { "hradarp.left", new[] { "Left", "左侧" } },
            { "hradarp.right", new[] { "Right", "右侧" } },
            { "hradarp.bottom", new[] { "Bottom middle", "底部中间" } },
            { "hradars", new[] { "Radar size", "雷达大小" } },
            { "hradars.small", new[] { "Small", "小" } },
            { "hradars.normal", new[] { "Normal", "正常" } },
            { "hradars.large", new[] { "Large", "大" } },
            { "hradarl", new[] { "Radar style", "雷达样式" } },
            { "hradarl.help", new[] { "Standard: rings, the other cars blue (amber beside you). Crosshair: lines through your car, faint rings, light grey cars, and an orange cone toward any car close beside, behind or ahead of you. Minimal: no background, only the cars and a red cone.", "标准：带圆环，其他车为蓝色（在你旁边时为琥珀色）。十字线：穿过你的车的直线、淡淡的圆环、浅灰色的车，并有一个橙色扇形指向紧挨在你旁边、后方或前方的车。极简：没有背景，只有车和红色扇形。" } },
            { "hradarl.std", new[] { "Standard", "标准" } },
            { "hradarl.cross", new[] { "Crosshair", "十字线" } },
            { "hradarl.min", new[] { "Minimal", "极简" } },
            { "hradarp.top", new[] { "Top middle", "顶部中间" } },
            { "hradarp.custom", new[] { "Own place", "自定义位置" } },
            { "hradarp.help", new[] { "Own place: the two rows below say where, in percent of the picture.", "自定义位置：由下面两行设定位置，以画面的百分比表示。" } },
            { "hradarx", new[] { "Own place: left to right", "自定义位置：左右" } },
            { "hradarx.help", new[] { "0 % is the left edge, 50 % the middle, 100 % the right edge. The whole radar stays on the picture.", "0% 为左边缘，50% 为中间，100% 为右边缘。雷达始终完整显示在画面内。" } },
            { "hradary", new[] { "Own place: top to bottom", "自定义位置：上下" } },
            { "hradary.help", new[] { "0 % is the top edge, 50 % the middle, 100 % the bottom edge. The whole radar stays on the picture.", "0% 为上边缘，50% 为中间，100% 为下边缘。雷达始终完整显示在画面内。" } },
            { "hdelta.help", new[] { "This lap against your best whole lap of this drive, at the same place on the track. It shows from the lap after your first whole lap.", "当前圈与本次驾驶中最快完整圈在赛道同一位置的时间差。跑完第一个完整圈后的下一圈开始显示。" } },
            { "tele", new[] { "Send car data to other programs", "向其他程序发送车辆数据" } },
            { "tele.help", new[] { "For dashboards, rev lights and bass shakers: revs, speed, gear, pedals and lap times go out over UDP while you drive. README: Car data for other programs.", "用于仪表盘、转速灯和震动器：驾驶时通过 UDP 发送转速、速度、挡位、踏板和圈速。详见 README：Car data for other programs。" } },
            { "tele.off", new[] { "Off", "关" } },
            { "tele.dirt", new[] { "DiRT Rally format (SimHub, port 20777)", "DiRT Rally 格式（SimHub，端口 20777）" } },
            { "tele.og", new[] { "OutGauge format (rev lights, port 4444)", "OutGauge 格式（转速灯，端口 4444）" } },
            { "lpixels", new[] { "Old-console picture", "老主机画面" } },
            { "lpixels.help", new[] { "Big square pixels and fewer colours, like a late-1990s console. Only a look: the game does not run faster with it. Not with frame generation.",
                                      "大方块像素、较少颜色，像 1990 年代末的主机。仅是画面风格：游戏不会因此变快。开启帧生成时无效。" } },
            { "lpixels.off", new[] { "Off", "关" } },
            { "lpixels.480", new[] { "480 lines", "480 行" } },
            { "lpixels.360", new[] { "360 lines", "360 行" } },
            { "lpixels.240", new[] { "240 lines (1999)", "240 行（1999）" } },
            { "lpixels.144", new[] { "144 lines", "144 行" } },
            { "discord", new[] { "Discord application ID", "Discord 应用 ID" } },
            { "discord.help", new[] { "Shows the game on your Discord profile while you play: the time played, and on track the lap and your position. Make an application at discord.com/developers/applications (its name is what Discord shows) and paste its Application ID here. Empty: off. Used from the next start of the game. README: Discord.",
                                      "游玩时把游戏显示在你的 Discord 个人资料上：已玩时间，在赛道上还有圈数和名次。在 discord.com/developers/applications 创建一个应用（它的名称就是 Discord 显示的名称），然后把它的 Application ID 粘贴到这里。留空：关闭。下次启动游戏时生效。详见 README：Discord。" } },
            { "teleaddr", new[] { "Send it to", "发送到" } },
            { "teleaddr.help", new[] { "Empty: this PC. Another PC or a phone on your network: its address, such as 192.168.1.20. A port can follow: 192.168.1.20:20777.", "留空：本机。网络中的另一台电脑或手机：填其地址，例如 192.168.1.20。可以加端口：192.168.1.20:20777。" } },
            // Controls
            { "triggers", new[] { "Triggers", "扳机键" } },
            { "triggers.drive", new[] { "Throttle and brake", "油门和刹车" } },
            { "triggers.ps3", new[] { "As on a PS3 pad", "与 PS3 手柄相同" } },
            { "symbols", new[] { "Button symbols", "按键图标" } },
            { "symbols.game", new[] { "As in the game", "游戏原样" } },
            { "symbols.xbox", new[] { "Xbox", "Xbox" } },
            { "symbols.keys", new[] { "Keyboard", "键盘" } },
            { "symbols.auto", new[] { "Automatic", "自动" } },
            { "padbg", new[] { "Controller works when the game isn't in front", "游戏不在前台时手柄仍可用" } },
            { "clip", new[] { "Keep the mouse inside the window", "鼠标限制在窗口内" } },
            { "wheel", new[] { "Steering wheel", "方向盘" } },
            { "wheel.help", new[] { "", "" } },
            { "wheel.on", new[] { "Use one if connected", "已连接时使用" } },
            { "wheel.off", new[] { "Don't look for a wheel", "不使用方向盘" } },
            { "range", new[] { "Wheel rotation", "方向盘转角" } },
            { "range.help", new[] { "", "" } },
            { "ffb", new[] { "Force feedback strength", "力反馈强度" } },
            { "ffbinv", new[] { "Forces push the wrong way (invert)", "力反馈方向相反（反转）" } },
            { "pedaldz", new[] { "Pedal dead zone", "踏板死区" } },
            { "mouse", new[] { "Steer with the mouse", "用鼠标转向" } },
            { "mouse.help", new[] { "", "" } },
            { "msens", new[] { "Mouse steering speed", "鼠标转向灵敏度" } },
            { "msens.help", new[] { "", "" } },
            { "msens.normal", new[] { "Normal", "正常" } },
            { "mcenter", new[] { "Wheel straightens by itself", "方向盘自动回正" } },
            { "mcenter.help", new[] { "", "" } },
            { "mcenter.slow", new[] { "Slowly", "慢" } },
            { "mcenter.mid", new[] { "Medium", "中" } },
            { "mcenter.fast", new[] { "Quickly", "快" } },
            { "padsteer", new[] { "Steer with the stick, without delay", "用摇杆转向，无延迟" } },
            { "padsteer.help", new[] { "", "" } },
            { "padlock", new[] { "Stick steering lock", "摇杆转向幅度" } },
            { "padsteer.short", new[] { "Stick steering", "摇杆转向" } },
            { "mouse.short", new[] { "Mouse steering", "鼠标转向" } },
            // The Play page: how to reach the game's own settings ({0}: the menu key, and the controller's buttons).
            { "menukey", new[] { "In the game, {0} opens the settings.", "游戏中按 {0} 打开设置。" } },
            // Keyboard keys (PS3_KEYS)
            { "kb.title", new[] { "Keyboard keys", "键盘按键" } },
            { "kb.help", new[] { "", "" } },
            { "kb.views", new[] { "Left View, Right View, Flash Lights: give them a button in the game first.", "左视角、右视角、闪灯：先在游戏中为它们分配按钮。" } },
            { "kb.reset", new[] { "Reset to defaults", "恢复默认" } },
            { "kb.press", new[] { "Press a key...", "请按一个键..." } },
            { "kb.none", new[] { "(no key)", "（无按键）" } },
            { "kb.stick", new[] { "Sticks (full tilt)", "摇杆（推到底）" } },
            { "kb.a.cross", new[] { "Accelerate, OK", "加速、确定" } },
            { "kb.a.square", new[] { "Brake", "刹车" } },
            { "kb.a.r2", new[] { "Shift up", "升挡" } },
            { "kb.a.l2", new[] { "Shift down", "降挡" } },
            { "kb.a.circle", new[] { "Handbrake, Back", "手刹、返回" } },
            { "kb.a.triangle", new[] { "Reverse", "倒车" } },
            { "kb.a.l1", new[] { "Look back", "后视" } },
            { "kb.a.r1", new[] { "Headlights: flash, high/low beam", "大灯：闪灯、远/近光" } },
            { "kb.a.l3", new[] { "Horn", "喇叭" } },
            { "kb.a.r3", new[] { "Windscreen wipers", "雨刷" } },
            { "kb.a.select", new[] { "Change view (camera)", "切换视角" } },
            { "kb.a.start", new[] { "Pause", "暂停" } },
            { "kb.a.up", new[] { "Ghost, menu up", "幽灵车、菜单上" } },
            { "kb.a.down", new[] { "Menu down", "菜单下" } },
            { "kb.a.left", new[] { "Steer left, menu left", "左转、菜单左" } },
            { "kb.a.right", new[] { "Steer right, menu right", "右转、菜单右" } },
            { "kb.a.lstick_up", new[] { "(nothing by default)", "（默认无）" } },
            { "kb.a.lstick_down", new[] { "(nothing by default)", "（默认无）" } },
            { "kb.a.lstick_left", new[] { "Steer left", "左转" } },
            { "kb.a.lstick_right", new[] { "Steer right", "右转" } },
            { "kb.a.rstick_up", new[] { "Accelerate", "加速" } },
            { "kb.a.rstick_down", new[] { "Brake", "刹车" } },
            { "kb.a.rstick_left", new[] { "(nothing by default)", "（默认无）" } },
            { "kb.a.rstick_right", new[] { "(nothing by default)", "（默认无）" } },
            { "kb.b.cross", new[] { "Cross", "✕" } }, { "kb.b.square", new[] { "Square", "□" } },
            { "kb.b.circle", new[] { "Circle", "○" } }, { "kb.b.triangle", new[] { "Triangle", "△" } },
            { "kb.b.l1", new[] { "L1", "L1" } }, { "kb.b.r1", new[] { "R1", "R1" } }, { "kb.b.l2", new[] { "L2", "L2" } },
            { "kb.b.r2", new[] { "R2", "R2" } }, { "kb.b.l3", new[] { "L3 (left stick press)", "L3（按下左摇杆）" } },
            { "kb.b.r3", new[] { "R3 (right stick press)", "R3（按下右摇杆）" } },
            { "kb.b.select", new[] { "Select", "Select" } }, { "kb.b.start", new[] { "Start", "Start" } },
            { "kb.b.up", new[] { "D-pad up", "十字键上" } }, { "kb.b.down", new[] { "D-pad down", "十字键下" } },
            { "kb.b.left", new[] { "D-pad left", "十字键左" } }, { "kb.b.right", new[] { "D-pad right", "十字键右" } },
            { "kb.b.lstick_up", new[] { "Left stick up", "左摇杆上" } }, { "kb.b.lstick_down", new[] { "Left stick down", "左摇杆下" } },
            { "kb.b.lstick_left", new[] { "Left stick left", "左摇杆左" } }, { "kb.b.lstick_right", new[] { "Left stick right", "左摇杆右" } },
            { "kb.b.rstick_up", new[] { "Right stick up", "右摇杆上" } }, { "kb.b.rstick_down", new[] { "Right stick down", "右摇杆下" } },
            { "kb.b.rstick_left", new[] { "Right stick left", "右摇杆左" } }, { "kb.b.rstick_right", new[] { "Right stick right", "右摇杆右" } },
            // Game
            { "lang", new[] { "Game language", "游戏语言" } },
            { "lang.help", new[] { "Only languages your disc has.", "仅限光盘包含的语言。" } },
            { "lang.system", new[] { "Same as Windows", "与 Windows 相同" } },
            { "mods", new[] { "Mods", "模组" } },
            // The Mods page (BuildModsPage), Add patches from RPCS3 (Rpcs3Form), the update window for -Mods.
            { "nav.mods", new[] { "Mods", "模组" } },
            { "mods.intro", new[] { "Everything that changes the game. A tick takes effect the next time you start the game. A mod that changes the game's code is built into the game, so after adding or removing one the game is built again (about 10 minutes).", "所有改变游戏的内容都在这里。勾选在下次启动游戏时生效。修改游戏代码的模组会构建进游戏，所以添加或移除后需要重新构建游戏（约 10 分钟）。" } },
            { "mods.game", new[] { "Game mods", "游戏模组" } },
            { "mods.none", new[] { "No mods yet. Install one someone shared, add patches from RPCS3, or make your own (MODDING.md says how).", "还没有模组。可以安装别人分享的模组、从 RPCS3 添加补丁，或自己制作（见 MODDING.md）。" } },
            { "mods.by", new[] { "RPCS3 patch by {0}.", "RPCS3 补丁，作者 {0}。" } },
            { "mods.code", new[] { "Changes the game's code.", "修改游戏代码。" } },
            { "mods.data", new[] { "Changes the game's data.", "修改游戏数据。" } },
            { "mods.cars", new[] { "Changes car stats. In LAN play and online parties your name ends in -mod, so other players can see it.",
                                   "修改车辆性能数据。在局域网对战和在线派对中，你的名字会以 -mod 结尾，其他玩家都能看到。" } },
            { "mods.files", new[] { "Replaces files of the game. In LAN play and online parties your name ends in -mod, so other players can see it.",
                                    "替换游戏的文件。在局域网对战和在线派对中，你的名字会以 -mod 结尾，其他玩家都能看到。" } },
            { "mods.remove", new[] { "Remove", "移除" } },
            // Mods as zip files (scripts\mod_tool.py): install one someone shared, share one of your own, and what a
            // mod's row says when it can't work as it is.
            { "mods.share", new[] { "Share...", "分享..." } },
            { "mods.add", new[] { "Install a mod (.zip)...", "安装模组（.zip）..." } },
            { "mods.folder", new[] { "Open the mods folder", "打开模组文件夹" } },
            { "mods.add.help", new[] { "A mod someone shared is a zip with a mod.json in it. Install checks it against this copy of the game and puts it in GT5\\mods; Share makes such a zip from a mod of yours.",
                                       "别人分享的模组是一个内含 mod.json 的 zip。安装时会按这份游戏进行检查，然后放进 GT5\\mods；分享则把你自己的模组打包成这样的 zip。" } },
            { "mods.author", new[] { "By {0}.", "作者：{0}。" } },
            { "mods.version", new[] { "Version {0}.", "版本 {0}。" } },
            { "mods.s.other", new[] { "Made for another version of the game: it does nothing on this one.", "为其他版本的游戏制作：在这个版本上不起作用。" } },
            { "mods.s.notbuilt", new[] { "Not in the game yet: press Build the game again.", "尚未进入游戏：请点“重新构建游戏”。" } },
            { "mods.s.clash", new[] { "Changes the same place as {0}: only one of them can work at a time.", "与 {0} 修改同一处：同一时间只有其中一个能生效。" } },
            { "mods.s.bad", new[] { "This mod has a mistake, and the game can't be built while it is here: remove it. ({0})", "这个模组有错误，有它在就无法构建游戏：请移除它。（{0}）" } },
            { "mods.in.wait", new[] { "Checking the mod...", "正在检查模组..." } },
            { "mods.in.done", new[] { "The mod is installed. It takes effect the next time you start the game.", "模组已安装。下次启动游戏时生效。" } },
            { "mods.in.code", new[] { "The mod is installed. It changes the game's code, so the game has to be built again.", "模组已安装。它修改游戏代码，所以需要重新构建游戏。" } },
            { "mods.in.other", new[] { "The mod is installed, but it was made for another version of the game: it does nothing on this one.", "模组已安装，但它是为其他版本的游戏制作的：在这个版本上不起作用。" } },
            { "mods.in.rep.title", new[] { "Replace this mod?", "替换这个模组？" } },
            { "mods.in.rep.text", new[] { "A mod with this name is already installed. The new one takes its place.", "已安装同名模组。新的会取代它。" } },
            { "mods.in.rep.yes", new[] { "Replace", "替换" } },
            { "mods.in.f.nozip", new[] { "That file isn't a zip that can be read.", "这个文件不是可读取的 zip。" } },
            { "mods.in.f.nomod", new[] { "That zip isn't a mod for GT5\\mods: it has no mod.json. A mod for the game's files and a texture pack each have their own button further down.", "这个 zip 不是 GT5\\mods 的模组：里面没有 mod.json。游戏文件模组和材质包各有自己的按钮，在下方。" } },
            { "mods.in.f.many", new[] { "That zip holds more than one mod. Install them one at a time.", "这个 zip 里有多个模组。请一次安装一个。" } },
            { "mods.in.f.badjson", new[] { "The mod's mod.json can't be read.", "无法读取该模组的 mod.json。" } },
            { "mods.in.f.badname", new[] { "The mod has no usable name (lowercase letters, digits and dashes).", "该模组没有可用的名称（小写字母、数字和连字符）。" } },
            { "mods.in.f.reserved", new[] { "The mod uses a name the port keeps for itself. Its maker has to rename it.", "该模组使用了移植版自用的名称。需要由作者改名。" } },
            { "mods.in.f.empty", new[] { "The mod changes nothing.", "该模组没有任何修改。" } },
            { "mods.in.f.files", new[] { "This mod comes with a files folder, which a zip doesn't carry. Copy the mod's folder into the mods folder by hand (Open the mods folder).",
                                         "该模组带有 files 文件夹，zip 不包含它。请手动把模组文件夹复制到模组文件夹里（点“打开模组文件夹”）。" } },
            { "mods.in.f.mistake", new[] { "The mod has a mistake and wasn't installed: {0}", "该模组有错误，未安装：{0}" } },
            { "mods.in.f.other", new[] { "The mod wasn't installed: {0}", "模组未安装：{0}" } },
            { "mods.share.done", new[] { "Saved {0}. Anyone with this port can install it from their Mods page.", "已保存 {0}。任何使用本移植版的人都可以在模组页面安装它。" } },
            { "mods.share.fail", new[] { "The mod couldn't be saved: {0}", "无法保存模组：{0}" } },
            // Save backups (scripts\save_backup.py): the whole save as a zip in GT5\save_backups.
            { "mods.saves", new[] { "Save backups", "存档备份" } },
            { "mods.saves.help", new[] { "A backup holds your whole save: progress, garage, replays, ghosts and tracks. One is made by itself before a mod for the game's files goes on or comes off.",
                                         "备份包含你的完整存档：进度、车库、回放、幽灵车和赛道。在安装或移除游戏文件模组之前会自动备份一次。" } },
            { "mods.saves.last", new[] { "Newest backup: {0}.", "最新备份：{0}。" } },
            { "mods.saves.none", new[] { "No backups yet.", "还没有备份。" } },
            { "mods.saves.now", new[] { "Back up the save now", "立即备份存档" } },
            { "mods.saves.restore", new[] { "Restore a backup...", "恢复备份..." } },
            { "mods.saves.folder", new[] { "Open the backups folder", "打开备份文件夹" } },
            { "mods.saves.edit", new[] { "Credits and levels...", "积分与等级..." } },
            { "se.title", new[] { "Credits and levels", "积分与等级" } },
            { "se.intro", new[] { "Change the credits and the A-Spec and B-Spec levels in your save. The whole save is backed up first, so Restore a backup... on the Mods page undoes it. With a higher level the game tells you, level by level, what it opens the next time you go into GT Mode. Close the game first.",
                                  "修改存档中的积分以及 A-Spec、B-Spec 等级。修改前会先备份整个存档，可用模组页面的“恢复备份...”撤销。等级提高后，下次进入 GT 模式时游戏会逐级提示解锁的内容。请先关闭游戏。" } },
            { "se.credits", new[] { "Credits (Cr.)", "积分 (Cr.)" } },
            { "se.aspec", new[] { "A-Spec level", "A-Spec 等级" } },
            { "se.bspec", new[] { "B-Spec level", "B-Spec 等级" } },
            { "se.wait", new[] { "Reading the save...", "正在读取存档..." } },
            { "se.saving", new[] { "Backing up and saving...", "正在备份并保存..." } },
            { "se.bad", new[] { "\"{0}\" has to be a whole number from 0 to {1}.", "“{0}”必须是 0 到 {1} 之间的整数。" } },
            { "se.saved", new[] { "Saved. The save as it was is in {0}.", "已保存。原存档保存在 {0}。" } },
            { "se.same", new[] { "Nothing to change: the save already has those numbers.", "无需更改：存档中已是这些数值。" } },
            { "se.layout", new[] { "This save is laid out in a way the launcher does not know. Nothing was changed.", "此存档的格式启动器无法识别。未作任何更改。" } },
            { "se.fail", new[] { "The save could not be changed: {0}", "无法修改存档：{0}" } },
            { "mods.saves.pics", new[] { "Profile pictures...", "个人资料图片..." } },
            { "pp.title", new[] { "Profile pictures", "个人资料图片" } },
            { "pp.intro", new[] { "Your profile pictures from the game. To make one, go to GT Mode > Basic Information > Take Profile Picture in the game and pick any of the nine. Then choose it here and use a picture of your own: it is cut to a square and saved over the game's picture. Leave GT Mode and go back in to see it. The game's picture is kept, so Put the game's back undoes it.",
                                  "游戏中的个人资料图片。制作方法：在游戏中进入 GT 模式 > 基本信息 > 拍摄个人资料图片，任选九张中的一张。然后在这里选中它，换成你自己的图片：图片会被裁成正方形并覆盖游戏的图片。退出 GT 模式再进入即可看到。游戏的原图会保留，“恢复游戏的图片”可撤销。" } },
            { "pp.use", new[] { "Use a picture of mine...", "使用我的图片..." } },
            { "pp.back", new[] { "Put the game's back", "恢复游戏的图片" } },
            { "pp.files", new[] { "Pictures", "图片" } },
            { "pp.yours", new[] { "{0} (yours)", "{0}（你的）" } },
            { "pp.pick", new[] { "Choose a profile picture in the list first.", "请先在列表中选择一张个人资料图片。" } },
            { "pp.none", new[] { "No profile pictures yet. Take one in the game first (GT Mode > Basic Information > Take Profile Picture), then open this again.", "还没有个人资料图片。请先在游戏中拍摄一张（GT 模式 > 基本信息 > 拍摄个人资料图片），然后再打开这里。" } },
            { "pp.nogame", new[] { "The game's data folder isn't there yet: start the game once first.", "游戏的数据文件夹还不存在：请先启动一次游戏。" } },
            { "pp.done", new[] { "Done. Leave GT Mode and go back in to see it.", "完成。退出 GT 模式再进入即可看到。" } },
            { "pp.undone", new[] { "The game's picture is back.", "游戏的图片已恢复。" } },
            { "pp.nokept", new[] { "That one is still the game's own picture.", "这张仍是游戏自己的图片。" } },
            { "pp.fail", new[] { "That didn't work: {0}", "操作失败：{0}" } },
            { "pp.badfile", new[] { "The launcher can't read {0} as a picture.", "启动器无法将 {0} 读取为图片。" } },
            { "save.wait", new[] { "Backing up the save...", "正在备份存档..." } },
            { "save.done", new[] { "The save is backed up: {0}.", "存档已备份：{0}。" } },
            { "save.fail", new[] { "The save couldn't be backed up: {0}", "无法备份存档：{0}" } },
            { "save.nosave", new[] { "There's no save yet. Play the game once first.", "还没有存档。请先玩一次游戏。" } },
            { "save.ask.title", new[] { "Put this backup back?", "恢复这个备份？" } },
            { "save.ask.text", new[] { "Your save becomes what it was when the backup was made. The save as it is now is backed up first, so this can be undone.", "你的存档会变回备份时的状态。当前存档会先被备份，所以可以撤销。" } },
            { "save.ask.yes", new[] { "Restore", "恢复" } },
            { "save.r.wait", new[] { "Restoring the save...", "正在恢复存档..." } },
            { "save.r.done", new[] { "The save is restored. The save as it was is kept as {0}.", "存档已恢复。之前的存档保留为 {0}。" } },
            { "save.r.fail", new[] { "The save wasn't restored: {0}", "存档未恢复：{0}" } },
            { "save.r.notbackup", new[] { "That file isn't a save backup made here.", "这个文件不是这里生成的存档备份。" } },
            { "save.r.other", new[] { "That backup is from another release of the game.", "这个备份来自其他发行版本的游戏。" } },
            { "mods.carstats", new[] { "Car stats...", "车辆参数..." } },
            { "mod.car-stats", new[] { "Car stats", "车辆参数" } },
            { "mod.event-changes", new[] { "Event changes", "赛事修改" } },
            { "mods.events", new[] { "Events...", "赛事..." } },
            { "mods.evpart", new[] { "Changes the game's events (prize money, experience, laps).", "修改游戏的赛事（奖金、经验、圈数）。" } },
            { "ev.title", new[] { "Event changes", "赛事修改" } },
            { "ev.intro", new[] { "Change every event of the game's career at once: A-Spec, B-Spec and the special events. A number sets the value, x2 multiplies it, +1 or -1 adds to it, and an empty box keeps the game's own. Prize money and experience are what each finishing place pays; laps are for races counted in laps. The changes take effect the next time you start the game, and with the tick off on the Mods page every event is as it always was. A single event, or other numbers of an event, can be changed by hand: MODDING.md says how.",
                                  "一次修改游戏生涯中的所有赛事：A-Spec、B-Spec 和特别赛事。填数字是直接设定，x2 是乘以倍数，+1 或 -1 是加减，留空则保持游戏原值。奖金和经验是每个名次获得的数值；圈数只对按圈数计算的比赛有效。更改在下次启动游戏时生效；在模组页面取消勾选后，所有赛事恢复原样。单个赛事或赛事的其他数值可以手动修改，详见 MODDING.md。" } },
            { "ev.prize", new[] { "Prize money", "奖金" } },
            { "ev.exp", new[] { "Experience", "经验" } },
            { "ev.laps", new[] { "Laps", "圈数" } },
            { "ev.saved.none", new[] { "Saved with no changes: every event is the game's own.", "已保存，没有任何修改：所有赛事保持游戏原样。" } },
            { "cs.title", new[] { "Car stats", "车辆参数" } },
            { "cs.intro", new[] { "Change a car's numbers. A number sets the value, x1.5 multiplies it, +20 or -20 adds to it, and an empty box keeps the game's value. Weight is in kg, power in PS (1 PS is 0.986 hp), torque in kgfm, the rev limit in rpm, drag as the Cd figure (for example 0.30), front weight as the share of the weight on the front wheels, and the price in credits. The car * is every car that has no line of its own. The changes take effect the next time you start the game. While this is on, your name ends in -mod in LAN play and online parties.",
                                  "修改车辆的数值。填数字即设为该值，x1.5 表示乘以 1.5，+20 或 -20 表示加减，留空则保持游戏原值。重量单位为 kg，马力为 PS（1 PS 约等于 0.986 hp），扭矩为 kgfm，转速上限为 rpm，风阻填 Cd 值（例如 0.30），前轴配重为前轮承担的重量比例，价格为游戏内的 Cr.。车辆 * 代表所有没有单独一行的车辆。更改在下次启动游戏时生效。开启期间，你在局域网对战和在线派对中的名字会以 -mod 结尾。" } },
            { "cs.car", new[] { "Car", "车辆" } },
            { "cs.nolist", new[] { "The list of cars shows here after you save, start the game and reach a car screen once (GT Mode's cars, or a race), then quit and open this window again. Until then, type a car's label (for example _500_f_68).",
                                   "保存设置、启动游戏并进入一次车辆画面（GT 模式的车辆或一场比赛），然后退出游戏并重新打开此窗口，这里就会显示车辆列表。在此之前，请输入车辆的标签（例如 _500_f_68）。" } },
            { "cs.weight", new[] { "Weight (kg)", "重量 (kg)" } },
            { "cs.power", new[] { "Power (PS)", "马力 (PS)" } },
            { "cs.torque", new[] { "Torque (kgfm)", "扭矩 (kgfm)" } },
            { "cs.revlimit", new[] { "Rev limit (rpm)", "转速上限 (rpm)" } },
            { "cs.drag", new[] { "Drag (Cd)", "风阻 (Cd)" } },
            { "cs.frontw", new[] { "Front weight (%)", "前轴配重 (%)" } },
            { "cs.price", new[] { "Price (Cr.)", "价格 (Cr.)" } },
            { "cs.add", new[] { "Add or change", "添加或修改" } },
            { "cs.remove", new[] { "Remove car", "移除车辆" } },
            { "cs.save", new[] { "Save", "保存" } },
            { "cs.pick", new[] { "Pick a car first.", "请先选择一辆车。" } },
            { "cs.unknown", new[] { "\"{0}\" is not in this game's list of cars.", "“{0}”不在本游戏的车辆列表中。" } },
            { "cs.bad", new[] { "\"{0}\" is not a number, x1.5 or +20.", "“{0}”不是数字、x1.5 或 +20 这样的写法。" } },
            { "cs.empty", new[] { "Fill in at least one box.", "请至少填写一项。" } },
            { "cs.added", new[] { "{0} is in the list. Save to keep it.", "{0} 已加入列表。点保存以保留。" } },
            { "cs.saved", new[] { "Saved. The changes take effect the next time you start the game.", "已保存。更改在下次启动游戏时生效。" } },
            { "cs.saved.none", new[] { "Saved with no cars. Start the game once and the list of cars shows here.", "已保存（没有车辆）。启动一次游戏后，这里会显示车辆列表。" } },
            { "mods.rpcs3", new[] { "Add patches from RPCS3...", "从 RPCS3 添加补丁..." } },
            { "mods.rebuild", new[] { "Build the game again", "重新构建游戏" } },
            { "mods.rpcs3.help", new[] { "RPCS3's community patches for this copy of the game, the ones that can work in this port. The list comes from rpcs3.net when you ask for it.", "RPCS3 社区为这份游戏制作的补丁中，能在本移植版中使用的那些。列表在你请求时从 rpcs3.net 获取。" } },
            { "mods.mm.on", new[] { "Installed: {0}", "已安装：{0}" } },
            { "mods.mm.off", new[] { "Not installed. It brings back unused tracks and adds LAN Battle, among other things, for the game at version 2.11.", "未安装。它为 2.11 版游戏恢复未使用的赛道并加入局域网对战等内容。" } },
            { "mods.mm.open", new[] { "GT5 Master Mod...", "GT5 Master Mod..." } },
            { "mods.file.add", new[] { "Install a mod for the game's files (.zip)...", "安装游戏文件模组（.zip）..." } },
            { "mods.file.remove", new[] { "Remove the installed mod", "移除已安装的模组" } },
            { "mods.file.help", new[] { "Mods for the game's files replace files in the game's update data, one mod at a time. The Master Mod is one of them.", "游戏文件模组会替换游戏更新数据中的文件，一次只能装一个。Master Mod 就是其中之一。" } },
            // The Master Mod's Debug Cam add-on (install_mod.ps1 -Addon), a tick shown only when it can be used.
            { "mods.dcam", new[] { "Debug Cam add-on", "Debug Cam 附加组件" } },
            { "mods.dcam.help", new[] { "Part of the Master Mod, off unless ticked: in Photo Mode during a replay, a free debug camera takes the place of the walking camera. Takes effect the next time you start the game; untick to put the Master Mod's own files back.",
                                        "Master Mod 的一部分，勾选后才会开启：在回放的照片模式中，自由的调试镜头会取代步行镜头。下次启动游戏时生效；取消勾选即可恢复 Master Mod 原本的文件。" } },
            { "dcam.title", new[] { "Turning on the Debug Cam add-on", "正在开启 Debug Cam 附加组件" } },
            { "dcam.rtitle", new[] { "Turning off the Debug Cam add-on", "正在关闭 Debug Cam 附加组件" } },
            { "dcam.on", new[] { "The Debug Cam add-on is on from the next start of the game.", "Debug Cam 附加组件将在下次启动游戏时开启。" } },
            { "dcam.off", new[] { "The Debug Cam add-on is off: the Master Mod's own files are back.", "Debug Cam 附加组件已关闭：Master Mod 原本的文件已恢复。" } },
            { "dcam.fail", new[] { "The Debug Cam add-on wasn't changed. The log says why.", "Debug Cam 附加组件未更改。详情见日志。" } },
            // Course Maker tracks (TracksForm): the game's own saved tracks, exported to a .zip and imported from one.
            { "mods.tracks", new[] { "Course Maker tracks", "赛道编辑器赛道" } },
            { "mods.tracks.open", new[] { "Tracks...", "赛道..." } },
            // GT5 Course Maker (GT5CourseMaker.exe, built next to the launcher from coursemaker\): the track editor.
            { "mods.coursemaker", new[] { "Course Maker...", "赛道编辑器..." } },
            { "mods.coursemaker.none", new[] { "GT5CourseMaker.exe isn't there yet: run Update.bat once.", "还没有 GT5CourseMaker.exe：请运行一次 Update.bat。" } },
            { "mods.tracks.help", new[] { "Tracks made in the game's Course Maker: export one as a .zip to share it, or import one someone sent you.", "在游戏的赛道编辑器中制作的赛道：可以导出为 .zip 分享，也可以导入别人发给你的赛道。" } },
            { "trk.title", new[] { "Course Maker tracks", "赛道编辑器赛道" } },
            { "trk.intro", new[] { "The tracks you made in the game's Course Maker. Export saves one as a .zip to share. Import adds a track from such a .zip as your next free track and puts it in the game's own track list (a copy of that list is kept first).",
                                   "你在游戏赛道编辑器中制作的赛道。“导出”把一条赛道存为 .zip 用于分享。“导入”把这样的 .zip 中的赛道加为你的下一条空位赛道，并把它加入游戏自己的赛道列表（会先保留一份该列表的副本）。" } },
            { "trk.test", new[] { "Import is a test feature. It has been tried in the game: an imported track showed in Arcade > My Tracks and raced (European game, 1.00). Your own tracks stay as they are.",
                                  "导入是测试功能。已在游戏中试过：导入的赛道出现在街机模式 > 我的赛道中，并且可以比赛（欧版游戏 1.00）。你自己的赛道不会受影响。" } },
            { "trk.busy", new[] { "Still working: the window can be closed once this is done.", "仍在处理中：完成后才能关闭此窗口。" } },
            { "trk.none", new[] { "No tracks yet. Tracks you make in the game's Course Maker show here.", "还没有赛道。你在游戏赛道编辑器中制作的赛道会显示在这里。" } },
            { "trk.nodata", new[] { "The game's data folder isn't there yet. Start the game once, then try again.", "游戏的数据文件夹还不存在。请先启动一次游戏，然后再试。" } },
            { "trk.col.track", new[] { "Track", "赛道" } },
            { "trk.col.author", new[] { "Made by", "制作者" } },
            { "trk.col.length", new[] { "Length", "长度" } },
            { "trk.col.corners", new[] { "Corners", "弯道" } },
            { "trk.col.inlist", new[] { "Shown in game", "游戏中显示" } },
            { "trk.listed", new[] { "yes", "是" } },
            { "trk.notlisted", new[] { "no", "否" } },
            { "trk.export", new[] { "Export...", "导出..." } },
            { "trk.import", new[] { "Import (test)...", "导入（测试）..." } },
            { "trk.folder", new[] { "Open the folder", "打开文件夹" } },
            { "trk.pick", new[] { "Pick a track first.", "请先选择一条赛道。" } },
            { "trk.working", new[] { "Working...", "处理中..." } },
            { "trk.exported", new[] { "Saved as {0}.", "已保存为 {0}。" } },
            { "trk.imported", new[] { "Added. Start the game to see it in your track list.", "已加入。启动游戏即可在你的赛道列表中看到它。" } },
            { "trk.noscript", new[] { "This needs the course tracks tool that comes with the install (GT5\\scripts\\course_tracks.py). Update the install, then try again.",
                                      "这需要安装附带的赛道工具（GT5\\scripts\\course_tracks.py）。请更新安装后再试。" } },
            { "trk.game", new[] { "Close the game first: it keeps its list of tracks while it runs.", "请先关闭游戏：游戏运行时会占用赛道列表。" } },
            { "trk.fail", new[] { "That didn't work: {0}", "未成功：{0}" } },
            { "mods.ghosts", new[] { "Ghost laps", "幽灵圈" } },
            { "ghost.share", new[] { "Ghost sharing", "幽灵分享" } },
            { "ghost.share.help", new[] { "Share your Time Trial ghost laps with a short code you can post on Discord, and add other players' ghosts to race against.",
                                          "用一个可以发到 Discord 的短代码分享你的计时赛幽灵圈，也可以加入其他玩家的幽灵来比赛。" } },
            { "ghost.open", new[] { "Ghosts...", "幽灵..." } },
            { "gh.title", new[] { "Ghost laps", "幽灵圈" } },
            { "gh.intro", new[] { "Your one-lap ghosts from Time Trial. Share one to get a 6-letter code for Discord; the code works for 90 days. Sharing sends the lap (course, car, time), the driver name the game shows, when the lap was saved, and the game's title ID and version. Nothing else. To race someone else's ghost, type their code below and add it, then pick Load Ghost Replay in Time Trial on that course.",
                                  "你在计时赛中保存的单圈幽灵。分享一个即可得到一个 6 个字母的代码，发到 Discord；代码 90 天内有效。分享会发送这一圈（赛道、车辆、时间）、游戏中显示的车手名字、这一圈的保存时间，以及游戏的标题 ID 和版本，不会发送其他内容。要和别人的幽灵比赛，在下面输入对方的代码并加入，然后在该赛道的计时赛中选择读取幽灵。" } },
            { "gh.col.course", new[] { "Track", "赛道" } },
            { "gh.col.car", new[] { "Car", "车辆" } },
            { "gh.col.time", new[] { "Lap time", "单圈时间" } },
            { "gh.col.date", new[] { "Saved", "保存时间" } },
            { "gh.none", new[] { "No ghosts yet. In Time Trial, drive a lap, then save it as a ghost from the pause menu. It shows here after that.",
                                 "还没有幽灵。在计时赛中跑一圈，然后在暂停菜单中把它存为幽灵，之后就会显示在这里。" } },
            { "gh.share", new[] { "Share this ghost", "分享这个幽灵" } },
            { "gh.sending", new[] { "Sending...", "正在发送..." } },
            { "gh.copy", new[] { "Copy for Discord", "复制到 Discord" } },
            { "gh.line", new[] { "GT5 ghost lap: {0}. Add it in the GT5 PC launcher (Mods > Ghost laps > Ghosts...) with the code {1}",
                                 "GT5 幽灵圈：{0}。在 GT5 PC 启动器中（模组 > 幽灵圈 > 幽灵...）用代码 {1} 加入" } },
            { "gh.shared", new[] { "Shared. The code works until {0}. Copy it and post it on Discord.", "已分享。代码有效期至 {0}。复制后发到 Discord 即可。" } },
            { "gh.shared.nodate", new[] { "Shared. Copy the code and post it on Discord.", "已分享。复制代码后发到 Discord 即可。" } },
            { "gh.copied", new[] { "Copied. Paste it in Discord.", "已复制。粘贴到 Discord 即可。" } },
            { "gh.add.label", new[] { "Someone's code (6 letters):", "别人的代码（6 个字母）：" } },
            { "gh.add", new[] { "Add the ghost", "加入幽灵" } },
            { "gh.badcode", new[] { "A ghost code is 6 letters, such as KTRWXA.", "幽灵代码是 6 个字母，例如 KTRWXA。" } },
            { "gh.fetching", new[] { "Getting the ghost...", "正在获取幽灵..." } },
            { "gh.added", new[] { "Added. In Time Trial on that course, pick Load Ghost Replay.", "已加入。在该赛道的计时赛中选择读取幽灵。" } },
            { "gh.pick", new[] { "Pick a ghost first.", "请先选择一个幽灵。" } },
            { "gh.game", new[] { "Close the game first: it keeps its list of replays while it runs.", "请先关闭游戏：游戏运行时会占用回放列表。" } },
            { "gh.noscript", new[] { "This needs the ghosts tool that comes with the install (GT5\\scripts\\ghosts.py). Update the install, then try again.",
                                     "这需要安装附带的幽灵工具（GT5\\scripts\\ghosts.py）。请更新安装后再试。" } },
            { "gh.export", new[] { "Save as a file...", "存为文件..." } },
            { "gh.import", new[] { "Add from a file...", "从文件加入..." } },
            { "gh.remove", new[] { "Remove...", "移除..." } },
            { "gh.remove.ask", new[] { "Take the ghost \"{0}\" out of the game? A copy of its lap and of the replay list is kept.",
                                       "要把幽灵“{0}”从游戏中移除吗？会保留这一圈和回放列表的副本。" } },
            { "gh.removed", new[] { "Removed. Time Trial no longer offers it.", "已移除。计时赛中将不再提供它。" } },
            { "mods.tex", new[] { "Texture packs", "纹理包" } },
            { "mods.tex.none", new[] { "No texture packs yet. A pack is a folder of pictures in GT5\\textures\\replace.", "还没有纹理包。纹理包是 GT5\\textures\\replace 中的一个图片文件夹。" } },
            { "mods.tex.add", new[] { "Install a texture pack (.zip)...", "安装纹理包（.zip）..." } },
            { "mods.tex.folder", new[] { "Open the textures folder", "打开纹理文件夹" } },
            { "mods.tex.help", new[] { "Ticked packs are used the next time you start the game, with the DirectX 12 renderer. To make your own, tick Save the game's textures: what the game draws is saved in GT5\\textures\\dump, named the way a pack needs.", "勾选的纹理包会在下次启动游戏时使用（DirectX 12 渲染器）。要自己制作，请勾选“保存游戏的纹理”：游戏绘制的内容会以纹理包需要的名称保存到 GT5\\textures\\dump。" } },
            { "texdump", new[] { "Save the game's textures", "保存游戏的纹理" } },
            { "mods.rb.title", new[] { "Build the game again?", "重新构建游戏？" } },
            { "mods.rb.text", new[] { "Mods that change the game's code are built into it. This takes about 10 minutes; the launcher closes and opens again when it's done.", "修改游戏代码的模组需要构建进游戏。大约需要 10 分钟；启动器会关闭，完成后再次打开。" } },
            { "mods.rb.yes", new[] { "Build now", "立即构建" } },
            { "mods.rb.later", new[] { "Later", "稍后" } },
            { "mods.rm.title", new[] { "Remove this mod?", "移除此模组？" } },
            { "mods.rm.text", new[] { "Its folder in GT5\\mods is deleted.", "它在 GT5\\mods 中的文件夹将被删除。" } },
            { "mods.rm.done", new[] { "The mod was removed.", "模组已移除。" } },
            { "mods.rm.fail", new[] { "The mod couldn't be removed: {0}", "无法移除模组：{0}" } },
            { "mods.nolist", new[] { "Get RPCS3's list first: Add patches from RPCS3, then Get RPCS3's GT5 patches.", "请先获取 RPCS3 的列表：点击“从 RPCS3 添加补丁”，再点“获取 RPCS3 的 GT5 补丁”。" } },
            { "mods.val.wait", new[] { "Changing the mod...", "正在更改模组..." } },
            { "mods.val.done", new[] { "Done. It takes effect the next time you start the game.", "完成。下次启动游戏时生效。" } },
            { "mods.val.fail", new[] { "The mod couldn't be changed: {0}", "无法更改模组：{0}" } },
            { "tex.title", new[] { "Adding a texture pack", "正在添加纹理包" } },
            { "tex.done", new[] { "The pack is used the next time you start the game.", "纹理包会在下次启动游戏时使用。" } },
            { "tex.notdone", new[] { "The pack wasn't added.", "纹理包未添加。" } },
            { "tex.on", new[] { "The pack is used the next time you start the game.", "纹理包会在下次启动游戏时使用。" } },
            { "tex.off", new[] { "The pack is kept but not used.", "纹理包已保留，但不会使用。" } },
            { "tex.fail", new[] { "The pack couldn't be moved: {0}", "无法移动纹理包：{0}" } },
            { "tex.f.none", new[] { "This zip has no texture files (.dds or .png) in it.", "此 zip 中没有纹理文件（.dds 或 .png）。" } },
            { "tex.f.there", new[] { "A pack with that name is already there. Remove it first.", "已有同名的纹理包。请先移除它。" } },
            { "r3.title", new[] { "Patches from RPCS3", "来自 RPCS3 的补丁" } },
            { "r3.intro", new[] { "RPCS3's community patches for this copy of the game, made by the people named with each. Tick the ones you want and press Apply. Greyed ones can't work in this port (it says why). A patch that changes the game's code needs the game built again.", "RPCS3 社区为这份游戏制作的补丁，作者列在每一项旁边。勾选想要的补丁后点“应用”。灰色的无法在本移植版中使用（会说明原因）。修改游戏代码的补丁需要重新构建游戏。" } },
            { "r3.get", new[] { "Get RPCS3's GT5 patches", "获取 RPCS3 的 GT5 补丁" } },
            { "r3.apply", new[] { "Apply", "应用" } },
            { "r3.none", new[] { "Press Get RPCS3's GT5 patches: it downloads the patch list RPCS3 itself uses (from rpcs3.net) and shows which patches fit your game. Nothing is downloaded until you press it.", "点击“获取 RPCS3 的 GT5 补丁”：会下载 RPCS3 自己使用的补丁列表（来自 rpcs3.net），并显示哪些补丁适合你的游戏。按下之前不会下载任何东西。" } },
            { "r3.getting", new[] { "Getting the list from rpcs3.net...", "正在从 rpcs3.net 获取列表..." } },
            { "r3.reading", new[] { "Reading the list...", "正在读取列表..." } },
            { "r3.applying", new[] { "Applying...", "正在应用..." } },
            { "r3.listed", new[] { "{0} patches for this copy, {1} can be used. List from {2}.", "这份游戏有 {0} 个补丁，其中 {1} 个可用。列表日期 {2}。" } },
            { "r3.empty", new[] { "RPCS3's list has no patches for this copy of the game.", "RPCS3 的列表中没有适用于这份游戏的补丁。" } },
            { "r3.fail", new[] { "That didn't work: {0}", "未成功：{0}" } },
            { "r3.no", new[] { "Can't be used: {0}.", "无法使用：{0}。" } },
            { "r3.kcode", new[] { "Changes code (build again)", "修改代码（需重新构建）" } },
            { "r3.kdata", new[] { "Changes data", "修改数据" } },
            { "uw.mtitle", new[] { "Building the game with your mods", "正在用你的模组构建游戏" } },
            { "uw.mdone", new[] { "Built with your mods", "已用你的模组构建" } },
            // Mods the port ships have a few words here by their folder name ("mod.<name>", GT5\mods\<name>) in place of
            // mod.json's text; another mod shows its own name only. (half-rate is Frame rate's 30 now: no tick of its own.)
            { "sound", new[] { "Sound", "声音" } },
            { "volume", new[] { "Volume", "音量" } },
            { "bgmute", new[] { "Mute when in the background", "在后台时静音" } },
            { "mymusic", new[] { "Play my own music in the game", "在游戏中播放我自己的音乐" } },
            { "mymusic.help", new[] { "Where the game offers music from the PS3's music library (its options call it your own or personal music), it gets the files in the music folder, in name order: MP3, M4A, FLAC, OGG, Opus, WAV, WMA and others. README: Your own music.", "游戏中提供 PS3 音乐库音乐的地方（游戏选项里称为自选或个人音乐）将播放音乐文件夹中的文件，按名称排序：MP3、M4A、FLAC、OGG、Opus、WAV、WMA 等。README：Your own music。" } },
            { "musicdir", new[] { "Music folder", "音乐文件夹" } },
            { "musicdir.help", new[] { "Empty: the folder named music beside the game. Folders inside it are played too.", "留空：游戏旁名为 music 的文件夹。其中的子文件夹也会播放。" } },
            { "musicmenu", new[] { "Menu music folder", "菜单音乐文件夹" } },
            { "musicrace", new[] { "Race music folder", "比赛音乐文件夹" } },
            { "musicslide", new[] { "Slideshow music folder", "幻灯片音乐文件夹" } },
            { "musicpre", new[] { "Music before a race", "赛前音乐" } },
            { "musicpost", new[] { "Music after a race", "赛后音乐" } },
            { "musicfinish", new[] { "Music when a race is finished", "比赛结束时的音乐" } },
            { "musicfinishline", new[] { "Finish music at the line", "终点线播放终点音乐" } },
            { "musicfinishline.help", new[] { "Starts your finish music as your car crosses the finish line, instead of at the results screen. Off (default): it starts at the results screen.", "你的车越过终点线时就开始播放终点音乐，而不是等到结果画面。关闭（默认）：在结果画面开始。" } },
            { "musicsit.help", new[] { "Empty: the music folder above. Plays where the game's own options use your own music for this. Europe 1.00 and 2.11.", "留空：上面的音乐文件夹。仅在游戏自身选项中此项使用你自己的音乐时播放。欧版 1.00 和 2.11。" } },
            { "musicquick.help", new[] { "The screens just before or after a race, where the game plays its menu music. Empty: the menu music folder. Needs your own music for menus in the game's options. Europe 1.00 and 2.11.", "比赛前后的画面，游戏在此播放菜单音乐。留空：菜单音乐文件夹。需要在游戏选项中将菜单音乐设为你自己的音乐。欧版 1.00 和 2.11。" } },
            { "musicfinish.help", new[] { "Once your car has crossed the finish line the race music fades out and this folder plays. Empty: the race music plays on. Needs your own music for races in the game's options. Europe 1.00 and 2.11.", "你的车冲过终点线后，比赛音乐淡出并播放此文件夹。留空：比赛音乐继续播放。需要在游戏选项中将比赛音乐设为你自己的音乐。欧版 1.00 和 2.11。" } },
            { "musicdealer", new[] { "New car dealership music", "新车经销商音乐" } },
            { "musicused", new[] { "Used car dealership music", "二手车经销商音乐" } },
            { "musicgtauto", new[] { "GT Auto music", "GT Auto 音乐" } },
            { "musictuning", new[] { "Tuning shop music", "改装店音乐" } },
            { "musicreward", new[] { "Car reward screen music", "获得车辆画面的音乐" } },
            { "musicdealerkeep", new[] { "Keep the music playing at the new car dealerships", "在新车经销商处继续播放当前音乐" } },
            { "musicusedkeep", new[] { "Keep the music playing at the used car dealership", "在二手车经销商处继续播放当前音乐" } },
            { "musicgtautokeep", new[] { "Keep the music playing at GT Auto", "在 GT Auto 继续播放当前音乐" } },
            { "musictuningkeep", new[] { "Keep the music playing at the tuning shop", "在改装店继续播放当前音乐" } },
            { "musicrewardkeep", new[] { "Keep the music playing on the car reward screen", "在获得车辆画面继续播放当前音乐" } },
            { "musicshop.help", new[] { "Your own music for this GT Mode screen instead of the game's. The car reward screen comes after buying a car or opening a car ticket. Empty: the game's own music there, as before. A folder with no music in it: the menu music folder. Needs your own music for menus in the game's options. Europe 1.00 and 2.11.", "在这个 GT 模式画面播放你自己的音乐，代替游戏的音乐。获得车辆画面出现在买车或打开车辆兑换券之后。留空：和以前一样播放游戏自己的音乐。文件夹里没有音乐：使用菜单音乐文件夹。需要在游戏选项中把菜单设为你自己的音乐。欧版 1.00 和 2.11。" } },
            { "musickeep.help", new[] { "The menu music that is playing goes on here instead of this screen's own music, and goes on after it. Wins over the folder above. At GT Auto, and on the car reward screen when you come from the GT Mode menu, it plays on while the game loads that screen; if the load takes longer than usual it can still fade out and come back. Needs your own music for menus in the game's options. Europe 1.00 and 2.11.", "正在播放的菜单音乐在这里继续播放，代替这个画面自己的音乐，离开后也继续。优先于上面的文件夹。在 GT Auto，以及从 GT 模式菜单进入获得车辆画面时，游戏加载该画面期间音乐继续播放；如果加载比平时久，音乐仍可能淡出后再恢复。需要在游戏选项中把菜单设为你自己的音乐。欧版 1.00 和 2.11。" } },
            { "mshuffle", new[] { "Shuffle the music", "随机播放音乐" } },
            { "musicopen", new[] { "Open the music folder", "打开音乐文件夹" } },
            { "photodir", new[] { "Photos folder", "照片文件夹" } },
            { "photodir.help", new[] { "Photo Mode's export saves a file here. Empty: the folder named photos beside the game.", "照片模式的导出会在此保存文件。留空：游戏旁名为 photos 的文件夹。" } },
            { "launcher", new[] { "Launcher", "启动器" } },
            { "ui", new[] { "Launcher language", "启动器语言" } },
            { "hide", new[] { "Minimize the launcher while playing", "游戏时最小化启动器" } },
            { "autocheck", new[] { "Check for updates when the launcher opens", "打开启动器时检查更新" } },
            // Updates
            { "upd.installed", new[] { "Installed", "已安装" } },
            { "upd.latest", new[] { "Newest release", "最新版本" } },
            { "upd.check", new[] { "Check now", "立即检查" } },
            { "upd.now", new[] { "Update now", "立即更新" } },
            { "upd.checking", new[] { "Checking...", "正在检查..." } },
            { "upd.uptodate", new[] { "You're up to date.", "已是最新版本。" } },
            { "upd.available", new[] { "Update available: {0}", "有可用更新：{0}" } },
            { "upd.failed", new[] { "Couldn't check for updates.", "无法检查更新。" } },
            { "upd.notes", new[] { "What's new", "更新内容" } },
            { "upd.running", new[] { "The game is running: close it before updating.", "游戏正在运行：请先关闭游戏再更新。" } },
            { "upd.nogit", new[] { "Updating needs an install made by the installer.", "需要由安装程序创建的安装才能更新。" } },
            // Test builds next to Update now: what is being tried before the next release, with its own notes.
            { "upd.test.try", new[] { "Try test build {0}", "试用测试版 {0}" } },
            { "upd.test.update", new[] { "Update to test build {0}", "更新到测试版 {0}" } },
            { "upd.test.none", new[] { "No test build now", "目前没有测试版" } },
            { "upd.test.on", new[] { "On the test build", "正在使用测试版" } },
            { "upd.back", new[] { "Back to the release", "回到正式版" } },
            { "upd.test.line", new[] { "Test build {0} ({1}): changes still being tried before the next release. Its notes are below. Update now goes back to the release at any time.",
                                       "测试版 {0}（{1}）：下一个正式版之前仍在试用的改动。说明见下方。随时可用“立即更新”回到正式版。" } },
            { "upd.test.line.none", new[] { "Test builds: none newer than the release right now. New ones are posted in #gt5-test-builds on the Discord.",
                                            "测试版：目前没有比正式版更新的测试版。新的测试版会发布在 Discord 的 #gt5-test-builds。" } },
            { "upd.test.line.on", new[] { "You're on test build {0}. Back to the release (or Update now) returns to the release; saves and settings stay.",
                                          "你正在使用测试版 {0}。“回到正式版”（或“立即更新”）会回到正式版；存档和设置都会保留。" } },
            { "upd.notes.release", new[] { "Release {0}", "正式版 {0}" } },
            { "upd.notes.test", new[] { "Test build {0}", "测试版 {0}" } },
            { "upd.test.ask", new[] { "Try test build {0}?", "试用测试版 {0}？" } },
            { "upd.test.ask.text", new[] { "A test build has changes still being tried out, so something may be wrong that the release gets right. Saves and settings stay, and Update now goes back to the release at any time.",
                                           "测试版包含仍在试用的改动，可能有正式版里没有的问题。存档和设置都会保留，随时可用“立即更新”回到正式版。" } },
            { "upd.test.ask.yes", new[] { "Try it", "试用" } },
            { "devtest", new[] { "test build", "测试版" } },
            // The update window
            { "uw.title", new[] { "Updating Gran Turismo 5", "正在更新 Gran Turismo 5" } },
            { "uw.start", new[] { "Starting the update", "正在开始更新" } },
            { "uw.fetch", new[] { "Getting the new version", "正在获取新版本" } },
            { "uw.prep", new[] { "Getting the build ready", "正在准备构建" } },
            { "uw.relift", new[] { "Translating the game's code again (about 10 minutes)", "正在重新转换游戏代码（约 10 分钟）" } },
            { "uw.build", new[] { "Building the game", "正在构建游戏" } },
            { "uw.files", new[] { "{0:N0} of {1:N0} steps", "第 {0:N0} / {1:N0} 步" } },
            { "uw.finish", new[] { "Finishing", "正在完成" } },
            { "uw.addon", new[] { "Adding {0}", "正在添加 {0}" } },
            { "uw.shaders", new[] { "Preparing shaders", "正在准备着色器" } },
            { "uw.shcount", new[] { "{0:N0} of {1:N0}", "{0:N0} / {1:N0}" } },
            { "prep.status", new[] { "Preparing shaders {0:N0} of {1:N0}", "正在准备着色器 {0:N0} / {1:N0}" } },
            { "prep.now", new[] { "PLAY NOW", "立即开始" } },
            { "uw.done", new[] { "Updated to {0}", "已更新到 {0}" } },
            { "uw.donegen", new[] { "Update finished", "更新完成" } },
            { "uw.uptodate", new[] { "Already up to date", "已是最新版本" } },
            { "uw.opening", new[] { "Opening the launcher...", "正在打开启动器..." } },
            { "uw.failed", new[] { "The update stopped", "更新已中止" } },
            { "uw.f.game", new[] { "Close the game, then update again.", "请关闭游戏后再次更新。" } },
            { "uw.f.net", new[] { "Couldn't connect. Check the internet connection and try again.", "无法连接。请检查网络连接后重试。" } },
            { "uw.f.other", new[] { "It stopped before the end. Run Update now again to carry on.", "更新在完成前中断。再次点击“立即更新”即可继续。" } },
            { "uw.log", new[] { "The full text is under Details.", "完整内容见“详细信息”。" } },
            { "uw.details", new[] { "Details", "详细信息" } },
            { "uw.hide", new[] { "Hide details", "隐藏详细信息" } },
            { "uw.open", new[] { "Open the launcher", "打开启动器" } },
            { "uw.close", new[] { "Close", "关闭" } },
            { "uw.stop", new[] { "Stop the update?\n\nRun Update now again later to finish it.", "要停止更新吗？\n\n之后再次点击“立即更新”即可完成。" } },
            // Help
            { "help.logs", new[] { "Open the logs folder", "打开日志文件夹" } },
            { "help.save", new[] { "Save logs for a report", "保存日志用于报告" } },
            { "help.saved", new[] { "Saved to your desktop: {0}. Attach them to your report.", "已保存到桌面：{0}。请附加到报告中。" } },
            { "help.nologs", new[] { "No logs yet: start the game once first.", "还没有日志：请先启动一次游戏。" } },
            { "help.report", new[] { "Report a problem", "报告问题" } },
            { "help.shaders", new[] { "Clear the shader cache", "清除着色器缓存" } },
            { "help.pkg", new[] { "Install a game update or DLC (.pkg)", "安装游戏更新或 DLC（.pkg）" } },
            { "pkg.title", new[] { "Installing game updates and DLC", "正在安装游戏更新和 DLC" } },
            { "pkg.done", new[] { "Installed.", "已安装。" } },
            { "pkg.next", new[] { "Installed. The game is now built for this update (about 20 minutes).", "已安装。现在为这个更新构建游戏（约 20 分钟）。" } },
            { "pkg.next.manual", new[] { "Installed. To play the update, run setup.bat in the install folder once (about an hour).", "已安装。要玩这个更新，请在安装文件夹中运行一次 setup.bat（约一小时）。" } },
            { "pkg.build.title", new[] { "Building the game for the update", "正在为更新构建游戏" } },
            { "pkg.build.done", new[] { "The game is built for the update. Press Play.", "游戏已为更新构建完成。请按“开始游戏”。" } },
            { "pkg.build.notdone", new[] { "Building for the update didn't finish. Run setup.bat in the install folder to carry on.", "为更新构建未完成。请在安装文件夹中运行 setup.bat 继续。" } },
            { "pkg.dlc", new[] { "Installed. Each DLC also needs its licence key (README, DLC).", "已安装。每个 DLC 还需要对应的许可密钥（见 README 的 DLC 部分）。" } },
            { "pkg.notdone", new[] { "The packages weren't all installed.", "部分安装包未能安装。" } },
            { "pkg.nounpack", new[] { "This install is missing a part it needs to unpack packages. Press Update now on the Updates page, then try again.", "此安装缺少解包所需的组件。请先在“更新”页点击“立即更新”，然后重试。" } },
            { "pkg.notpkg", new[] { "Those files aren't PS3 game packages.", "这些文件不是 PS3 游戏包。" } },
            { "pkg.some", new[] { "Some packages weren't installed. The log says which.", "部分安装包未能安装。详情见日志。" } },
            { "pkg.order", new[] { "Updates install only in order, and some before these are missing (Details says which). Pick every update from 1.05 on, or use Help > Game version and DLC, which downloads them for you.", "更新只能按顺序安装，前面缺少一些更新（详情中列出）。请选择从 1.05 起的所有更新，或使用“帮助 > 游戏版本和 DLC”，它会为你下载。" } },
            // The game's version (1.00 or an official update up to 2.17) and DLC: game_version.ps1, VersionForm
            { "help.version", new[] { "Game version and DLC", "游戏版本和 DLC" } },
            { "ver.title", new[] { "Changing the game version", "正在更改游戏版本" } },
            { "ver.heading", new[] { "Game version", "游戏版本" } },
            { "ver.yours", new[] { "Your game: {0} ({1}), version {2}", "你的游戏：{0}（{1}），版本 {2}" } },
            { "ver.unknown", new[] { "The game's version couldn't be read (is the game installed?).", "无法读取游戏版本（游戏是否已安装？）。" } },
            { "ver.yours.upd", new[] { "Your game: {0} ({1}), with a game update whose version can't be read", "你的游戏：{0}（{1}），已装游戏更新，但无法读取其版本" } },
            { "ver.to", new[] { "Change to", "更改为" } },
            { "ver.disc", new[] { "{0} (the disc)", "{0}（光盘版）" } },
            { "ver.mm", new[] { "{0} (the one the Master Mod needs)", "{0}（Master Mod 需要的版本）" } },
            { "ver.newest", new[] { "{0} (the newest)", "{0}（最新）" } },
            { "ver.same", new[] { "This is the version installed now.", "这是当前安装的版本。" } },
            { "ver.modon", new[] { "A game mod is installed: remove it first (Help > GT5 Master Mod > Remove it), then change the version.", "已安装游戏模组：请先移除（帮助 > GT5 Master Mod > 移除），再更改版本。" } },
            { "ver.to100", new[] { "The updates' data is removed and the game is built again for the disc's version (about 20 minutes).", "将移除更新数据，并为光盘版重新构建游戏（约 20 分钟）。" } },
            { "ver.dl", new[] { "Downloads {0} MB of official updates from Sony and installs them, then builds the game for that version (about 20 minutes once they're downloaded).", "从 Sony 下载 {0} MB 官方更新并安装，然后为该版本构建游戏（下载完成后约 20 分钟）。" } },
            { "ver.dl0", new[] { "The updates it needs are already downloaded: installs them, then builds the game for that version (about 20 minutes).", "所需更新已下载：安装后为该版本构建游戏（约 20 分钟）。" } },
            { "ver.back", new[] { "Going back installs the updates from 1.05 on again.", "回退会从 1.05 起重新安装更新。" } },
            { "ver.note", new[] { "Updates come straight from Sony's servers, the same ones a PS3 gets, and each is checked against Sony's list before it's used. Your saves aren't touched.", "更新直接来自 Sony 的服务器（与 PS3 获取的相同），使用前会按 Sony 的列表逐一校验。你的存档不会被改动。" } },
            { "ver.dlc.head", new[] { "DLC", "DLC" } },
            { "ver.dlc.text", new[] { "DLC is bought content, so it can't be downloaded here: install the packages you have. Each also needs its licence key (README, DLC).", "DLC 是付费内容，无法在这里下载：请安装你已有的安装包。每个 DLC 还需要对应的许可密钥（见 README 的 DLC 部分）。" } },
            { "ver.dlc.btn", new[] { "Install DLC (.pkg)...", "安装 DLC（.pkg）..." } },
            { "ver.change", new[] { "Change", "更改" } },
            { "ver.done", new[] { "The game is at the version you chose.", "游戏已是你选择的版本。" } },
            { "ver.notdone", new[] { "The version wasn't changed; the game is as it was. The log says why.", "版本未更改，游戏保持原样。详情见日志。" } },
            { "ver.space", new[] { "There isn't enough free disk space for the updates (the log says how much is needed).", "磁盘空间不足，无法下载更新（日志中写明需要多少）。" } },
            { "ver.net", new[] { "Downloading from Sony didn't work. Try again later: what's downloaded is kept.", "从 Sony 下载失败。请稍后再试：已下载的部分会保留。" } },
            // A game mod that comes as a zip of PDIPFS files (the GT5 Master Mod): install_mod.ps1
            { "help.mod", new[] { "Install a game mod (.zip)", "安装游戏模组（.zip）" } },
            { "help.modremove", new[] { "Remove the game mod", "移除游戏模组" } },
            { "mod.title", new[] { "Installing the game mod", "正在安装游戏模组" } },
            { "mod.rtitle", new[] { "Removing the game mod", "正在移除游戏模组" } },
            { "mod.done", new[] { "Installed. The first start after this can take a while.", "已安装。之后的第一次启动可能需要一些时间。" } },
            { "mod.notdone", new[] { "The mod wasn't installed. Nothing was changed.", "模组未安装。没有任何更改。" } },
            { "mod.removed", new[] { "Removed. The game's own files are back.", "已移除。游戏原本的文件已恢复。" } },
            { "mod.notremoved", new[] { "The mod wasn't removed.", "模组未能移除。" } },
            { "mod.nofit", new[] { "This mod doesn't fit the game installed here. The Master Mod needs game update 2.11 exactly, and the zip made for your game's region.", "这个模组与这里安装的游戏不匹配。Master Mod 需要游戏更新 2.11（不能更高或更低），并且要用对应你游戏地区的 zip。" } },
            { "mod.noupdate", new[] { "Install the game update the mod needs first (the button above).", "请先安装模组所需的游戏更新（上面的按钮）。" } },
            { "mod.notmod", new[] { "That zip isn't a mod this can install.", "这个 zip 不是可以安装的模组。" } },
            { "mod.ask.remove", new[] { "Remove the game mod?", "移除游戏模组？" } },
            { "mod.ask.remove.text", new[] { "The game's own files come back. A save made with the mod may not load without it.", "游戏原本的文件会恢复。用模组存的存档在没有模组时可能无法读取。" } },
            // The GT5 Master Mod in one window (MasterModForm): master_mod.ps1 finds the newest version on the mod's own site,
            // downloads the zip for the game's ID and installs it; the game is taken to 2.11 first when it isn't there.
            { "help.mm", new[] { "GT5 Master Mod", "GT5 Master Mod" } },
            { "mm.about", new[] { "Nenkai's and ddm's mod for update 2.11: restored debug features and PS2 tracks, new dealerships, Arcade's Master difficulty, custom events and more. It comes straight from the mod's own site, gt5mm.gt-mod.site.", "Nenkai 和 ddm 为 2.11 更新制作的模组：恢复调试功能和 PS2 赛道、新的车行、街机模式 Master 难度、自定义赛事等。直接从模组官网 gt5mm.gt-mod.site 下载。" } },
            { "mm.installed", new[] { "Installed: Master Mod {0}", "已安装：Master Mod {0}" } },
            { "mm.installed.other", new[] { "Installed: {0}", "已安装：{0}" } },
            { "mm.none", new[] { "Not installed", "未安装" } },
            { "mm.newest", new[] { "Newest on the mod's site: {0}", "模组官网上的最新版本：{0}" } },
            { "mm.offline", new[] { "The mod's site couldn't be reached just now.", "暂时无法连接模组官网。" } },
            { "mm.do.ver", new[] { "Takes the game to update 2.11 first (the version the mod needs; downloads {0} MB from Sony), then downloads the Master Mod for your release (about 400 MB) and installs it, then builds the game for 2.11 (about 20 minutes).", "先把游戏更新到 2.11（模组需要的版本；从 Sony 下载 {0} MB），再下载适合你版本的 Master Mod（约 400 MB）并安装，然后为 2.11 构建游戏（约 20 分钟）。" } },
            { "mm.do.ver0", new[] { "Takes the game to update 2.11 first (the version the mod needs; its updates are already downloaded), then downloads the Master Mod for your release (about 400 MB) and installs it, then builds the game for 2.11 (about 20 minutes).", "先把游戏更新到 2.11（模组需要的版本；所需更新已下载），再下载适合你版本的 Master Mod（约 400 MB）并安装，然后为 2.11 构建游戏（约 20 分钟）。" } },
            { "mm.do.new", new[] { "Downloads the Master Mod {0} made for your release (about 400 MB) and installs it. The first start afterwards takes longer.", "下载适合你版本的 Master Mod {0}（约 400 MB）并安装。之后的第一次启动会比较慢。" } },
            { "mm.do.upd", new[] { "Downloads the Master Mod {0} and puts it in place of the one installed. Your saves stay.", "下载 Master Mod {0} 并替换已安装的版本。你的存档不变。" } },
            { "mm.do.same", new[] { "You have the newest version.", "你已经是最新版本。" } },
            { "mm.do.offline", new[] { "Try again later. A zip you downloaded yourself from the mod's site installs with From a zip.", "请稍后再试。你自己从模组官网下载的 zip 可以用“从 zip 安装”安装。" } },
            { "mm.save", new[] { "A save made with the mod may not load without it: keep a copy of your save from before (the GT5\\gamedata folder).", "用模组存的存档在没有模组时可能无法读取：请先备份存档（GT5\\gamedata 文件夹）。" } },
            { "mm.btn.install", new[] { "Install it", "安装" } },
            { "mm.btn.update", new[] { "Update to {0}", "更新到 {0}" } },
            { "mm.btn.same", new[] { "Installed", "已安装" } },
            { "mm.btn.remove", new[] { "Remove it", "移除" } },
            { "mm.btn.zip", new[] { "From a zip...", "从 zip 安装..." } },
            { "mm.title", new[] { "Installing the Master Mod", "正在安装 Master Mod" } },
            { "mm.done", new[] { "Installed. The first start after this can take a while.", "已安装。之后的第一次启动可能需要一些时间。" } },
            { "mm.notdone", new[] { "The Master Mod wasn't installed. The log says why.", "Master Mod 未安装。详情见日志。" } },
            { "mm.net", new[] { "The mod's site couldn't be reached. Try again later: what's downloaded is kept.", "无法连接模组官网。请稍后再试：已下载的部分会保留。" } },
            { "mm.not211", new[] { "The game isn't at update 2.11, which the Master Mod needs.", "游戏不是 Master Mod 需要的 2.11 更新。" } },
            // Joining GT.VOL when it was copied in pieces (Play)
            { "vol.ask", new[] { "Join the game's data?", "合并游戏数据？" } },
            { "vol.text", new[] { "The game's data was copied in pieces, as happens with some USB drives. The game needs it in one piece: joining takes a few minutes and about 12 GB of free space.", "游戏数据是分成多个部分复制的（某些 U 盘会这样）。游戏需要完整的一份：合并需要几分钟和约 12 GB 可用空间。" } },
            { "vol.join", new[] { "Join", "合并" } },
            { "vol.title", new[] { "Joining the game's data", "正在合并游戏数据" } },
            { "vol.done", new[] { "The game's data is in one piece.", "游戏数据已合并完成。" } },
            { "vol.failed", new[] { "The game's data wasn't joined, so the game can't start yet.", "游戏数据未能合并，游戏暂时无法启动。" } },
            // The task strip: questions and progress at the bottom of the page area (class TaskStrip)
            { "ask.add", new[] { "Add it", "添加" } },
            { "ask.notnow", new[] { "Not now", "暂不" } },
            { "ask.keep", new[] { "Keep it", "保留" } },
            { "busy", new[] { "One thing at a time: wait until this one finishes.", "请等当前任务完成后再试。" } },
            { "st.start", new[] { "Starting", "正在开始" } },
            { "st.download", new[] { "Downloading", "正在下载" } },
            { "st.unpack", new[] { "Unpacking", "正在解包" } },
            { "st.prepare", new[] { "Getting ready", "正在准备" } },
            { "st.build", new[] { "Building", "正在构建" } },
            { "st.buildgame", new[] { "Building the game", "正在构建游戏" } },
            { "st.install", new[] { "Installing", "正在安装" } },
            { "st.copy", new[] { "Copying", "正在复制" } },
            { "st.join", new[] { "Joining", "正在合并" } },
            { "st.remove", new[] { "Removing", "正在移除" } },
            { "st.working", new[] { "Working", "正在处理" } },
            { "st.shaders", new[] { "Preparing shaders", "正在准备着色器" } },
            { "st.stopping", new[] { "Stopping", "正在停止" } },
            { "st.done", new[] { "Done.", "完成。" } },
            { "st.failed", new[] { "Didn't finish.", "未完成。" } },
            { "st.stopped", new[] { "Stopped.", "已停止。" } },
            { "st.again", new[] { "You can try again any time.", "之后可随时重试。" } },
            { "st.cancel", new[] { "Cancel", "取消" } },
            { "st.log", new[] { "Open the log", "打开日志" } },
            { "st.closeask", new[] { "This isn't finished yet. Stop it and close the launcher?", "尚未完成。要停止并关闭启动器吗？" } },
            { "st.stopclose", new[] { "Stop and close", "停止并关闭" } },
            { "st.keepgoing", new[] { "Keep going", "继续" } },
            { "fail.net", new[] { "The download didn't finish. Check the internet connection and try again.", "下载未完成。请检查网络连接后重试。" } },
            { "fail.game", new[] { "The game is running. Close it, then try again.", "游戏正在运行。请关闭后重试。" } },
            { "fail.update", new[] { "This needs the newest version first: update on the Updates page.", "需要先更新到最新版本（更新页面）。" } },
            { "fail.notbuilt", new[] { "The game isn't built yet: finish the setup first.", "游戏尚未构建：请先完成安装。" } },
            { "fail.tools", new[] { "The game's build tools weren't found. Running the installer again sets them up.", "未找到游戏的构建工具。重新运行安装程序即可安装。" } },
            { "fail.space", new[] { "There isn't enough free disk space. Free some, then try again.", "磁盘可用空间不足。请释放一些空间后重试。" } },
            { "fail.nonvidia", new[] { "DLSS needs an NVIDIA graphics card, and none was found in this PC.", "DLSS 需要 NVIDIA 显卡，这台电脑上没有找到。" } },
            { "fail.build", new[] { "The build stopped before the end. The log says why: attach it if you report this.", "构建在完成前中断。原因见日志，报告问题时请附上。" } },
            { "fail.other", new[] { "It stopped before the end. The log says why.", "在完成前中断。原因见日志。" } },
            { "fail.start", new[] { "It couldn't be started. The log says why.", "无法启动。原因见日志。" } },
            { "shaders.ask", new[] { "Delete the shader cache ({0} files, {1:0} MB)?\n\nThe game makes them again as you play, with some stutter at first. Saves and settings stay.", "删除着色器缓存（{0} 个文件，{1:0} MB）？\n\n游戏会在游玩时重新生成，起初会有些卡顿。存档和设置不受影响。" } },
            { "shaders.empty", new[] { "The shader cache is already empty.", "着色器缓存已经是空的。" } },
            { "shaders.done", new[] { "Shader cache cleared. The game compiles its shaders again as you play.", "已清除着色器缓存。游戏会在你游玩时重新编译着色器。" } },
            { "shaders.partly", new[] { "Some files couldn't be deleted: close the game and try again.", "部分文件无法删除：请关闭游戏后重试。" } },
            { "shaders.running", new[] { "The game is running: close it first.", "游戏正在运行：请先关闭游戏。" } },
            { "help.readme", new[] { "Read the FAQ", "常见问题" } },
            { "help.changes", new[] { "Changelog", "更新日志" } },
            { "help.discord", new[] { "Discord", "Discord" } },
            { "help.about", new[] { "An unofficial PC port of Gran Turismo 5 made by static recompilation. It needs your own copy of the game; nothing from the game is distributed.", "通过静态重编译制作的非官方《GT赛车5》PC 移植版。需要你自己拥有的游戏副本；不分发任何游戏内容。" } },
            { "on", new[] { "On", "开" } },
            { "off", new[] { "Off", "关" } },
        };
        public static string Get(string key)
        {
            string[] v;
            if (!S.TryGetValue(key, out v)) return key;
            return Zh && v.Length > 1 && v[1].Length > 0 ? v[1] : Tr(v[0]);
        }

        // Further languages: GT5\lang\<code>.txt ("English<TAB>translation", \n = new line), shared with the
        // in-game menu and built into this exe (build-launcher.ps1). A text with no translation shows in English.
        public static readonly string[][] More = {
            new[] { "es", "Español" }, new[] { "pt-br", "Português (Brasil)" }, new[] { "fr", "Français" },
            new[] { "it", "Italiano" }, new[] { "de", "Deutsch" } };
        public static string Lang = "en";              // the language in use: en, zh or one of More
        static Dictionary<string, string> tr;

        // GT5_LAUNCHER_LANG: "" = Windows' display language when the launcher has it, else English.
        public static void SetLang(string v)
        {
            v = (v ?? "").Trim().ToLowerInvariant();
            if (v == "") v = WindowsLang();
            Zh = v == "zh";
            Lang = Zh ? "zh" : "en";
            tr = null;
            if (Zh || v == "en") return;
            var t = Load(v);
            if (t != null && t.Count > 0) { tr = t; Lang = v; }
        }
        public static string WindowsLang()
        {
            string two = "";
            try { two = System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName.ToLowerInvariant(); } catch { }
            if (two == "zh") return "zh";
            if (two == "pt") two = "pt-br";
            return Has(two) ? two : "en";
        }
        public static bool Has(string code)
        {
            try { using (var st = typeof(T).Assembly.GetManifestResourceStream("lang." + code + ".txt")) return st != null; }
            catch { return false; }
        }
        static Dictionary<string, string> Load(string code)
        {
            try
            {
                using (var st = typeof(T).Assembly.GetManifestResourceStream("lang." + code + ".txt"))
                {
                    if (st == null) return null;
                    var d = new Dictionary<string, string>();
                    using (var r = new StreamReader(st, new UTF8Encoding(false)))
                    {
                        string line;
                        while ((line = r.ReadLine()) != null)
                        {
                            int tab = line.IndexOf('\t');
                            if (line.Length == 0 || line[0] == '#' || tab <= 0) continue;
                            string t = Unesc(line.Substring(tab + 1));   // spaces at the ends are meant (", ")
                            if (t.Trim().Length > 0) d[Unesc(line.Substring(0, tab))] = t;
                        }
                    }
                    return d;
                }
            }
            catch { return null; }
        }
        static string Unesc(string s)
        {
            if (s.IndexOf('\\') < 0) return s;
            var b = new StringBuilder(s.Length);
            for (int i = 0; i < s.Length; i++)
            {
                if (s[i] == '\\' && i + 1 < s.Length)
                {
                    char e = s[++i];
                    if (e == 'n') b.Append('\n'); else if (e == 't') b.Append('\t'); else if (e == '\\') b.Append('\\'); else b.Append('\\').Append(e);
                }
                else b.Append(s[i]);
            }
            return b.ToString();
        }
        // An English text in the language in use (the text itself when there's no translation).
        public static string Tr(string en)
        {
            if (tr == null || string.IsNullOrEmpty(en)) return en;
            string t;
            if (!tr.TryGetValue(en.Replace("\r\n", "\n"), out t)) return en;
            return en.Contains("\r\n") ? t.Replace("\n", "\r\n") : t;
        }
    }

    // ---- Settings: environment variables for play.bat ------------------------------------------------
    class Choice
    {
        public string Value, Label;
        // The add-on this choice needs (a DLSS mode needs NVIDIA DLSS): without it the choice is greyed and can't be picked.
        public Addon Needs;
        public Choice(string v, string l) { Value = v; Label = l; }
        public bool Off { get { return Needs != null && !Needs.Present(); } }
        public override string ToString() { return Label; }
    }

    class Settings
    {
        // Every key the launcher manages, with play.bat's default. "" = not set. (LD_WATCH and SPURS_EXTRA_SPUS no
        // longer have rows, as in the game's menu: a value set before is kept, as the game keeps it.) The window
        // starts borderless full screen, as the game's own table has it (gt5_settings_table.h).
        public static readonly string[][] Defaults = new[]
        {
            new[] { "PS3_VIDEO_MODE", "1080" }, new[] { "PS3_ASPECT", "auto" }, new[] { "PS3_WINDOW_SIZE", "" }, new[] { "PS3_MONITOR", "" },
            new[] { "LD_WATCH", "" }, new[] { "SPURS_EXTRA_SPUS", "2" }, new[] { "PAD_BACKGROUND", "1" },
            new[] { "PAD_CURSOR_CLIP", "" }, new[] { "PS3_WHEEL", "" }, new[] { "PS3_WHEEL_RANGE", "" },
            new[] { "PS3_WHEEL_FFB", "" }, new[] { "PS3_WHEEL_FFB_INVERT", "" }, new[] { "PS3_WHEEL_PEDAL_DEADZONE", "" }, new[] { "PS3_LANG", "" },
            new[] { "GT5_LAUNCH_WINDOW", "borderless" }, new[] { "GT5_LAUNCHER_LANG", "" },
            new[] { "GT5_LAUNCHER_HIDE", "1" }, new[] { "GT5_LAUNCHER_AUTOCHECK", "1" },
            new[] { "GT5_SPEED", "" }, new[] { "PS3_SKIP_INTRO", "1" }, new[] { "LD_WATCH_DRAW", "" },
            new[] { "LD_FG_METHOD", "" }, new[] { "LD_FRAMEGEN", "" }, new[] { "LD_FRAMEGEN_MULT", "" }, new[] { "LD_RES_TARGET", "" }, new[] { "LD_AA", "" }, new[] { "LD_FILL", "" }, new[] { "LD_CONV_FILTER", "" }, new[] { "GT5_RENDERER", "" }, new[] { "PS3_TEX_DUMP", "" },
            new[] { "PS3_MOUSE_STEER", "" }, new[] { "PS3_MOUSE_STEER_SENS", "" }, new[] { "PS3_MOUSE_STEER_CENTER", "" },
            new[] { "PS3_PAD_STEER", "" }, new[] { "PS3_PAD_STEER_LOCK", "" },
            new[] { "PS3_KEYS", "" },
            new[] { "PS3_COCKPIT_FOV", "" }, new[] { "PS3_COCKPIT_SEAT", "" }, new[] { "PS3_COCKPIT_HEIGHT", "" },
            new[] { "PS3_COCKPIT_HEAD", "" }, new[] { "PS3_COCKPIT_LEVEL", "" }, new[] { "PS3_COCKPIT_LOOK", "" },
            new[] { "PS3_HEADTRACK", "" }, new[] { "PS3_HEADTRACK_PORT", "" },
            new[] { "GT5_LOOK", "" }, new[] { "GT5_LOOK_COLOUR", "" }, new[] { "GT5_LOOK_CONTRAST", "" }, new[] { "GT5_LOOK_BRIGHT", "" }, new[] { "GT5_LOOK_WARM", "" }, new[] { "GT5_LOOK_PIXELS", "" },
            new[] { "GT5_MUSIC", "" }, new[] { "GT5_MUSIC_DIR", "" }, new[] { "GT5_MUSIC_SHUFFLE", "" }, new[] { "GT5_MUSIC_MENU_DIR", "" }, new[] { "GT5_MUSIC_RACE_DIR", "" }, new[] { "GT5_MUSIC_SLIDESHOW_DIR", "" }, new[] { "GT5_MUSIC_PRERACE_DIR", "" }, new[] { "GT5_MUSIC_POSTRACE_DIR", "" }, new[] { "GT5_MUSIC_FINISH_DIR", "" }, new[] { "GT5_MUSIC_DEALER_DIR", "" }, new[] { "GT5_MUSIC_DEALER_KEEP", "" }, new[] { "GT5_MUSIC_USEDCAR_DIR", "" }, new[] { "GT5_MUSIC_USEDCAR_KEEP", "" }, new[] { "GT5_MUSIC_GTAUTO_DIR", "" }, new[] { "GT5_MUSIC_GTAUTO_KEEP", "" }, new[] { "GT5_MUSIC_TUNING_DIR", "" }, new[] { "GT5_MUSIC_TUNING_KEEP", "" }, new[] { "GT5_MUSIC_REWARD_DIR", "" }, new[] { "GT5_MUSIC_REWARD_KEEP", "" }, new[] { "GT5_PHOTO_DIR", "" },
            new[] { "GT5_HUD_INPUTS", "" }, new[] { "GT5_HUD_DELTA", "" }, new[] { "GT5_HUD_RADAR", "" }, new[] { "GT5_HUD_RADAR_RANGE", "" }, new[] { "GT5_HUD_RADAR_POS", "" }, new[] { "GT5_HUD_RADAR_SIZE", "" }, new[] { "GT5_HUD_RADAR_STYLE", "" }, new[] { "GT5_HUD_RADAR_X", "" }, new[] { "GT5_HUD_RADAR_Y", "" }, new[] { "GT5_TELEMETRY", "" }, new[] { "GT5_TELEMETRY_ADDR", "" },
            new[] { "PS3_OUTSIDE_FOV", "" }, new[] { "PS3_CHASE_DIST", "" }, new[] { "PS3_CHASE_HEIGHT", "" }, new[] { "GT5_ORBIT_CAM", "" }, new[] { "PS3_USER_NAME", "" }, new[] { "GT5_DISCORD_APP", "" },
            // The Detail page (BuildDetailPage): for slow PCs. "" = the game's own.
            new[] { "PS3_CAR_DETAIL", "" }, new[] { "PS3_WORLD_DETAIL", "" }, new[] { "PS3_CAR_NO_SHADOW", "" }, new[] { "PS3_CAR_SHADOW_NEAR", "" }, new[] { "PS3_CAR_SHADOW_DIST", "" }, new[] { "PS3_CAR_NO_REFLECT", "" },
            new[] { "LD_TEX_DETAIL", "" }, new[] { "LD_TEX_FILTER", "" }, new[] { "GT5_DETAIL", "" }, new[] { "GT5_AUTO_DETAIL", "" },
            new[] { "PS3_SHADOW_DIST", "" }, new[] { "PS3_SHADOW_CASCADES", "" }, new[] { "PS3_LIGHT_SHADOWS", "" }, new[] { "PS3_WORLD_ROUGHEST", "" },
            new[] { "PS3_RACE_CARS", "" }, new[] { "PS3_NO_MIRROR", "" }, new[] { "PS3_NO_CROWD", "" }, new[] { "PS3_NO_WINDOW_FX", "" },
            new[] { "PS3_SHADOW_RATE", "" }, new[] { "PS3_ENVMAP_RATE", "" }, new[] { "PS3_NO_INTERIOR", "" },
            // LAN play (BuildLanPage; play.bat turns them into the game's network settings).
            new[] { "GT5_LAN", "" }, new[] { "GT5_LAN_IP", "" }, new[] { "GT5_LAN_PEERS", "" }, new[] { "GT5_LAN_ID", "" }, new[] { "GT5_LAN_PASSWORD", "" },
        };
        // True when there was no settings.bat yet: the launcher's first start on this install.
        public bool Fresh;
        public Dictionary<string, string> V = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
        readonly string path;
        const string SpeedMark = "REM Speed";
        const string OwnMark = "REM Your own lines";
        // set "NAME=value", and set NAME=value without the quotes, which cmd takes just the same
        // (before v0.1.86 a line without them was dropped at the next save).
        static readonly Regex SetLine = new Regex("^\\s*@?set\\s+(?:\"([A-Za-z0-9_]+)=(.*)\"|([A-Za-z0-9_]+)=(.*))\\s*$", RegexOptions.IgnoreCase);
        // The Speed lines older launchers wrote after SpeedMark for 30 fps: the launcher's, not the player's.
        static readonly string[] SpeedKeys = { "LD_WATCH", "LD_WATCH_PRIORITY", "LD_WATCH_DRAW" };

        // The values as the file had them when it was last read or written. A value the launcher hasn't
        // changed since then gives way to an edit made by hand meanwhile: the launcher stays open (hidden)
        // while the game runs, and before v0.1.67 its next save wrote its old copy over lines players had
        // added, such as PS3_WHEEL_PEDALS ("it just got deleted every time I launched the game").
        Dictionary<string, string> Base;

        public Settings(string path)
        {
            this.path = path;
            Fresh = !File.Exists(path);
            foreach (var d in Defaults) V[d[0]] = d[1];
            try { foreach (var kv in Read(path)) V[kv.Key] = kv.Value; } catch { }
            Base = new Dictionary<string, string>(V, StringComparer.OrdinalIgnoreCase);
            stamp = Stamp();
            HasSpeedLines = SpeedLinesInFile();
        }

        // The file still ends in the Speed lines an older launcher wrote for 30 fps (LD_WATCH=2 ...): the next save
        // leaves them out (LauncherForm.Normalize saves at once then).
        public bool HasSpeedLines;
        bool SpeedLinesInFile()
        {
            try
            {
                if (!File.Exists(path)) return false;
                foreach (var line in File.ReadAllLines(path))
                    if (line.Trim().StartsWith(SpeedMark, StringComparison.OrdinalIgnoreCase)) return true;
            }
            catch { }
            return false;
        }

        // The file's size and time when it was last read or written here. The game's own menu (F1) writes the same
        // file while the launcher waits, so the launcher reads it again when the game has ended and whenever its
        // window comes to the front (ChangedOnDisk, Reload).
        string stamp;
        string Stamp()
        {
            try { var f = new FileInfo(path); return f.Exists ? f.Length + "/" + f.LastWriteTimeUtc.Ticks : ""; } catch { return ""; }
        }
        public bool ChangedOnDisk() { return Stamp() != stamp; }

        // The file as it is now: every key takes the file's value (or its default when the file has none), except one
        // the launcher changed and hasn't written yet (there is none normally: each change is written at once).
        // True when any value changed.
        public bool Reload()
        {
            Dictionary<string, string> disk;
            try { if (!File.Exists(path)) return false; disk = Read(path); } catch { return false; }
            var now = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var d in Defaults) now[d[0]] = d[1];
            foreach (var kv in disk) now[kv.Key] = kv.Value;
            var next = new Dictionary<string, string>(now, StringComparer.OrdinalIgnoreCase);
            foreach (var kv in V) { string b; if (!Base.TryGetValue(kv.Key, out b) || b != kv.Value) next[kv.Key] = kv.Value; }
            bool changed = next.Count != V.Count;
            foreach (var kv in next) { string v; if (!V.TryGetValue(kv.Key, out v) || v != kv.Value) { changed = true; break; } }
            V = next;
            Base = now;
            stamp = Stamp();
            HasSpeedLines = SpeedLinesInFile();
            return changed;
        }

        static bool IsSpeedKey(string k)
        {
            foreach (var s in SpeedKeys) if (s.Equals(k, StringComparison.OrdinalIgnoreCase)) return true;
            return false;
        }
        // Lines the launcher writes itself (now or in earlier versions), so not the player's own.
        static bool LauncherLine(string t)
        {
            return t.Length == 0 || t.Equals("@echo off", StringComparison.OrdinalIgnoreCase)
                || t.StartsWith("REM Written by the GT5 Launcher", StringComparison.OrdinalIgnoreCase)
                || t.StartsWith("REM launcher, or edit them here", StringComparison.OrdinalIgnoreCase)
                || t.StartsWith("REM Lines of your own", StringComparison.OrdinalIgnoreCase)
                || t.StartsWith(OwnMark, StringComparison.OrdinalIgnoreCase)
                || t.StartsWith(SpeedMark, StringComparison.OrdinalIgnoreCase);
        }

        static Dictionary<string, string> Read(string path) { return Read(path, null); }

        // The set lines of a settings.bat; any other line of the player's own goes to `own` as written.
        // A key set twice takes the later value, as cmd does: a line added at the end of the file wins.
        // The Speed lines older launchers added after SpeedMark are the launcher's own and left out, but reading
        // goes on past them (before v0.1.86 it stopped there, and a player's lines added below them were dropped).
        // v0.1.20-v0.1.22 wrote the Speed lines with no marker, so they were read back as LD_WATCH=2 and
        // 30 fps stayed on after Speed was set back: for those keys the first value counts, and
        // LD_WATCH_PRIORITY that came with such a repeated LD_WATCH is dropped.
        static Dictionary<string, string> Read(string path, List<string> own)
        {
            var r = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            bool speedSection = false, speedLines = false;
            foreach (var line in File.ReadAllLines(path))
            {
                string t = line.Trim();
                if (t.StartsWith(SpeedMark, StringComparison.OrdinalIgnoreCase)) { speedSection = true; continue; }
                var m = SetLine.Match(line);
                if (!m.Success) { if (own != null && !LauncherLine(t)) own.Add(line.TrimEnd()); continue; }
                bool quoted = m.Groups[1].Success;
                string k = quoted ? m.Groups[1].Value : m.Groups[3].Value;
                string v = quoted ? m.Groups[2].Value : m.Groups[4].Value.TrimEnd();
                if (IsSpeedKey(k))
                {
                    if (speedSection) continue;
                    if (r.ContainsKey(k)) { if (k.Equals("LD_WATCH", StringComparison.OrdinalIgnoreCase)) speedLines = true; continue; }
                    if (speedLines && k.Equals("LD_WATCH_PRIORITY", StringComparison.OrdinalIgnoreCase)) continue;
                }
                r[k] = v;
            }
            return r;
        }

        static bool Managed(string k)
        {
            foreach (var d in Defaults) if (d[0].Equals(k, StringComparison.OrdinalIgnoreCase)) return true;
            return false;
        }

        // Takes in what was edited by hand since the last read or write: a key the launcher changed keeps
        // the launcher's value, any other key takes the file's, and a line of the player's own that was
        // deleted by hand stays deleted.
        void Merge()
        {
            Dictionary<string, string> disk;
            try { if (!File.Exists(path)) return; disk = Read(path); } catch { return; }
            var keys = new HashSet<string>(V.Keys, StringComparer.OrdinalIgnoreCase);
            keys.UnionWith(disk.Keys);
            keys.UnionWith(Base.Keys);
            var merged = new Dictionary<string, string>(StringComparer.OrdinalIgnoreCase);
            foreach (var k in keys)
            {
                string v, b, d;
                bool inV = V.TryGetValue(k, out v), inB = Base.TryGetValue(k, out b);
                if (inV != inB || (inV && v != b)) { if (inV) merged[k] = v; }
                else if (disk.TryGetValue(k, out d)) merged[k] = d;
                else if (inV && Managed(k)) merged[k] = v;
            }
            V = merged;
        }

        public string Get(string k) { string v; return V.TryGetValue(k, out v) ? v : ""; }
        public void Set(string k, string v) { V[k] = v ?? ""; }
        public void Save()
        {
            Merge();
            // Lines of the player's own that aren't settings (comments, anything else) are kept as written.
            var own = new List<string>();
            try { if (File.Exists(path)) Read(path, own); } catch { }
            var sb = new StringBuilder();
            sb.AppendLine("@echo off");
            sb.AppendLine("REM Written by the GT5 Launcher; play.bat runs it after its own defaults. Change these in the");
            sb.AppendLine("REM launcher, or edit them here: one set \"NAME=value\" per line, an empty value means not set.");
            sb.AppendLine("REM Lines of your own (like PS3_WHEEL_PEDALS) are kept, wherever you add them.");
            var keys = new List<string>(V.Keys);
            keys.Sort(StringComparer.OrdinalIgnoreCase);
            foreach (var k in keys)
                sb.AppendLine(string.Format("set \"{0}={1}\"", k, V[k].Replace("\"", "")));
            if (own.Count > 0)
            {
                sb.AppendLine(OwnMark + ", as you wrote them:");
                foreach (var l in own) sb.AppendLine(l);
            }
            // Frame rate (GT5_SPEED) is read by the game itself now (its half rate, libs\video\rsx_frame_rate.c): no
            // Speed lines after the keys any more. A file that has them from an older launcher loses them here
            // (Read leaves them out), and the game reads such a file without them meanwhile (gt5_settings.c).
            File.WriteAllText(path, sb.ToString(), new UTF8Encoding(false));
            Base = new Dictionary<string, string>(V, StringComparer.OrdinalIgnoreCase);
            stamp = Stamp();
            HasSpeedLines = false;
        }
    }

    class ModInfo
    {
        public string Name, Description, Switch;
        public bool Default;
        // The Mods page: its folder, where it came from ("rpcs3": an RPCS3 patch, with the patch's own name and authors),
        // whether it changes the game's code (built in) or data (written at start-up), and an RPCS3 patch's settings.
        public string Dir = "", Source = "", Title = "", Author = "";
        public string Folder = "", Version = "";   // its folder's name in GT5\mods (what mod_tool.py knows it by)
        public bool Code, Data;
        public bool Cars;   // "cars": changes car stats (src/gt5_carstats.cpp); shown to other players in LAN play
        public bool Events; // "events": changes numbers of the game's events (src/gt5_modevents.cpp)
        public bool Files;  // a files folder: replaces files of the game (src/gt5_modfiles.cpp); shown the same way
        public List<ModValue> Values = new List<ModValue>();
    }

    // A setting of an RPCS3 patch made into a mod (rpcs3_mods.py: "values" in mod.json and in its --json list).
    class ModValue
    {
        public string Name = "", Type = "", Min = "", Max = "", Default = "", Value = "";
        public List<string[]> Allowed = new List<string[]>();   // [label, value]: a list to pick from; empty: a number

        public static ModValue From(Dictionary<string, object> d)
        {
            var v = new ModValue { Name = ModTools.Str(d, "name"), Type = ModTools.Str(d, "type"), Min = ModTools.Str(d, "min"),
                                   Max = ModTools.Str(d, "max"), Default = ModTools.Str(d, "default") };
            // mod.json: "value" is the one chosen; the --json list: "value" is the patch's default, "current" the chosen one.
            v.Value = d.ContainsKey("current") ? ModTools.Str(d, "current") : ModTools.Str(d, "value");
            if (v.Default == "") v.Default = ModTools.Str(d, "value");
            object o;
            if (d.TryGetValue("allowed", out o) && o is System.Collections.IEnumerable && !(o is string))
                foreach (object pair in (System.Collections.IEnumerable)o)
                {
                    var l = new List<string>();
                    if (pair is System.Collections.IEnumerable && !(pair is string))
                        foreach (object x in (System.Collections.IEnumerable)pair) l.Add(Convert.ToString(x, CultureInfo.InvariantCulture));
                    if (l.Count == 2) v.Allowed.Add(l.ToArray());
                }
            return v;
        }

        public static List<ModValue> ListFrom(Dictionary<string, object> d)
        {
            var list = new List<ModValue>();
            object o;
            if (d != null && d.TryGetValue("values", out o) && o is System.Collections.IEnumerable && !(o is string))
                foreach (object x in (System.Collections.IEnumerable)o)
                {
                    var vd = x as Dictionary<string, object>;
                    if (vd != null) list.Add(ModValue.From(vd));
                }
            return list;
        }

        int Index(string val)
        {
            for (int i = 0; i < Allowed.Count; i++) if (Allowed[i][0] == val || Allowed[i][1] == val) return i;
            return -1;
        }

        // A list or a number box at (x, y) showing cur; changed(the new value) when the player picks another.
        public Control Make(int x, int y, string cur, Action<string> changed)
        {
            if (Allowed.Count > 0)
            {
                var cb = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Look.Panel, ForeColor = Look.Text,
                                        Location = new Point(x, y), Width = 240, DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 };
                cb.DrawItem += LauncherForm.DrawDarkItem;
                foreach (var a in Allowed) cb.Items.Add(a[0]);
                int i = Index(cur);
                cb.SelectedIndex = i >= 0 ? i : Math.Max(0, Index(Default));
                cb.SelectedIndexChanged += delegate { if (cb.SelectedIndex >= 0) changed(Allowed[cb.SelectedIndex][0]); };
                return cb;
            }
            decimal lo, hi, now;
            if (!decimal.TryParse(Min, NumberStyles.Float, CultureInfo.InvariantCulture, out lo)) lo = -100000m;
            if (!decimal.TryParse(Max, NumberStyles.Float, CultureInfo.InvariantCulture, out hi)) hi = 100000m;
            if (hi < lo) hi = lo;
            if (!decimal.TryParse(cur, NumberStyles.Float, CultureInfo.InvariantCulture, out now)) now = lo;
            var n = new NumericUpDown { Minimum = lo, Maximum = hi, DecimalPlaces = 3, Increment = hi - lo > 20m ? 1m : 0.05m,
                                        BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                        Location = new Point(x, y), Width = 110, TextAlign = HorizontalAlignment.Right };
            n.Value = Math.Max(lo, Math.Min(hi, now));
            n.ValueChanged += delegate { changed(n.Value.ToString("0.###", CultureInfo.InvariantCulture)); };
            return n;
        }
    }

    // The Mods page's tools: rpcs3_mods.py through the install's own Python (no window, answered on the window's
    // thread), and RPCS3's patch list, fetched from rpcs3.net when the player asks (the same address RPCS3's own patch
    // manager uses; its answer is JSON whose "patch" is patch.yml's text), kept in <install>\downloads\rpcs3.
    static class ModTools
    {
        public const string ListUrl = "https://rpcs3.net/compatibility?patch&api=v1&v=1.2";
        public static string Py(Paths P) { return Path.Combine(P.Root, "venv", "Scripts", "python.exe"); }
        public static string Script(Paths P) { return Path.Combine(P.Gt5, "scripts", "rpcs3_mods.py"); }
        public static string PatchFile(Paths P) { return Path.Combine(P.Root, "downloads", "rpcs3", "patch.yml"); }
        // mod_tool.py: mods as zips and what each mod does on this copy of the game; save_backup.py: the save as a zip.
        public static string Tool(Paths P) { return Path.Combine(P.Gt5, "scripts", "mod_tool.py"); }
        public static string SaveTool(Paths P) { return Path.Combine(P.Gt5, "scripts", "save_backup.py"); }
        public static string SaveEditTool(Paths P) { return Path.Combine(P.Gt5, "scripts", "save_edit.py"); }
        public static bool Ready(Paths P, string script) { return File.Exists(script) && File.Exists(Py(P)); }

        // The JSON object a tool printed with --json (its last line that is one), or null.
        public static Dictionary<string, object> Json(string output)
        {
            if (string.IsNullOrEmpty(output)) return null;
            var lines = output.Replace("\r", "").Split('\n');
            for (int i = lines.Length - 1; i >= 0; i--)
            {
                string l = lines[i].Trim();
                if (!l.StartsWith("{")) continue;
                try { return new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.Deserialize<Dictionary<string, object>>(l); } catch { }
            }
            return null;
        }

        // What a tool said went wrong, as the words for "why" (prefix + why) when the launcher has them, else its own sentence.
        public static string Why(Dictionary<string, object> r, string prefix, string otherKey, string o, string e)
        {
            string why = Str(r, "why"), text = Str(r, "text");
            if (text == "") text = LastLine(o, e);
            if (why != "" && T.Get(prefix + why) != prefix + why)
                return T.Get(prefix + why).Contains("{0}") ? string.Format(T.Get(prefix + why), text) : T.Get(prefix + why);
            return string.Format(T.Get(otherKey), text);
        }

        public static string Str(Dictionary<string, object> d, string k)
        {
            object o;
            return d != null && d.TryGetValue(k, out o) && o != null ? Convert.ToString(o, CultureInfo.InvariantCulture) : "";
        }
        public static bool True(Dictionary<string, object> d, string k)
        {
            object o;
            return d != null && d.TryGetValue(k, out o) && o is bool && (bool)o;
        }
        // "patches" / "data" in mod.json: {EBOOT SHA-1: [...]}, with something in it.
        public static bool Has(Dictionary<string, object> d, string k)
        {
            object o;
            if (d == null || !d.TryGetValue(k, out o)) return false;
            var m = o as Dictionary<string, object>;
            if (m == null) return false;
            foreach (var kv in m)
            {
                var c = kv.Value as System.Collections.ICollection;
                if (c != null && c.Count > 0) return true;
            }
            return false;
        }

        public static string LastLine(string a, string b)
        {
            foreach (string s in new[] { a, b })
            {
                if (string.IsNullOrEmpty(s)) continue;
                var lines = s.Replace("\r", "").Split('\n');
                for (int i = lines.Length - 1; i >= 0; i--) if (lines[i].Trim() != "") return lines[i].Trim();
            }
            return "?";
        }

        static string Quote(string a)
        {
            if (a.Length > 0 && a.IndexOfAny(new[] { ' ', '\t', '"' }) < 0) return a;
            var sb = new StringBuilder("\"");
            int bs = 0;
            foreach (char c in a)
            {
                if (c == '\\') { bs++; continue; }
                if (c == '"') { sb.Append('\\', bs * 2 + 1); sb.Append('"'); bs = 0; continue; }
                sb.Append('\\', bs); bs = 0; sb.Append(c);
            }
            sb.Append('\\', bs * 2); sb.Append('"');
            return sb.ToString();
        }

        // (exit code, its output, its errors); -1 when Python couldn't start.
        public static void Run(Control owner, Paths P, List<string> args, Action<int, string, string> done)
        {
            var t = new Thread(delegate ()
            {
                int code; string o, e;
                Exec(P, args, out code, out o, out e);
                try { owner.BeginInvoke((MethodInvoker)delegate { done(code, o, e); }); } catch { }
            });
            t.IsBackground = true;
            t.Start();
        }

        // The same, waited for: on a thread of the caller's choosing.
        public static void Exec(Paths P, List<string> args, out int code, out string o, out string e)
        {
            code = -1; o = ""; e = "";
            try
            {
                var q = new List<string>();
                foreach (var a in args) q.Add(Quote(a));
                var si = new ProcessStartInfo(Py(P), string.Join(" ", q.ToArray()))
                {
                    UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true,
                    WorkingDirectory = P.Gt5, StandardOutputEncoding = Encoding.UTF8, StandardErrorEncoding = Encoding.UTF8
                };
                // Another Python's settings (Anaconda and others set them for everyone) would load that one's libraries.
                si.EnvironmentVariables.Remove("PYTHONHOME"); si.EnvironmentVariables.Remove("PYTHONPATH");
                si.EnvironmentVariables["PYTHONIOENCODING"] = "utf-8";
                using (var pr = Process.Start(si))
                {
                    var err = pr.StandardError.ReadToEndAsync();
                    o = pr.StandardOutput.ReadToEnd();
                    pr.WaitForExit();
                    e = err.Result;
                    code = pr.ExitCode;
                }
            }
            catch (Exception ex) { e = ex.Message; }
        }

        // null when the list arrived, else why not.
        public static string Download(Paths P)
        {
            try
            {
                ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
                string json;
                using (var wc = new WebClient())
                {
                    wc.Encoding = Encoding.UTF8;
                    wc.Headers[HttpRequestHeader.UserAgent] = "GT5Launcher";
                    json = wc.DownloadString(ListUrl);
                }
                var d = new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.Deserialize<Dictionary<string, object>>(json);
                if (Str(d, "return_code") != "0" || !(d["patch"] is string) || ((string)d["patch"]).Length < 100) return "rpcs3.net sent no list";
                string f = PatchFile(P);
                Directory.CreateDirectory(Path.GetDirectoryName(f));
                File.WriteAllText(f + ".part", (string)d["patch"], new UTF8Encoding(false));
                if (File.Exists(f)) File.Delete(f);
                File.Move(f + ".part", f);
                return null;
            }
            catch (Exception e) { return e.Message; }
        }

        // rpcs3_mods.py --add for one patch, with its settings.
        public static List<string> AddArgs(Paths P, string name, Dictionary<string, string> values)
        {
            var a = new List<string> { Script(P), PatchFile(P), "--add", name };
            if (values != null)
                foreach (var kv in values) { a.Add("--set"); a.Add(kv.Key + "=" + kv.Value); }
            return a;
        }

        // A mod folder rpcs3_mods.py made (the only ones the RPCS3 window removes).
        public static bool FromRpcs3(string dir)
        {
            try
            {
                var d = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(Path.Combine(dir, "mod.json")));
                return Str(d, "source") == "rpcs3";
            }
            catch { return false; }
        }
    }

    // Mods > Add patches from RPCS3: RPCS3's community patches for this copy of the game, as rpcs3_mods.py lists them, a
    // tick each for the ones that can work in the port (greyed, with the reason, for the rest), their settings under the
    // list. Apply adds the ticked ones as mods (GT5\mods\rpcs3-<name>) and removes the ones unticked.
    class Rpcs3Form : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        readonly Paths P;
        readonly ListView list;
        readonly Label notes, state;
        readonly Panel settings;
        readonly FlatButton getBtn, applyBtn, closeBtn;
        readonly Dictionary<string, Dictionary<string, string>> chosen = new Dictionary<string, Dictionary<string, string>>();
        bool busy, filling;
        public int Changed;          // mods added, changed or removed
        public bool CodeChanged;     // one of them changes the game's code: the game needs building again
        public bool Ready;           // the list is shown (or there is none to show): for the screenshots

        public Rpcs3Form(Paths p)
        {
            P = p;
            Text = T.Get("r3.title");
            ClientSize = new Size(820, 620);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("r3.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("r3.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(780, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 10;
            list = new ListView { View = View.Details, CheckBoxes = true, FullRowSelect = true, HideSelection = false, MultiSelect = false,
                                  HeaderStyle = ColumnHeaderStyle.None, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(780, 250) };
            list.Columns.Add("", 330); list.Columns.Add("", 170); list.Columns.Add("", 258);
            list.ItemCheck += delegate (object s, ItemCheckEventArgs e)
            {
                if (filling) return;
                var r = list.Items[e.Index].Tag as Dictionary<string, object>;
                if (busy || r == null || !ModTools.True(r, "fits")) e.NewValue = e.CurrentValue;
            };
            list.SelectedIndexChanged += delegate { ShowRow(list.SelectedItems.Count > 0 ? list.SelectedItems[0].Tag as Dictionary<string, object> : null); };
            Controls.Add(list);
            y += 258;
            notes = new Label { ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y), Size = new Size(780, 52), AutoEllipsis = true };
            Controls.Add(notes);
            y += 56;
            settings = new Panel { Location = new Point(x, y), Size = new Size(780, 560 - y), BackColor = Look.Bg, AutoScroll = true };
            Controls.Add(settings);
            state = new Label { ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Location = new Point(x, 570), Size = new Size(250, 40),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            // RPCS3's own patch list, downloaded only when this is pressed (ModTools.Download), then listed for this game.
            getBtn = new FlatButton(T.Get("r3.get"), Look.Panel, Look.NavHot) { Location = new Point(280, 574), Size = new Size(260, 34) };
            getBtn.Click += delegate { GetList(); };
            applyBtn = new FlatButton(T.Get("r3.apply"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(550, 574), Size = new Size(120, 34) };
            applyBtn.Click += delegate { Apply(); };
            closeBtn = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(680, 574), Size = new Size(120, 34) };
            closeBtn.Click += delegate { Close(); };
            Controls.Add(getBtn); Controls.Add(applyBtn); Controls.Add(closeBtn);
            Shown += delegate
            {
                try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { }
                if (File.Exists(ModTools.PatchFile(P))) ListPatches(); else { notes.Text = T.Get("r3.none"); Ready = true; }
            };
            FormClosing += delegate (object s, FormClosingEventArgs e) { if (busy) e.Cancel = true; };
        }

        void Busy(bool on, string key)
        {
            busy = on;
            getBtn.Enabled = applyBtn.Enabled = closeBtn.Enabled = !on;
            Cursor = on ? Cursors.AppStarting : Cursors.Default;
            if (key != null) state.Text = T.Get(key);
        }

        void GetList()
        {
            Busy(true, "r3.getting");
            var t = new Thread(delegate ()
            {
                string err = ModTools.Download(P);
                try
                {
                    BeginInvoke((MethodInvoker)delegate
                    {
                        Busy(false, null);
                        if (err != null) state.Text = string.Format(T.Get("r3.fail"), err); else ListPatches();
                    });
                }
                catch { }
            });
            t.IsBackground = true;
            t.Start();
        }

        void ListPatches()
        {
            Busy(true, "r3.reading");
            ModTools.Run(this, P, new List<string> { ModTools.Script(P), ModTools.PatchFile(P), "--json" }, delegate (int code, string o, string e)
            {
                Busy(false, null);
                Ready = true;
                if (code != 0) { state.Text = string.Format(T.Get("r3.fail"), ModTools.LastLine(e, o)); return; }
                try
                {
                    var d = new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.Deserialize<Dictionary<string, object>>(o);
                    object ps;
                    Fill(d.TryGetValue("patches", out ps) ? ps as System.Collections.IEnumerable : null);
                }
                catch (Exception ex) { state.Text = string.Format(T.Get("r3.fail"), ex.Message); }
            });
        }

        static int Code(Dictionary<string, object> r) { int n; return int.TryParse(ModTools.Str(r, "code"), out n) ? n : 0; }

        void Fill(System.Collections.IEnumerable ps)
        {
            filling = true;
            list.BeginUpdate();
            list.Items.Clear();
            int n = 0, ok = 0;
            var rows = new List<Dictionary<string, object>>();
            if (ps != null) foreach (object o in ps) { var r = o as Dictionary<string, object>; if (r != null) rows.Add(r); }
            // The ones that can be used first.
            foreach (bool fits in new[] { true, false })
                foreach (var r in rows)
                {
                    if (ModTools.True(r, "fits") != fits) continue;
                    n++; if (fits) ok++;
                    var it = new ListViewItem(ModTools.Str(r, "name")) { Tag = r, Checked = fits && ModTools.True(r, "added") };
                    it.SubItems.Add(ModTools.Str(r, "author"));
                    it.SubItems.Add(fits ? T.Get(Code(r) > 0 ? "r3.kcode" : "r3.kdata") : ModTools.Str(r, "why"));
                    if (!fits) it.ForeColor = Look.Dim;
                    list.Items.Add(it);
                }
            list.EndUpdate();
            filling = false;
            string when = File.GetLastWriteTime(ModTools.PatchFile(P)).ToString("d", CultureInfo.CurrentCulture);
            state.Text = n == 0 ? T.Get("r3.empty") : string.Format(T.Get("r3.listed"), n, ok, when);
            if (list.Items.Count > 0) list.Items[0].Selected = true; else ShowRow(null);
        }

        string Current(string patch, ModValue v)
        {
            Dictionary<string, string> c;
            string s;
            return chosen.TryGetValue(patch, out c) && c.TryGetValue(v.Name, out s) ? s : v.Value;
        }

        void ShowRow(Dictionary<string, object> r)
        {
            settings.Controls.Clear();
            if (r == null) { notes.Text = ""; return; }
            string name = ModTools.Str(r, "name"), n = ModTools.Str(r, "notes");
            bool fits = ModTools.True(r, "fits");
            notes.Text = fits ? n : string.Format(T.Get("r3.no"), ModTools.Str(r, "why")) + (n != "" ? "  " + n : "");
            int yy = 0;
            foreach (var v in ModValue.ListFrom(r))
            {
                settings.Controls.Add(new Label { Text = v.Name, AutoSize = true, ForeColor = Look.Text, Location = new Point(0, yy + 4) });
                var vv = v;
                var c = v.Make(250, yy, Current(name, v), delegate (string nv)
                {
                    if (!chosen.ContainsKey(name)) chosen[name] = new Dictionary<string, string>();
                    chosen[name][vv.Name] = nv;
                });
                c.Enabled = fits;
                settings.Controls.Add(c);
                yy += 34;
            }
        }

        // Ticked and new, or already a mod with a setting changed here.
        bool WantsAdd(ListViewItem it, Dictionary<string, object> r)
        {
            if (!it.Checked || !ModTools.True(r, "fits")) return false;
            if (!ModTools.True(r, "added")) return true;
            string name = ModTools.Str(r, "name");
            foreach (var v in ModValue.ListFrom(r)) if (Current(name, v) != v.Value) return true;
            return false;
        }

        void Apply()
        {
            var adds = new List<Dictionary<string, object>>();
            foreach (ListViewItem it in list.Items)
            {
                var r = (Dictionary<string, object>)it.Tag;
                if (WantsAdd(it, r)) { adds.Add(r); continue; }
                if (it.Checked || !ModTools.True(r, "added")) continue;
                string dir = Path.Combine(P.Mods, ModTools.Str(r, "mod"));
                try
                {
                    if (Directory.Exists(dir) && ModTools.FromRpcs3(dir)) Directory.Delete(dir, true);
                    Changed++;
                    if (Code(r) > 0) CodeChanged = true;
                }
                catch (Exception ex) { state.Text = string.Format(T.Get("r3.fail"), ex.Message); return; }
            }
            if (adds.Count == 0) { Close(); return; }
            Busy(true, "r3.applying");
            AddNext(adds, 0);
        }

        void AddNext(List<Dictionary<string, object>> adds, int i)
        {
            if (i >= adds.Count) { Busy(false, null); Close(); return; }
            var r = adds[i];
            string name = ModTools.Str(r, "name");
            Dictionary<string, string> vals;
            chosen.TryGetValue(name, out vals);
            ModTools.Run(this, P, ModTools.AddArgs(P, name, vals), delegate (int code, string o, string e)
            {
                if (code != 0)
                {
                    Busy(false, null);
                    state.Text = string.Format(T.Get("r3.fail"), ModTools.LastLine(o, e));
                    return;
                }
                Changed++;
                if (Code(r) > 0) CodeChanged = true;
                AddNext(adds, i + 1);
            });
        }
    }

    // ---- Car stats (Mods page): the player's own car-stats mod, GT5\mods\car-stats\mod.json ------------------------
    // A car (its label, from mods\car_labels.txt, which the game writes once it has read its car database) and new
    // weight / power / torque / rev limit / drag / front weight / price: a number sets, "x1.5" multiplies, "+20" /
    // "-20" adds, empty keeps the game's. The game applies them as it reads the car (src\gt5_carstats.cpp). Saved
    // with no car, the mod still has the game write the car list at its next start. Fields this window does not show
    // (raw columns written into the mod.json by hand) are kept as they are when it saves.
    class CarStatsForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        public const string ModName = "car-stats";
        static readonly string[] Fields = { "weight", "power", "torque", "rev_limit", "drag", "front_weight", "price" };
        static readonly string[] Names = { "cs.weight", "cs.power", "cs.torque", "cs.revlimit", "cs.drag", "cs.frontw", "cs.price" };
        const int N = 7;
        static readonly Regex Value = new Regex(@"^\s*((x|X|\*)?\d+(\.\d+)?|[+-]\d+(\.\d+)?)\s*$");
        readonly Paths P;
        readonly ComboBox car;
        readonly TextBox[] boxes = new TextBox[N];
        readonly ListView list;
        readonly Label state;
        readonly SortedDictionary<string, string[]> cars = new SortedDictionary<string, string[]>(StringComparer.Ordinal);
        readonly Dictionary<string, List<string>> others = new Dictionary<string, List<string>>(StringComparer.Ordinal);   // car -> "\"field\": value" this window does not show
        public bool Saved;

        public static string Dir(Paths p) { return Path.Combine(p.Mods, ModName); }

        public CarStatsForm(Paths p)
        {
            P = p;
            Text = T.Get("cs.title");
            ClientSize = new Size(920, 640);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("cs.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("cs.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(880, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;

            var labels = LoadLabels();
            Controls.Add(new Label { Text = T.Get("cs.car"), AutoSize = true, Location = new Point(x, y + 4) });
            car = new ComboBox { DropDownStyle = ComboBoxStyle.DropDown, Location = new Point(x + 170, y), Width = 300, BackColor = Look.Panel, ForeColor = Look.Text,
                                 FlatStyle = FlatStyle.Flat, AutoCompleteMode = AutoCompleteMode.SuggestAppend, AutoCompleteSource = AutoCompleteSource.ListItems,
                                 MaxDropDownItems = 20 };
            if (labels.Count > 0) car.Items.Add("*");   // every car (src\gt5_carstats.cpp)
            car.Items.AddRange(labels.ToArray());
            Controls.Add(car);
            y += 32;
            if (labels.Count == 0)
            {
                var nl = new Label { Text = T.Get("cs.nolist"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x + 170, y),
                                     MaximumSize = new Size(700, 0), AutoSize = true };
                Controls.Add(nl);
                y += nl.PreferredHeight + 6;
            }
            const int rows = 4;   // two columns of boxes: the first four fields, then the rest
            for (int i = 0; i < N; i++)
            {
                int bx = x + (i / rows) * 450, by = y + (i % rows) * 32;
                Controls.Add(new Label { Text = T.Get(Names[i]), AutoSize = true, Location = new Point(bx, by + 4) });
                boxes[i] = new TextBox { Location = new Point(bx + 170, by), Width = 120, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                         TabIndex = 10 + i };
                Controls.Add(boxes[i]);
            }
            y += rows * 32;
            var add = new FlatButton(T.Get("cs.add"), Look.Panel, Look.NavHot) { Location = new Point(x + 170, y + 2), Size = new Size(180, 32) };
            add.Click += delegate { AddCar(); };
            var del = new FlatButton(T.Get("cs.remove"), Look.Panel, Look.NavHot) { Location = new Point(x + 360, y + 2), Size = new Size(180, 32) };
            del.Click += delegate { RemoveCar(); };
            Controls.Add(add); Controls.Add(del);
            y += 44;
            list = new ListView { View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false,
                                  BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(880, 576 - y) };
            int[] widths = { 90, 90, 105, 115, 85, 125, 100 };
            list.Columns.Add(T.Get("cs.car"), 170);
            for (int i = 0; i < N; i++) list.Columns.Add(T.Get(Names[i]), widths[i]);
            list.SelectedIndexChanged += delegate { ShowSelected(); };
            Controls.Add(list);
            state = new Label { ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Location = new Point(x, 588), Size = new Size(600, 40),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            var save = new FlatButton(T.Get("cs.save"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(640, 592), Size = new Size(120, 34) };
            save.Click += delegate { Save(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(780, 592), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(save); Controls.Add(close);
            LoadMod();
            Fill();
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } };
        }

        List<string> LoadLabels()
        {
            var l = new List<string>();
            try
            {
                string f = Path.Combine(P.Mods, "car_labels.txt");
                if (File.Exists(f))
                    foreach (string line in File.ReadAllLines(f))
                        if (line.Trim() != "" && !line.StartsWith("#")) l.Add(line.Trim());
            }
            catch { }
            return l;
        }

        // The mod as saved: its "cars" part (values as the game reads them: a number, or "x1.5" / "+20" as text).
        void LoadMod()
        {
            try
            {
                string f = Path.Combine(Dir(P), "mod.json");
                if (!File.Exists(f)) return;
                var d = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(f));
                object o;
                var c = d != null && d.TryGetValue("cars", out o) ? o as Dictionary<string, object> : null;
                if (c == null) return;
                foreach (var kv in c)
                {
                    var f3 = kv.Value as Dictionary<string, object>;
                    if (f3 == null) continue;
                    var v = new string[N];
                    for (int i = 0; i < N; i++)
                        v[i] = f3.TryGetValue(Fields[i], out o) && o != null ? Convert.ToString(o, CultureInfo.InvariantCulture) : "";
                    cars[kv.Key] = v;
                    var rest = new List<string>();
                    foreach (var fv in f3)
                        if (Array.IndexOf(Fields, fv.Key) < 0 && fv.Value != null)
                            rest.Add(Quote(fv.Key) + ": " + (fv.Value is string ? Quote((string)fv.Value) : Convert.ToString(fv.Value, CultureInfo.InvariantCulture)));
                    if (rest.Count > 0) others[kv.Key] = rest;
                }
            }
            catch (Exception e) { state.Text = e.Message; }
        }

        void Fill()
        {
            list.BeginUpdate();
            list.Items.Clear();
            foreach (var kv in cars)
            {
                var cells = new string[N + 1];
                cells[0] = kv.Key;
                for (int i = 0; i < N; i++) cells[i + 1] = Show(kv.Value[i]);
                list.Items.Add(new ListViewItem(cells) { Tag = kv.Key });
            }
            list.EndUpdate();
        }

        static string Show(string v) { return v == "" ? "-" : v; }
        static string Quote(string v) { return "\"" + v.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\""; }

        void ShowSelected()
        {
            if (list.SelectedItems.Count == 0) return;
            string k = (string)list.SelectedItems[0].Tag;
            string[] v;
            if (!cars.TryGetValue(k, out v)) return;
            car.Text = k;
            for (int i = 0; i < N; i++) boxes[i].Text = v[i];
        }

        void AddCar()
        {
            string k = car.Text.Trim();
            if (k == "") { state.Text = T.Get("cs.pick"); return; }
            if (car.Items.Count > 0 && !car.Items.Contains(k)) { state.Text = string.Format(T.Get("cs.unknown"), k); return; }
            var v = new string[N];
            bool any = others.ContainsKey(k);
            for (int i = 0; i < N; i++)
            {
                v[i] = boxes[i].Text.Trim().Replace(',', '.');
                if (v[i] != "" && !Value.IsMatch(v[i])) { state.Text = string.Format(T.Get("cs.bad"), boxes[i].Text); return; }
                if (v[i].StartsWith("X") || v[i].StartsWith("*")) v[i] = "x" + v[i].Substring(1);
                if (v[i] != "") any = true;
            }
            if (!any) { state.Text = T.Get("cs.empty"); return; }
            cars[k] = v;
            Fill();
            state.Text = string.Format(T.Get("cs.added"), k);
        }

        void RemoveCar()
        {
            if (list.SelectedItems.Count == 0) { state.Text = T.Get("cs.pick"); return; }
            cars.Remove((string)list.SelectedItems[0].Tag);
            others.Remove((string)list.SelectedItems[0].Tag);
            Fill();
        }

        static string Num(string v)
        {
            // a plain number stays a number in mod.json; "x1.5" and "+20" are text
            double d;
            if (Regex.IsMatch(v, @"^\d+(\.\d+)?$") && double.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out d))
                return d.ToString(CultureInfo.InvariantCulture);
            return "\"" + v + "\"";
        }

        void Save()
        {
            try
            {
                var sb = new StringBuilder();
                sb.Append("{\n  \"name\": \"" + ModName + "\",\n");
                sb.Append("  \"description\": \"Car stats set in the launcher (Mods > Car stats).\",\n");
                sb.Append("  \"default\": true,\n");
                sb.Append("  \"cars\": {");
                bool first = true;
                foreach (var kv in cars)
                {
                    var parts = new List<string>();
                    for (int i = 0; i < N; i++) if (kv.Value[i] != "") parts.Add("\"" + Fields[i] + "\": " + Num(kv.Value[i]));
                    List<string> rest;
                    if (others.TryGetValue(kv.Key, out rest)) parts.AddRange(rest);
                    sb.Append(first ? "\n" : ",\n");
                    sb.Append("    " + Quote(kv.Key) + ": {" + string.Join(", ", parts) + "}");
                    first = false;
                }
                sb.Append(cars.Count > 0 ? "\n  }\n}\n" : "}\n}\n");
                Directory.CreateDirectory(Dir(P));
                File.WriteAllText(Path.Combine(Dir(P), "mod.json"), sb.ToString(), new UTF8Encoding(false));
                Saved = true;
                state.Text = T.Get(cars.Count > 0 ? "cs.saved" : "cs.saved.none");
            }
            catch (Exception e) { state.Text = e.Message; }
        }
    }

    // ---- Event changes (Mods page): the player's own events mod, GT5\mods\event-changes\mod.json -------------------
    // Three numbers for every event of the game at once (src\gt5_modevents.cpp: the "*" entry of a mod's "events"
    // part): prize money, experience, laps. Whatever else the mod's "events" part holds (other fields of "*" and
    // entries for single event files, written by hand) is kept as it is when the window saves.
    class EventChangesForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        public const string ModName = "event-changes";
        static readonly string[] Fields = { "prize", "experience", "laps" };
        static readonly string[] Names = { "ev.prize", "ev.exp", "ev.laps" };
        const int N = 3;
        static readonly Regex Value = new Regex(@"^\s*((x|X|\*)?\d+(\.\d+)?|[+-]\d+(\.\d+)?)\s*$");
        readonly Paths P;
        readonly TextBox[] boxes = new TextBox[N];
        readonly Label state;
        readonly List<string> rest = new List<string>();    // "*": the fields this window does not show, as "\"field\": value"
        readonly List<string> files = new List<string>();   // the entries for single event files, as "\"file\": {...}"
        public bool Saved;

        public static string Dir(Paths p) { return Path.Combine(p.Mods, ModName); }

        public EventChangesForm(Paths p)
        {
            P = p;
            Text = T.Get("ev.title");
            ClientSize = new Size(660, 360);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("ev.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("ev.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(620, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 14;
            for (int i = 0; i < N; i++)
            {
                Controls.Add(new Label { Text = T.Get(Names[i]), AutoSize = true, Location = new Point(x, y + 4) });
                boxes[i] = new TextBox { Location = new Point(x + 170, y), Width = 120, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                         TabIndex = 10 + i };
                Controls.Add(boxes[i]);
                y += 32;
            }
            state = new Label { ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Location = new Point(x, ClientSize.Height - 52), Size = new Size(350, 40),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            var save = new FlatButton(T.Get("cs.save"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(380, ClientSize.Height - 48), Size = new Size(120, 34) };
            save.Click += delegate { Save(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(520, ClientSize.Height - 48), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(save); Controls.Add(close);
            LoadMod();
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } };
        }

        static string Quote(string v) { return "\"" + v.Replace("\\", "\\\\").Replace("\"", "\\\"") + "\""; }
        static string Lit(object v) { return v is string ? Quote((string)v) : Convert.ToString(v, CultureInfo.InvariantCulture); }

        // The mod as saved: the "*" entry of its "events" part fills the boxes; the rest is kept for Save.
        void LoadMod()
        {
            try
            {
                string f = Path.Combine(Dir(P), "mod.json");
                if (!File.Exists(f)) return;
                var js = new JavaScriptSerializer();
                var d = js.Deserialize<Dictionary<string, object>>(File.ReadAllText(f));
                object o;
                var ev = d != null && d.TryGetValue("events", out o) ? o as Dictionary<string, object> : null;
                if (ev == null) return;
                foreach (var kv in ev)
                {
                    var fields = kv.Value as Dictionary<string, object>;
                    if (fields == null) continue;
                    if (kv.Key != "*") { files.Add(Quote(kv.Key) + ": " + js.Serialize(fields)); continue; }
                    foreach (var fv in fields)
                    {
                        if (fv.Value == null) continue;
                        int i = Array.IndexOf(Fields, fv.Key);
                        if (i >= 0) boxes[i].Text = Convert.ToString(fv.Value, CultureInfo.InvariantCulture);
                        else rest.Add(Quote(fv.Key) + ": " + Lit(fv.Value));
                    }
                }
            }
            catch (Exception e) { state.Text = e.Message; }
        }

        static string Num(string v)
        {
            // a plain number stays a number in mod.json; "x1.5" and "+2" are text
            double d;
            if (Regex.IsMatch(v, @"^\d+(\.\d+)?$") && double.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out d))
                return d.ToString(CultureInfo.InvariantCulture);
            return "\"" + v + "\"";
        }

        void Save()
        {
            try
            {
                var parts = new List<string>();
                for (int i = 0; i < N; i++)
                {
                    string v = boxes[i].Text.Trim().Replace(',', '.');
                    if (v == "") continue;
                    if (!Value.IsMatch(v)) { state.Text = string.Format(T.Get("cs.bad"), boxes[i].Text); return; }
                    if (v.StartsWith("X") || v.StartsWith("*")) v = "x" + v.Substring(1);
                    parts.Add("\"" + Fields[i] + "\": " + Num(v));
                }
                bool shown = parts.Count > 0;
                parts.AddRange(rest);
                var entries = new List<string>();
                if (parts.Count > 0) entries.Add("    \"*\": {" + string.Join(", ", parts) + "}");
                foreach (string e in files) entries.Add("    " + e);
                var sb = new StringBuilder();
                sb.Append("{\n  \"name\": \"" + ModName + "\",\n");
                sb.Append("  \"description\": \"Event changes set in the launcher (Mods > Events).\",\n");
                sb.Append("  \"default\": true,\n");
                sb.Append("  \"events\": {" + (entries.Count > 0 ? "\n" + string.Join(",\n", entries) + "\n  " : "") + "}\n}\n");
                Directory.CreateDirectory(Dir(P));
                File.WriteAllText(Path.Combine(Dir(P), "mod.json"), sb.ToString(), new UTF8Encoding(false));
                Saved = true;
                state.Text = T.Get(shown ? "cs.saved" : "ev.saved.none");
            }
            catch (Exception e) { state.Text = e.Message; }
        }
    }

    // ---- Credits and levels (Mods page, under Save backups): GT5\scripts\save_edit.py -------------------------
    // "show --json" fills the three boxes; "set --credits N --aspec-level N --bspec-level N --json" backs the whole
    // save up (save_backup.py) and writes the numbers that differ. Only with the game closed.
    class SaveEditForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly string[] Keys = { "credits", "aspec_level", "bspec_level" };
        static readonly string[] Args = { "--credits", "--aspec-level", "--bspec-level" };
        static readonly string[] Names = { "se.credits", "se.aspec", "se.bspec" };
        static readonly int[] Limit = { 20000000, 40, 40 };
        const int N = 3;
        readonly Paths P;
        readonly Func<bool> gameRunning;
        readonly TextBox[] boxes = new TextBox[N];
        readonly Label state;
        readonly FlatButton save;
        bool busy;

        public SaveEditForm(Paths p, Func<bool> running)
        {
            P = p; gameRunning = running;
            Text = T.Get("se.title");
            ClientSize = new Size(660, 340);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("se.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("se.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(620, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 14;
            for (int i = 0; i < N; i++)
            {
                Controls.Add(new Label { Text = T.Get(Names[i]), AutoSize = true, Location = new Point(x, y + 4) });
                boxes[i] = new TextBox { Location = new Point(x + 170, y), Width = 120, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                         TabIndex = 10 + i, Enabled = false };
                Controls.Add(boxes[i]);
                y += 32;
            }
            state = new Label { ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Location = new Point(x, ClientSize.Height - 52), Size = new Size(350, 40),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            save = new FlatButton(T.Get("cs.save"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(380, ClientSize.Height - 48), Size = new Size(120, 34), Enabled = false };
            save.Click += delegate { Save(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(520, ClientSize.Height - 48), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(save); Controls.Add(close);
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } ReadSave(); };
        }

        string Why(Dictionary<string, object> r, string o, string e)
        {
            string why = ModTools.Str(r, "why");
            if (why == "nosave") return T.Get("save.nosave");
            if (why == "game") return T.Get("fail.game");
            if (why == "layout" || why == "many") return T.Get("se.layout");
            return string.Format(T.Get("se.fail"), r != null ? ModTools.Str(r, "text") : ModTools.LastLine(o, e));
        }

        void Fill(Dictionary<string, object> r)
        {
            for (int i = 0; i < N; i++) { boxes[i].Text = ModTools.Str(r, Keys[i]); boxes[i].Enabled = true; }
            save.Enabled = true;
        }

        void ReadSave()
        {
            state.Text = T.Get("se.wait");
            ModTools.Run(this, P, new List<string> { ModTools.SaveEditTool(P), "show", "--json" }, delegate (int code, string o, string e)
            {
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok")) { state.Text = Why(r, o, e); return; }
                Fill(r);
                state.Text = "";
            });
        }

        void Save()
        {
            if (busy) return;
            if (gameRunning != null && gameRunning()) { state.Text = T.Get("fail.game"); return; }
            var a = new List<string> { ModTools.SaveEditTool(P), "set", "--json" };
            for (int i = 0; i < N; i++)
            {
                string v = boxes[i].Text.Trim().Replace(",", "").Replace(".", "").Replace(" ", "");
                long n;
                if (!long.TryParse(v, NumberStyles.None, CultureInfo.InvariantCulture, out n) || n > Limit[i])
                {
                    state.Text = string.Format(T.Get("se.bad"), boxes[i].Text, Limit[i].ToString("N0", CultureInfo.InvariantCulture));
                    return;
                }
                a.Add(Args[i]); a.Add(n.ToString(CultureInfo.InvariantCulture));
            }
            busy = true;
            state.Text = T.Get("se.saving");
            ModTools.Run(this, P, a, delegate (int code, string o, string e)
            {
                busy = false;
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok")) { state.Text = Why(r, o, e); return; }
                Fill(r);
                string zip = ModTools.Str(r, "backup");
                state.Text = zip == "" ? T.Get("se.same") : string.Format(T.Get("se.saved"), zip);
            });
        }
    }

    // ---- Profile pictures (Mods page, under Save backups): Keroppi's way of doing it by hand, 7 Dec 2026 -------------
    // The game keeps each profile picture as two JPEGs in hdd0\game\<title ID>\USRDIR\photo: photoNNNN.jpg (320x320) and
    // photoNNNN_t.jpg, its thumbnail. A picture of the player's own is cut to its middle square, scaled to each file's
    // own size and saved over both. The game's two files are kept once, in GT5\photo-backup\<title ID>, for "Put the
    // game's back". The game may be running: it reads the files again when GT Mode is entered.
    class ProfilePicsForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly Regex Thumb = new Regex(@"^(.+)_t\.jpg$", RegexOptions.IgnoreCase);
        readonly string dir, keep;
        readonly ListView list;
        readonly ImageList pics;
        readonly Label state;

        public ProfilePicsForm(Paths p)
        {
            string usr;
            string title = TracksForm.GameId(p, out usr);
            dir = usr == null ? null : Path.Combine(usr, "photo");
            keep = Path.Combine(p.Gt5, "photo-backup", title != "" ? title : "game");
            Text = T.Get("pp.title");
            ClientSize = new Size(760, 600);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("pp.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("pp.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(720, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;
            pics = new ImageList { ImageSize = new Size(96, 96), ColorDepth = ColorDepth.Depth32Bit };
            list = new ListView { View = View.LargeIcon, HideSelection = false, MultiSelect = false, LargeImageList = pics,
                                  BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(720, 490 - y) };
            list.DoubleClick += delegate { Use(); };
            Controls.Add(list);
            state = new Label { ForeColor = Look.Text, Font = Look.F(9.5f, FontStyle.Regular), AutoSize = false, Location = new Point(x, 498), Size = new Size(720, 44),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            var use = new FlatButton(T.Get("pp.use"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(x, 552), Size = new Size(220, 34) };
            use.Click += delegate { Use(); };
            var back = new FlatButton(T.Get("pp.back"), Look.Panel, Look.NavHot) { Location = new Point(x + 230, 552), Size = new Size(190, 34) };
            back.Click += delegate { PutBack(); };
            var folder = new FlatButton(T.Get("trk.folder"), Look.Panel, Look.NavHot) { Location = new Point(x + 430, 552), Size = new Size(160, 34) };
            folder.Click += delegate
            {
                if (dir == null || !Directory.Exists(dir)) return;
                try { Process.Start("explorer.exe", "\"" + dir + "\""); } catch { }
            };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(620, 552), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(use); Controls.Add(back); Controls.Add(folder); Controls.Add(close);
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } Fill(null); };
        }

        // A picture read whole, so its file stays free; null when it can't be read.
        internal static Bitmap ReadPicture(string path)
        {
            try
            {
                using (var ms = new MemoryStream(File.ReadAllBytes(path)))
                using (var im = Image.FromStream(ms))
                    return new Bitmap(im);
            }
            catch { return null; }
        }

        // The middle square of src, scaled to w x h (a see-through picture on black, as the game's own are).
        internal static Bitmap Fit(Image src, int w, int h)
        {
            int side = Math.Min(src.Width, src.Height);
            var b = new Bitmap(w, h, System.Drawing.Imaging.PixelFormat.Format24bppRgb);
            using (var g = Graphics.FromImage(b))
            using (var ia = new System.Drawing.Imaging.ImageAttributes())
            {
                g.Clear(Color.Black);
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.PixelOffsetMode = PixelOffsetMode.HighQuality;
                g.CompositingQuality = CompositingQuality.HighQuality;
                ia.SetWrapMode(WrapMode.TileFlipXY);   // no dark rim along the edges
                g.DrawImage(src, new Rectangle(0, 0, w, h), (src.Width - side) / 2, (src.Height - side) / 2, side, side, GraphicsUnit.Pixel, ia);
            }
            return b;
        }

        // b as a JPEG over path: written in `scratch` first, then copied over it.
        static void SaveJpeg(Bitmap b, string path, string scratch)
        {
            System.Drawing.Imaging.ImageCodecInfo jpg = null;
            foreach (var c in System.Drawing.Imaging.ImageCodecInfo.GetImageEncoders()) if (c.MimeType == "image/jpeg") jpg = c;
            string tmp = Path.Combine(scratch, "new_" + Path.GetFileName(path));
            using (var ps = new System.Drawing.Imaging.EncoderParameters(1))
            {
                ps.Param[0] = new System.Drawing.Imaging.EncoderParameter(System.Drawing.Imaging.Encoder.Quality, 95L);
                b.Save(tmp, jpg, ps);
            }
            File.Copy(tmp, path, true);
            File.Delete(tmp);
        }

        // The picture in `file` in place of profile picture n (in photo folder dir); the game's two files are copied to
        // keep the first time. null when done, else why not.
        internal static string Replace(string dir, string keep, string n, string file)
        {
            using (var src = ReadPicture(file))
            {
                if (src == null) return string.Format(T.Get("pp.badfile"), Path.GetFileName(file));
                Directory.CreateDirectory(keep);
                foreach (string f in new[] { n + ".jpg", n + "_t.jpg" })
                {
                    string at = Path.Combine(dir, f), kept = Path.Combine(keep, f);
                    Size s = new Size(320, 320);
                    using (var old = ReadPicture(at)) if (old != null) s = old.Size;
                    if (!File.Exists(kept)) File.Copy(at, kept);
                    using (var b = Fit(src, s.Width, s.Height)) SaveJpeg(b, at, keep);
                }
            }
            return null;
        }

        // The game's own two files back over profile picture n; false when none were kept.
        internal static bool Restore(string dir, string keep, string n)
        {
            bool any = false;
            foreach (string f in new[] { n + ".jpg", n + "_t.jpg" })
            {
                string kept = Path.Combine(keep, f);
                if (!File.Exists(kept)) continue;
                File.Copy(kept, Path.Combine(dir, f), true);
                File.Delete(kept);
                any = true;
            }
            return any;
        }

        // The profile pictures: every photoNNNN_t.jpg with its photoNNNN.jpg beside it, that one square.
        internal static List<string> Names(string dir)
        {
            var names = new List<string>();
            try
            {
                if (dir != null && Directory.Exists(dir))
                    foreach (string t in Directory.GetFiles(dir, "*_t.jpg"))
                    {
                        var m = Thumb.Match(Path.GetFileName(t));
                        if (m.Success && File.Exists(Path.Combine(dir, m.Groups[1].Value + ".jpg"))) names.Add(m.Groups[1].Value);
                    }
            }
            catch { }
            names.Sort(StringComparer.OrdinalIgnoreCase);
            return names;
        }

        void Fill(string select)
        {
            list.BeginUpdate();
            list.Items.Clear();
            pics.Images.Clear();
            foreach (string n in Names(dir))
            {
                using (var big = ReadPicture(Path.Combine(dir, n + ".jpg")))
                {
                    if (big == null || big.Width != big.Height || big.Width > 1024) continue;
                    pics.Images.Add(n, Fit(big, 96, 96));
                }
                bool mine = File.Exists(Path.Combine(keep, n + ".jpg"));
                var it = new ListViewItem(mine ? string.Format(T.Get("pp.yours"), n) : n, n) { Tag = n };
                list.Items.Add(it);
                if (n == select) it.Selected = true;
            }
            list.EndUpdate();
            if (dir == null) state.Text = T.Get("pp.nogame");
            else if (list.Items.Count == 0) state.Text = T.Get("pp.none");
        }

        string Chosen()
        {
            if (list.SelectedItems.Count == 0) { state.Text = T.Get("pp.pick"); return null; }
            return (string)list.SelectedItems[0].Tag;
        }

        void Use()
        {
            string n = Chosen();
            if (n == null) return;
            string file;
            using (var dlg = new OpenFileDialog { Filter = T.Get("pp.files") + "|*.jpg;*.jpeg;*.png;*.bmp;*.gif;*.tif;*.tiff|*.*|*.*" })
            {
                if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
                file = dlg.FileName;
            }
            try
            {
                string why = Replace(dir, keep, n, file);
                Fill(n);
                state.Text = why ?? T.Get("pp.done");
            }
            catch (Exception e) { state.Text = string.Format(T.Get("pp.fail"), e.Message); }
        }

        void PutBack()
        {
            string n = Chosen();
            if (n == null) return;
            try
            {
                bool any = Restore(dir, keep, n);
                Fill(n);
                state.Text = T.Get(any ? "pp.undone" : "pp.nokept");
            }
            catch (Exception e) { state.Text = string.Format(T.Get("pp.fail"), e.Message); }
        }
    }

    // ---- Course Maker tracks (Mods page): the player's saved tracks, through GT5\scripts\course_tracks.py ---------
    // A track is hdd0\game\<title ID>\USRDIR\course\courseNNNN.pwy with its pictures in course\L and course\M, and the
    // game lists it only when its own list (system.db, table t_course_files) has a row for it. The script does the
    // work, through the install's Python (ModTools.Run): "list <hdd0\game>" (JSON: slot, title, author, length,
    // corners, file, thumbnails, in-list), "export <slot> <zip>", and "import <zip>" (it checks the zip, takes the
    // next free slot and adds the row, with a copy of system.db kept first). Import is a test feature.
    class TracksForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly Regex TitleRx = new Regex(@"^[A-Z]{4}\d{5}$");
        readonly Paths P;
        readonly Func<bool> gameRunning;
        readonly string title, usr;
        readonly ListView list;
        readonly ImageList pics;
        readonly Label state, empty;
        readonly List<Control> acts = new List<Control>();
        int pending;             // script runs not answered yet (the buttons wait)
        int writing;             // of those, the ones changing the save: the window stays open until they are done
        public int Imported;     // tracks added (the Mods page says so afterwards)
        public bool Ready { get { return pending == 0; } }
        public string Said { get { return state.Text; } }
        public string CourseDir { get { return usr == null ? null : Path.Combine(usr, "course"); } }
        public string Script { get { return Path.Combine(P.Gt5, "scripts", "course_tracks.py"); } }
        string Games { get { return Path.Combine(P.Gt5, "hdd0", "game"); } }

        public TracksForm(Paths p, Func<bool> running)
        {
            P = p; gameRunning = running;
            title = GameId(p, out usr);
            Text = T.Get("trk.title");
            ClientSize = new Size(760, 600);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("trk.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("trk.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(720, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;
            pics = new ImageList { ImageSize = new Size(128, 72), ColorDepth = ColorDepth.Depth32Bit };
            list = new ListView { View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false, SmallImageList = pics,
                                  BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(720, 440 - y) };
            list.Columns.Add(T.Get("trk.col.track"), 270); list.Columns.Add(T.Get("trk.col.author"), 140); list.Columns.Add(T.Get("trk.col.length"), 100);
            list.Columns.Add(T.Get("trk.col.corners"), 80); list.Columns.Add(T.Get("trk.col.inlist"), 110);
            // "No tracks yet" sits inside the list, over its empty space.
            empty = new Label { ForeColor = Look.Dim, AutoSize = false, Size = new Size(680, 44), Location = new Point(14, 40), BackColor = Look.Panel, Visible = false };
            list.Controls.Add(empty);
            Controls.Add(list);
            var test = new Label { Text = T.Get("trk.test"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, 450),
                                   MaximumSize = new Size(720, 0), AutoSize = true };
            Controls.Add(test);
            state = new Label { ForeColor = Look.Text, Font = Look.F(9.5f, FontStyle.Regular), AutoSize = false, Location = new Point(x, 496), Size = new Size(720, 44),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            var export = new FlatButton(T.Get("trk.export"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(x, 552), Size = new Size(160, 34) };
            export.Click += delegate { Export(); };
            var import = new FlatButton(T.Get("trk.import"), Look.Panel, Look.NavHot) { Location = new Point(x + 170, 552), Size = new Size(200, 34) };
            import.Click += delegate { Import(); };
            var folder = new FlatButton(T.Get("trk.folder"), Look.Panel, Look.NavHot) { Location = new Point(x + 380, 552), Size = new Size(190, 34) };
            folder.Click += delegate { OpenFolder(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(620, 552), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(export); Controls.Add(import); Controls.Add(folder); Controls.Add(close);
            acts.Add(export); acts.Add(import);
            // The list comes from the script, answered on this window's thread: so only once the window is there.
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } Fill(); };
            // An import still running finishes first: closed now, the window could be opened again (or GT5 Course Maker
            // started) while the script is writing the save.
            FormClosing += delegate (object s, FormClosingEventArgs e)
            {
                if (writing > 0 && e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; state.Text = T.Get("trk.busy"); }
            };
        }

        // TITLE_ID from a PARAM.SFO, "" when it can't be read.
        static string SfoTitle(string path)
        {
            try
            {
                byte[] b = File.ReadAllBytes(path);
                if (b.Length < 20 || b[1] != (byte)'P' || b[2] != (byte)'S' || b[3] != (byte)'F') return "";
                int keyT = BitConverter.ToInt32(b, 8), dataT = BitConverter.ToInt32(b, 12), n = BitConverter.ToInt32(b, 16);
                for (int i = 0; i < n && 20 + i * 16 + 16 <= b.Length; i++)
                {
                    int e = 20 + i * 16, ko = BitConverter.ToUInt16(b, e), len = BitConverter.ToInt32(b, e + 4), off = BitConverter.ToInt32(b, e + 12);
                    int k0 = keyT + ko, k1 = k0;
                    while (k1 < b.Length && b[k1] != 0) k1++;
                    if (Encoding.ASCII.GetString(b, k0, k1 - k0) != "TITLE_ID" || dataT + off + len > b.Length) continue;
                    return Encoding.ASCII.GetString(b, dataT + off, len).TrimEnd('\0').Trim();
                }
            }
            catch { }
            return "";
        }

        // The game's ID (its disc's PARAM.SFO, else the game folder in hdd0\game) and its data folder (null when it isn't there).
        public static string GameId(Paths p, out string usr)
        {
            usr = null;
            string id = SfoTitle(Path.Combine(p.Gt5, "vfs", "PS3_GAME", "PARAM.SFO"));
            string games = Path.Combine(p.Gt5, "hdd0", "game");
            try
            {
                if (!TitleRx.IsMatch(id) && Directory.Exists(games))
                    foreach (string g in Directory.GetDirectories(games))
                        if (TitleRx.IsMatch(Path.GetFileName(g)) && Directory.Exists(Path.Combine(g, "USRDIR"))) { id = Path.GetFileName(g); break; }
                if (TitleRx.IsMatch(id) && Directory.Exists(Path.Combine(games, id, "USRDIR"))) usr = Path.Combine(games, id, "USRDIR");
            }
            catch { }
            return TitleRx.IsMatch(id) ? id : "";
        }

        // The tool is there (it comes with the install, as does its Python); else says so.
        bool Tool()
        {
            if (File.Exists(Script) && File.Exists(ModTools.Py(P))) return true;
            state.Text = T.Get("trk.noscript");
            return false;
        }

        // course_tracks.py with these arguments; done gets (exit code, output, errors) on this window's thread.
        void Run(List<string> args, Action<int, string, string> done)
        {
            pending++;
            bool writes = args.Count > 0 && args[0] == "import";
            if (writes) writing++;
            foreach (var c in acts) c.Enabled = false;
            // This install's saves, and this game's folder when there are several (--save/--title-id go before the command).
            var a = new List<string> { Script, "--save", Games };
            if (title != "") { a.Add("--title-id"); a.Add(title); }
            a.AddRange(args);
            ModTools.Run(this, P, a, delegate (int code, string o, string e)
            {
                pending--;
                if (writes) writing--;
                if (pending == 0) foreach (var c in acts) c.Enabled = true;
                if (!IsDisposed) done(code, o, e);
            });
        }

        public void Fill()
        {
            if (usr == null) { Put(new List<Dictionary<string, object>>()); return; }
            if (!Tool()) { Put(new List<Dictionary<string, object>>()); return; }
            state.Text = T.Get("trk.working");
            Run(new List<string> { "list" }, delegate (int code, string o, string e)
            {
                var rows = code == 0 ? Rows(o) : null;
                if (rows == null) state.Text = string.Format(T.Get("trk.fail"), Why(e, o));
                else if (state.Text == T.Get("trk.working")) state.Text = "";   // an import's sentence stays
                Put(rows ?? new List<Dictionary<string, object>>());
            });
        }

        // The script's reason (its last line, without its "course_tracks: " name).
        static string Why(string e, string o)
        {
            string s = ModTools.LastLine(e, o);
            return s.StartsWith("course_tracks: ", StringComparison.Ordinal) ? s.Substring(15) : s;
        }

        // The script's list: [ {...}, ... ] or { "tracks": [ ... ] }; null when it isn't such JSON.
        static List<Dictionary<string, object>> Rows(string json)
        {
            try
            {
                object d = new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.DeserializeObject(json);
                var arr = d as object[];
                var top = d as Dictionary<string, object>;
                if (arr == null && top != null)
                    foreach (string k in new[] { "tracks", "courses" }) if (top.ContainsKey(k) && top[k] is object[]) { arr = (object[])top[k]; break; }
                if (arr == null) return null;
                var l = new List<Dictionary<string, object>>();
                foreach (object o in arr) { var r = o as Dictionary<string, object>; if (r != null) l.Add(r); }
                return l;
            }
            catch { return null; }
        }

        static string Field(Dictionary<string, object> r, params string[] keys)
        {
            foreach (string k in keys) { string v = ModTools.Str(r, k); if (v != "") return v; }
            return "";
        }
        // "course0003" from 3 or "course0003" (for the pictures' names).
        static string SlotName(string slot)
        {
            var m = Regex.Match(slot ?? "", @"(\d+)$");
            int n;
            return m.Success && int.TryParse(m.Groups[1].Value, out n) ? "course" + n.ToString("D4", CultureInfo.InvariantCulture) : (slot ?? "");
        }
        // Whether the game's own list has it; null when the script doesn't say.
        static bool? InList(Dictionary<string, object> r)
        {
            foreach (string k in new[] { "in_list", "in-list", "inList", "listed" })
            {
                object o;
                if (r.TryGetValue(k, out o) && o is bool) return (bool)o;
            }
            return null;
        }
        // The length in km (the game keeps metres).
        static string Km(Dictionary<string, object> r)
        {
            object o;
            if (!r.TryGetValue("length", out o) || o == null) return "";
            if (o is string) return (string)o;
            double m;
            try { m = Convert.ToDouble(o, CultureInfo.InvariantCulture); } catch { return ""; }
            if (m <= 0) return "";
            return (m >= 100 ? m / 1000.0 : m).ToString("0.00", CultureInfo.CurrentCulture) + " km";
        }

        void Put(List<Dictionary<string, object>> rows)
        {
            list.BeginUpdate();
            list.Items.Clear();
            pics.Images.Clear();
            foreach (var r in rows)
            {
                string slot = Field(r, "slot"), name = SlotName(slot);
                if (slot == "") continue;
                pics.Images.Add(name, Thumb(r, name));
                string t = Field(r, "title");
                var it = new ListViewItem(t != "" ? t : name, name) { Tag = slot };
                it.SubItems.Add(Field(r, "author"));
                it.SubItems.Add(Km(r));
                it.SubItems.Add(Field(r, "corners", "corner"));
                bool? inl = InList(r);
                it.SubItems.Add(inl == null ? "" : T.Get(inl.Value ? "trk.listed" : "trk.notlisted"));
                list.Items.Add(it);
            }
            list.EndUpdate();
            empty.Text = T.Get(usr == null ? "trk.nodata" : "trk.none");
            empty.Visible = list.Items.Count == 0;
            if (list.Items.Count > 0) list.Items[list.Items.Count - 1].Selected = true;
        }

        // A picture path from the script: a full path, one in the game's terms (/APP_DATA_RAW/course/M/...), or one
        // under the game's data folder.
        string Local(string f)
        {
            if (string.IsNullOrEmpty(f)) return null;
            try
            {
                if (f.StartsWith("/APP_DATA", StringComparison.Ordinal))
                {
                    int i = f.IndexOf('/', 1);
                    return usr == null || i < 0 ? null : Path.Combine(usr, f.Substring(i + 1).Replace('/', '\\'));
                }
                if (Path.IsPathRooted(f)) return f;
                foreach (string b in new[] { usr, CourseDir, Games, P.Gt5 })
                    if (b != null && File.Exists(Path.Combine(b, f))) return Path.Combine(b, f);
            }
            catch { }
            return null;
        }

        // The track's smaller picture (the script's thumbnails, else course\M or course\L by its slot), fitted into
        // the list's 128 x 72.
        Image Thumb(Dictionary<string, object> r, string name)
        {
            var tries = new List<string>();
            object t;
            if (r.TryGetValue("thumbnails", out t) || r.TryGetValue("thumbnail", out t))
            {
                if (t is string) tries.Add((string)t);
                var arr = t as object[];
                if (arr != null) foreach (object o in arr) tries.Add(Convert.ToString(o, CultureInfo.InvariantCulture));
                var d = t as Dictionary<string, object>;
                if (d != null) foreach (string k in new[] { "M", "m", "L", "l" }) if (d.ContainsKey(k)) tries.Add(ModTools.Str(d, k));
            }
            if (CourseDir != null) { tries.Add(Path.Combine(CourseDir, "M", name + ".png")); tries.Add(Path.Combine(CourseDir, "L", name + ".png")); }
            var bmp = new Bitmap(128, 72);
            using (var g = Graphics.FromImage(bmp))
            {
                g.Clear(Look.Bg);
                foreach (string want in tries)
                {
                    string f = Local(want);
                    if (f == null || !File.Exists(f)) continue;
                    try
                    {
                        using (var ms = new MemoryStream(File.ReadAllBytes(f)))
                        using (var img = Image.FromStream(ms))
                        {
                            g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                            float s = Math.Min(128f / img.Width, 72f / img.Height);
                            int w = Math.Max(1, (int)(img.Width * s)), h = Math.Max(1, (int)(img.Height * s));
                            g.DrawImage(img, (128 - w) / 2, (72 - h) / 2, w, h);
                        }
                        break;
                    }
                    catch { }
                }
            }
            return bmp;
        }

        void Export()
        {
            if (list.SelectedItems.Count == 0) { state.Text = T.Get("trk.pick"); return; }
            if (!Tool()) return;
            var it = list.SelectedItems[0];
            string slot = (string)it.Tag, safe = Regex.Replace(it.Text, "[\\\\/:*?\"<>|]", "").Trim();
            var dlg = new SaveFileDialog { Filter = "Track (*.zip)|*.zip", FileName = "GT5 track " + (safe != "" ? safe : SlotName(slot)) + ".zip",
                                           Title = T.Get("trk.export"), OverwritePrompt = true };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            ExportTo(slot, dlg.FileName, null);
        }

        // done (tests): the sentence the window shows.
        public void ExportTo(string slot, string zip, Action<string> done)
        {
            state.Text = T.Get("trk.working");
            Run(new List<string> { "export", slot, zip }, delegate (int code, string o, string e)
            {
                state.Text = code == 0 ? string.Format(T.Get("trk.exported"), Path.GetFileName(zip)) : string.Format(T.Get("trk.fail"), Why(e, o));
                if (done != null) done(state.Text);
            });
        }

        void Import()
        {
            if (gameRunning != null && gameRunning()) { state.Text = T.Get("trk.game"); return; }
            if (!Tool()) return;
            var dlg = new OpenFileDialog { Filter = "Track (*.zip)|*.zip", Title = T.Get("trk.import") };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            ImportFrom(dlg.FileName, null);
        }

        // The script checks the zip and refuses anything that isn't a track; the game must be closed (it keeps its
        // list while it runs). done (tests): the sentence the window shows.
        public void ImportFrom(string zip, Action<string> done)
        {
            string no = usr == null ? T.Get("trk.nodata") : gameRunning != null && gameRunning() ? T.Get("trk.game") : null;
            if (no != null) { state.Text = no; if (done != null) done(no); return; }
            state.Text = T.Get("trk.working");
            Run(new List<string> { "import", zip }, delegate (int code, string o, string e)
            {
                if (code == 0) Imported++;
                state.Text = code == 0 ? T.Get("trk.imported") : string.Format(T.Get("trk.fail"), Why(e, o));
                if (done != null) done(state.Text);
                if (code == 0) { string said = state.Text; Fill(); state.Text = said; }
            });
        }

        void OpenFolder()
        {
            string d = CourseDir != null && Directory.Exists(CourseDir) ? CourseDir : usr;
            if (d == null) { state.Text = T.Get("trk.nodata"); return; }
            try { Process.Start("explorer.exe", "\"" + d + "\""); } catch (Exception e) { state.Text = e.Message; }
        }
    }

    // ---- Ghost laps (Mods page, when "Ghost sharing" is ticked): GT5\scripts\ghosts.py ---------------------------------
    // A ghost is a one-lap replay Time Trial saved (USRDIR\replay\replayNNNN.dat) with its row in the game's replay list
    // (system.db, t_replay_files, onelap = 1). The script does the work through the install's Python: "list" (JSON),
    // "upload <slot>" (sends the lap to the ghost code service, answers {code, expires, course, car, time}),
    // "download <code>" (fetches and adds it, with a copy of system.db kept first), "export <slot> <file>" and
    // "import <file>" for .gt5ghost files. Time Trial > Load Ghost Replay then offers an added ghost on its course.
    class GhostsForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly Regex CodeRx = new Regex("^[A-Za-z]{6}$"), CodeInText = new Regex(@"\b[A-Za-z]{6}\b");
        // The code where the shared line puts it: after "code" in the launcher's line (any of its languages) or the
        // ghost service's "Code ABCDEF".
        static readonly Regex CodeAfterWord = new Regex(@"(?:\bcode|\bc[oó]digo|\bcodice|代码)(?:\s*[:：]\s*|\s+)([A-Za-z]{6})(?![A-Za-z])", RegexOptions.IgnoreCase);
        readonly Paths P;
        readonly Func<bool> gameRunning;
        readonly string title, usr;
        readonly ListView list;
        readonly Label state, empty;
        readonly TextBox codeBox, addBox;
        readonly FlatButton copy;
        readonly List<Control> acts = new List<Control>();
        string line = "";
        int pending;             // script runs not answered yet (the buttons wait)
        int writing;             // of those, the ones changing the save: the window stays open until they are done
        public int Added;        // ghosts added while the window was open
        public bool Ready { get { return pending == 0; } }
        public string Said { get { return state.Text; } }
        public string Code { get { return codeBox.Text; } }
        public string Line { get { return line; } }
        public int Count { get { return list.Items.Count; } }
        public string Script { get { return Path.Combine(P.Gt5, "scripts", "ghosts.py"); } }
        string Games { get { return Path.Combine(P.Gt5, "hdd0", "game"); } }

        public GhostsForm(Paths p, Func<bool> running)
        {
            P = p; gameRunning = running;
            title = TracksForm.GameId(p, out usr);
            Text = T.Get("gh.title");
            ClientSize = new Size(760, 616);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("gh.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            var intro = new Label { Text = T.Get("gh.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(720, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;
            list = new ListView { View = View.Details, FullRowSelect = true, HideSelection = false, MultiSelect = false,
                                  BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                  Location = new Point(x, y), Size = new Size(720, 392 - y) };
            list.Columns.Add(T.Get("gh.col.course"), 235); list.Columns.Add(T.Get("gh.col.car"), 195);
            list.Columns.Add(T.Get("gh.col.time"), 140); list.Columns.Add(T.Get("gh.col.date"), 140);
            empty = new Label { ForeColor = Look.Dim, AutoSize = false, Size = new Size(680, 66), Location = new Point(14, 40), BackColor = Look.Panel, Visible = false };
            list.Controls.Add(empty);
            Controls.Add(list);

            // Share: the code, and the line to paste in Discord.
            var share = new FlatButton(T.Get("gh.share"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(x, 404), Size = new Size(200, 34) };
            share.Click += delegate { Share(); };
            codeBox = new TextBox { ReadOnly = true, BorderStyle = BorderStyle.None, BackColor = Look.Bg, ForeColor = Look.Text, Font = Look.F(16f, FontStyle.Bold),
                                    Location = new Point(x + 216, 407), Size = new Size(120, 30), TabStop = false };
            copy = new FlatButton(T.Get("gh.copy"), Look.Panel, Look.NavHot) { Location = new Point(x + 346, 404), Size = new Size(230, 34), Enabled = false };
            copy.Click += delegate { Copy(); };
            Controls.Add(share); Controls.Add(codeBox); Controls.Add(copy);

            // Add a ghost: someone else's code.
            var addLabel = new Label { Text = T.Get("gh.add.label"), AutoSize = true, Location = new Point(x, 460) };
            Controls.Add(addLabel);
            int ax = x + Math.Max(200, addLabel.PreferredWidth + 10);
            // A whole pasted Discord message fits (2000 characters): CodeOf finds the code in it.
            addBox = new TextBox { Location = new Point(ax, 456), Size = new Size(120, 28), CharacterCasing = CharacterCasing.Upper, MaxLength = 2000,
                                   BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle, Font = Look.F(12f, FontStyle.Bold) };
            addBox.KeyDown += delegate (object s, KeyEventArgs e) { if (e.KeyCode == Keys.Enter) { e.SuppressKeyPress = true; AddCode(addBox.Text, null); } };
            var add = new FlatButton(T.Get("gh.add"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(ax + 130, 452), Size = new Size(170, 34) };
            add.Click += delegate { AddCode(addBox.Text, null); };
            Controls.Add(addBox); Controls.Add(add);

            state = new Label { ForeColor = Look.Text, Font = Look.F(9.5f, FontStyle.Regular), AutoSize = false, Location = new Point(x, 500), Size = new Size(720, 54),
                                TextAlign = ContentAlignment.MiddleLeft };
            Controls.Add(state);
            var save = new FlatButton(T.Get("gh.export"), Look.Panel, Look.NavHot) { Location = new Point(x, 568), Size = new Size(180, 34) };
            save.Click += delegate { Export(); };
            var load = new FlatButton(T.Get("gh.import"), Look.Panel, Look.NavHot) { Location = new Point(x + 190, 568), Size = new Size(190, 34) };
            load.Click += delegate { Import(); };
            var remove = new FlatButton(T.Get("gh.remove"), Look.Panel, Look.NavHot) { Location = new Point(x + 390, 568), Size = new Size(180, 34) };
            remove.Click += delegate { Remove(); };
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(620, 568), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(save); Controls.Add(load); Controls.Add(remove); Controls.Add(close);
            acts.Add(share); acts.Add(add); acts.Add(save); acts.Add(load); acts.Add(remove);
            // The list comes from the script, answered on this window's thread: so only once the window is there.
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } Fill(); };
            // Adding or removing a ghost finishes first (see TracksForm).
            FormClosing += delegate (object s, FormClosingEventArgs e)
            {
                if (writing > 0 && e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; state.Text = T.Get("trk.busy"); }
            };
        }

        bool Tool()
        {
            if (File.Exists(Script) && File.Exists(ModTools.Py(P))) return true;
            state.Text = T.Get("gh.noscript");
            return false;
        }

        // ghosts.py with these arguments; done gets (exit code, output, errors) on this window's thread.
        void Run(List<string> args, Action<int, string, string> done)
        {
            pending++;
            bool writes = args.Count > 0 && (args[0] == "import" || args[0] == "download" || args[0] == "remove");
            if (writes) writing++;
            foreach (var c in acts) c.Enabled = false;
            var a = new List<string> { Script, "--save", Games };
            if (title != "") { a.Add("--title-id"); a.Add(title); }
            a.AddRange(args);
            ModTools.Run(this, P, a, delegate (int code, string o, string e)
            {
                pending--;
                if (writes) writing--;
                if (pending == 0) foreach (var c in acts) c.Enabled = true;
                if (!IsDisposed) done(code, o, e);
            });
        }

        static string Why(string e, string o)
        {
            string s = ModTools.LastLine(e, o);
            return s.StartsWith("ghosts: ", StringComparison.Ordinal) ? s.Substring(8) : s;
        }

        static Dictionary<string, object> Json(string s)
        {
            try { return new JavaScriptSerializer { MaxJsonLength = int.MaxValue }.DeserializeObject(s) as Dictionary<string, object>; }
            catch { return null; }
        }

        public void Fill()
        {
            if (usr == null || !Tool()) { Put(new object[0]); return; }
            state.Text = T.Get("trk.working");
            Run(new List<string> { "list" }, delegate (int code, string o, string e)
            {
                var d = code == 0 ? Json(o) : null;
                object g = null;
                if (d == null || !d.TryGetValue("ghosts", out g) || !(g is object[])) { state.Text = string.Format(T.Get("trk.fail"), Why(e, o)); Put(new object[0]); return; }
                if (state.Text == T.Get("trk.working")) state.Text = "";   // an earlier sentence stays
                Put((object[])g);
            });
        }

        void Put(object[] rows)
        {
            string keep = list.SelectedItems.Count > 0 ? (string)list.SelectedItems[0].Tag : null;
            list.BeginUpdate();
            list.Items.Clear();
            foreach (object o in rows)
            {
                var r = o as Dictionary<string, object>;
                string slot = ModTools.Str(r, "slot");
                if (slot == "") continue;
                string course = ModTools.Str(r, "course");
                var it = new ListViewItem(course != "" ? course : "?") { Tag = slot };
                it.SubItems.Add(ModTools.Str(r, "car"));
                it.SubItems.Add(ModTools.Str(r, "time"));
                it.SubItems.Add(ModTools.Str(r, "date"));
                list.Items.Add(it);
                if (slot == keep) it.Selected = true;
            }
            list.EndUpdate();
            empty.Text = T.Get(usr == null ? "trk.nodata" : "gh.none");
            empty.Visible = list.Items.Count == 0;
            if (list.Items.Count > 0 && list.SelectedItems.Count == 0) list.Items[0].Selected = true;
        }

        // The selected ghost's slot, or null (and says so).
        string Picked()
        {
            if (list.SelectedItems.Count > 0) return (string)list.SelectedItems[0].Tag;
            state.Text = T.Get("gh.pick");
            return null;
        }

        void Share()
        {
            string slot = Picked();
            if (slot != null && Tool()) ShareSlot(slot, null);
        }

        // done (tests): the sentence the window shows.
        public void ShareSlot(string slot, Action<string> done)
        {
            state.Text = T.Get("gh.sending");
            Run(new List<string> { "upload", slot }, delegate (int code, string o, string e)
            {
                var d = code == 0 ? Json(o) : null;
                string c = d != null ? ModTools.Str(d, "code") : "";
                if (!CodeRx.IsMatch(c)) state.Text = string.Format(T.Get("trk.fail"), Why(e, o));
                else
                {
                    var what = new List<string>();
                    foreach (string k in new[] { "course", "car", "time" }) { string v = ModTools.Str(d, k); if (v != "") what.Add(v); }
                    ShowCode(c, string.Format(T.Get("gh.line"), string.Join(", ", what.ToArray()), c));
                    string until = ModTools.Str(d, "expires");
                    state.Text = until != "" ? string.Format(T.Get("gh.shared"), until) : T.Get("gh.shared.nodate");
                }
                if (done != null) done(state.Text);
            });
        }

        public void ShowCode(string code, string text)
        {
            codeBox.Text = code; line = text; copy.Enabled = true;
        }

        void Copy()
        {
            if (line == "") return;
            try { Clipboard.SetText(line); state.Text = T.Get("gh.copied"); }
            catch (Exception e) { state.Text = e.Message; }
        }

        // The code in what was typed or pasted: the 6 letters alone, or the code in a pasted Discord line: the letters
        // after "code" first, else the last 6-letter word that isn't a word of the shared line itself (GHOSTS ...).
        public static string CodeOf(string text)
        {
            text = (text ?? "").Trim();
            if (CodeRx.IsMatch(text)) return text.ToUpperInvariant();
            var after = CodeAfterWord.Matches(text);
            if (after.Count > 0) return after[after.Count - 1].Groups[1].Value.ToUpperInvariant();
            var words = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (string l in new[] { T.Get("gh.line"), "GT5 ghost lap: {0}. Add it in the GT5 PC launcher (Mods > Ghost laps > Ghosts...) with the code {1}" })
                foreach (Match w in CodeInText.Matches(l)) words.Add(w.Value);
            var all = CodeInText.Matches(text);
            for (int i = all.Count - 1; i >= 0; i--)
                if (!words.Contains(all[i].Value)) return all[i].Value.ToUpperInvariant();
            return null;
        }

        // done (tests): the sentence the window shows.
        public void AddCode(string typed, Action<string> done)
        {
            string c = CodeOf(typed);
            string no = c == null ? T.Get("gh.badcode") : usr == null ? T.Get("trk.nodata") : gameRunning != null && gameRunning() ? T.Get("gh.game") : null;
            if (no == null && !Tool()) no = state.Text;
            if (no != null) { state.Text = no; if (done != null) done(no); return; }
            addBox.Text = c;
            state.Text = T.Get("gh.fetching");
            Run(new List<string> { "download", c }, delegate (int code, string o, string e) { AfterAdd(code, o, e, done); });
        }

        void AfterAdd(int code, string o, string e, Action<string> done)
        {
            if (code == 0) { Added++; addBox.Text = ""; }
            state.Text = code == 0 ? T.Get("gh.added") : string.Format(T.Get("trk.fail"), Why(e, o));
            if (done != null) done(state.Text);
            if (code == 0) { string said = state.Text; Fill(); state.Text = said; }
        }

        void Export()
        {
            string slot = Picked();
            if (slot == null || !Tool()) return;
            var it = list.SelectedItems[0];
            string safe = Regex.Replace(it.Text + " " + it.SubItems[2].Text, "[\\\\/:*?\"<>|]", "").Trim();
            var dlg = new SaveFileDialog { Filter = "GT5 ghost (*.gt5ghost)|*.gt5ghost", FileName = "GT5 ghost " + safe + ".gt5ghost",
                                           Title = T.Get("gh.export"), OverwritePrompt = true };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            state.Text = T.Get("trk.working");
            string file = dlg.FileName;
            Run(new List<string> { "export", slot, file }, delegate (int code, string o, string e)
            {
                state.Text = code == 0 ? string.Format(T.Get("trk.exported"), Path.GetFileName(file)) : string.Format(T.Get("trk.fail"), Why(e, o));
            });
        }

        // Takes an added ghost out of the game's replay list (ghosts.py remove keeps its lap aside).
        void Remove()
        {
            string slot = Picked();
            if (slot == null) return;
            if (gameRunning != null && gameRunning()) { state.Text = T.Get("gh.game"); return; }
            if (!Tool()) return;
            var it = list.SelectedItems[0];
            string what = (it.Text + " " + it.SubItems[2].Text).Trim();
            if (MessageBox.Show(this, string.Format(T.Get("gh.remove.ask"), what), T.Get("gh.remove").TrimEnd('.'),
                                MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            state.Text = T.Get("trk.working");
            Run(new List<string> { "remove", slot }, delegate (int code, string o, string e)
            {
                state.Text = code == 0 ? T.Get("gh.removed") : string.Format(T.Get("trk.fail"), Why(e, o));
                if (code == 0) { string said = state.Text; Fill(); state.Text = said; }
            });
        }

        void Import()
        {
            if (usr == null) { state.Text = T.Get("trk.nodata"); return; }
            if (gameRunning != null && gameRunning()) { state.Text = T.Get("gh.game"); return; }
            if (!Tool()) return;
            var dlg = new OpenFileDialog { Filter = "GT5 ghost (*.gt5ghost)|*.gt5ghost", Title = T.Get("gh.import") };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            state.Text = T.Get("trk.working");
            Run(new List<string> { "import", dlg.FileName }, delegate (int code, string o, string e) { AfterAdd(code, o, e, null); });
        }
    }


    // ---- Keyboard keys: PS3_KEYS, as the game reads it (ps3recomp libs\input\cellPad.c, kb_init) -------
    // "button:key[/key...]" pairs split by commas. A bound button takes only its keys; the others keep
    // their default key unless a binding took it. The launcher writes only the buttons that differ from
    // the defaults, so with nothing changed PS3_KEYS stays empty and the game keeps its old keys.
    static class KeyBinds
    {
        public static readonly string[] Order = { "cross", "square", "r2", "l2", "circle", "triangle", "l1", "r1", "l3", "r3",
            "select", "start", "up", "down", "left", "right",
            "lstick_up", "lstick_down", "lstick_left", "lstick_right", "rstick_up", "rstick_down", "rstick_left", "rstick_right" };
        static readonly Dictionary<string, string> Def = new Dictionary<string, string>
        {
            { "up", "Up" }, { "down", "Down" }, { "left", "Left" }, { "right", "Right" }, { "cross", "Z" }, { "circle", "X" },
            { "square", "A" }, { "triangle", "S" }, { "l1", "Q" }, { "r1", "W" }, { "l2", "1" }, { "r2", "2" },
            { "start", "Enter" }, { "select", "Tab" },
        };
        // Windows virtual-key code -> the name the game takes. Letters, digits, F-keys and Num0-9 are made below.
        static readonly Dictionary<int, string> Vk = new Dictionary<int, string>
        {
            { 0x20, "Space" }, { 0x0D, "Enter" }, { 0x09, "Tab" }, { 0x08, "Backspace" }, { 0x26, "Up" }, { 0x28, "Down" },
            { 0x25, "Left" }, { 0x27, "Right" }, { 0x2D, "Insert" }, { 0x2E, "Delete" }, { 0x24, "Home" }, { 0x23, "End" },
            { 0x21, "PageUp" }, { 0x22, "PageDown" }, { 0x14, "CapsLock" }, { 0x6B, "NumPlus" }, { 0x6D, "NumMinus" },
            { 0x6A, "NumMultiply" }, { 0x6F, "NumDivide" }, { 0x6E, "NumDecimal" }, { 0xBC, "Comma" }, { 0xBE, "Period" },
            { 0xBF, "Slash" }, { 0xBA, "Semicolon" }, { 0xDE, "Apostrophe" }, { 0xDB, "LBracket" }, { 0xDD, "RBracket" },
            { 0xDC, "Backslash" }, { 0xBD, "Minus" }, { 0xBB, "Equals" }, { 0xC0, "Grave" }, { 0xE2, "IntlBackslash" },
            { 0xA0, "LShift" }, { 0xA1, "RShift" }, { 0xA2, "LCtrl" }, { 0xA3, "RCtrl" }, { 0xA4, "LAlt" }, { 0xA5, "RAlt" },
            { 0x05, "Mouse4" }, { 0x06, "Mouse5" },
        };
        static readonly List<string> Known = MakeKnown();
        static List<string> MakeKnown()
        {
            var l = new List<string>(Vk.Values);
            for (char c = 'A'; c <= 'Z'; c++) l.Add(c.ToString());
            for (char c = '0'; c <= '9'; c++) { l.Add(c.ToString()); l.Add("Num" + c); }
            for (int i = 1; i <= 24; i++) l.Add("F" + i);
            l.Add("Shift"); l.Add("Ctrl"); l.Add("Alt");
            return l;
        }

        // A key name in the game's spelling, or null for one it doesn't know (and Esc, the quit key).
        public static string Canon(string name)
        {
            foreach (var k in Known) if (string.Equals(k, name, StringComparison.OrdinalIgnoreCase)) return k;
            return null;
        }

        // The name of a key pressed in the launcher (a WM_KEYDOWN/WM_SYSKEYDOWN), or null.
        public static string FromKey(int vk, long lParam)
        {
            bool ext = (lParam & 0x01000000) != 0;
            int scan = (int)((lParam >> 16) & 0xFF);
            if (vk == 0x10) vk = scan == 0x36 ? 0xA1 : 0xA0;   // Shift: the right one has its own scan code
            if (vk == 0x11) vk = ext ? 0xA3 : 0xA2;
            if (vk == 0x12) vk = ext ? 0xA5 : 0xA4;
            if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) return ((char)vk).ToString();
            if (vk >= 0x70 && vk <= 0x87) return "F" + (vk - 0x6F);
            if (vk >= 0x60 && vk <= 0x69) return "Num" + (vk - 0x60);
            string n;
            return Vk.TryGetValue(vk, out n) ? n : null;
        }

        public static string Pretty(string k)
        {
            switch (k)
            {
                case "LAlt": return "Left Alt";
                case "RAlt": return "Right Alt";
                case "LCtrl": return "Left Ctrl";
                case "RCtrl": return "Right Ctrl";
                case "LShift": return "Left Shift";
                case "RShift": return "Right Shift";
                default: return k;
            }
        }

        public static List<string> Default(string b)
        {
            var l = new List<string>();
            string k;
            if (Def.TryGetValue(b, out k)) l.Add(k);
            return l;
        }

        public static Dictionary<string, List<string>> Defaults()
        {
            var m = new Dictionary<string, List<string>>();
            foreach (var b in Order) m[b] = Default(b);
            return m;
        }

        public static Dictionary<string, List<string>> Parse(string s)
        {
            var map = Defaults();
            var bound = new Dictionary<string, List<string>>();
            foreach (var item in (s ?? "").Split(','))
            {
                int c = item.IndexOf(':');
                if (c < 0) continue;
                string b = item.Substring(0, c).Trim().ToLowerInvariant();
                if (Array.IndexOf(Order, b) < 0) continue;
                if (!bound.ContainsKey(b)) bound[b] = new List<string>();
                foreach (var part in item.Substring(c + 1).Split('/'))
                {
                    string k = Canon(part.Trim());
                    if (k != null && !bound[b].Contains(k) && bound[b].Count < 4) bound[b].Add(k);
                }
            }
            foreach (var kv in bound) map[kv.Key] = kv.Value;
            foreach (var b in Order)
            {
                if (bound.ContainsKey(b)) continue;
                foreach (var kv in bound) foreach (var k in kv.Value) map[b].Remove(k);
            }
            return map;
        }

        public static string Format(Dictionary<string, List<string>> map)
        {
            var parts = new List<string>();
            foreach (var b in Order)
            {
                var cur = map[b];
                var def = Default(b);
                bool same = cur.Count == def.Count;
                for (int i = 0; same && i < cur.Count; i++) same = cur[i] == def[i];
                if (!same) parts.Add(b + ":" + (cur.Count == 0 ? "none" : string.Join("/", cur.ToArray())));
            }
            return string.Join(",", parts.ToArray());
        }
    }

    // ---- Look ---------------------------------------------------------------------------------------
    // The game's trophies. Their names and pictures come from the game's own trophy file (TROPHY.TRP, read here and
    // never changed), and which ones are earned from what the game wrote under GT5\gamedata\trophies. They stay on
    // this PC: nothing is sent anywhere.
    class Trophy
    {
        public int Id;
        public string Grade = "B", Name = "", Detail = "";
        public bool Hidden, Earned;
        public DateTime When;
        public byte[] Png;
    }

    class TrophySet
    {
        public string Title = "";
        public readonly List<Trophy> List = new List<Trophy>();
        public int Earned { get { int n = 0; foreach (var t in List) if (t.Earned) n++; return n; } }

        static long Be(byte[] d, int o, int n)
        {
            long v = 0;
            for (int i = 0; i < n; i++) v = (v << 8) | d[o + i];
            return v;
        }

        // The files inside a TROPHY.TRP: name -> {offset, size}. Null when it isn't one.
        static Dictionary<string, long[]> Entries(byte[] d)
        {
            if (d.Length < 0x40 || Be(d, 0, 4) != 0xDCA24D00L) return null;
            long count = Be(d, 16, 4), size = Be(d, 20, 4);
            if (count <= 0 || count > 4096 || size < 48 || size > 256) return null;
            var e = new Dictionary<string, long[]>(StringComparer.OrdinalIgnoreCase);
            for (int i = 0; i < count; i++)
            {
                int at = 0x40 + i * (int)size;
                if (at + size > d.Length) return null;
                int len = 0;
                while (len < 32 && d[at + len] != 0) len++;
                long off = Be(d, at + 32, 8), sz = Be(d, at + 40, 8);
                if (off < 0 || sz < 0 || off + sz > d.Length) continue;
                e[Encoding.ASCII.GetString(d, at, len)] = new[] { off, sz };
            }
            return e;
        }

        static string Text(byte[] d, Dictionary<string, long[]> e, string name)
        {
            long[] at;
            if (!e.TryGetValue(name, out at)) return null;
            return Encoding.UTF8.GetString(d, (int)at[0], (int)at[1]);
        }

        static string Tag(string xml, string tag)
        {
            var m = Regex.Match(xml, "<" + tag + ">(.*?)</" + tag + ">", RegexOptions.Singleline);
            return m.Success ? WebUtility.HtmlDecode(m.Groups[1].Value.Trim()) : "";
        }

        // The trophy files this install has: a game update's (GT5\hdd0\game\<id>\TROPDIR) before the disc's.
        public static List<string> Files(Paths p)
        {
            var found = new List<string>();
            try
            {
                string hdd = Path.Combine(p.Gt5, "hdd0", "game");
                if (Directory.Exists(hdd))
                    foreach (string g in Directory.GetDirectories(hdd))
                    {
                        string t = Path.Combine(g, "TROPDIR");
                        if (Directory.Exists(t)) found.AddRange(Directory.GetFiles(t, "TROPHY.TRP", SearchOption.AllDirectories));
                    }
                string disc = Path.Combine(p.Gt5, "vfs", "PS3_GAME", "TROPDIR");
                if (Directory.Exists(disc)) found.AddRange(Directory.GetFiles(disc, "TROPHY.TRP", SearchOption.AllDirectories));
            }
            catch { }
            return found;
        }

        // The PS3's number for each language of the launcher (TROP_<nn>.SFM), the closest ones first.
        static string[] LangFiles(string lang)
        {
            switch (lang)
            {
                case "zh": return new[] { "TROP_11.SFM", "TROP_10.SFM" };
                case "es": return new[] { "TROP_03.SFM" };
                case "pt-br": return new[] { "TROP_17.SFM", "TROP_07.SFM" };
                case "fr": return new[] { "TROP_02.SFM" };
                case "it": return new[] { "TROP_05.SFM" };
                case "de": return new[] { "TROP_04.SFM" };
                default: return new[] { "TROP_01.SFM" };
            }
        }

        // The set with what is earned, or null when the install has no trophy file that can be read. pictures: also
        // each trophy's picture (the window wants them; the Play page's one line doesn't).
        public static TrophySet Load(Paths p, string lang, bool pictures)
        {
            foreach (string file in Files(p))
            {
                try
                {
                    byte[] d = File.ReadAllBytes(file);
                    var e = Entries(d);
                    if (e == null) continue;
                    string conf = Text(d, e, "TROPCONF.SFM");
                    string names = null;
                    foreach (string n in LangFiles(lang)) { names = Text(d, e, n); if (names != null) break; }
                    if (names == null) names = Text(d, e, "TROP.SFM");
                    if (conf == null || names == null) continue;
                    var set = new TrophySet { Title = Tag(names, "title-name") };
                    var texts = new Dictionary<int, string[]>();
                    foreach (Match m in Regex.Matches(names, "<trophy id=\"(\\d+)\"[^>]*>(.*?)</trophy>", RegexOptions.Singleline))
                        texts[int.Parse(m.Groups[1].Value)] = new[] { Tag(m.Groups[2].Value, "name"), Tag(m.Groups[2].Value, "detail") };
                    foreach (Match m in Regex.Matches(conf, "<trophy id=\"(\\d+)\" hidden=\"(\\w+)\" ttype=\"(\\w)\""))
                    {
                        var t = new Trophy { Id = int.Parse(m.Groups[1].Value), Hidden = m.Groups[2].Value == "yes", Grade = m.Groups[3].Value.ToUpperInvariant() };
                        string[] tx;
                        if (texts.TryGetValue(t.Id, out tx)) { t.Name = tx[0]; t.Detail = tx[1]; }
                        long[] at;
                        if (pictures && e.TryGetValue("TROP" + t.Id.ToString("000") + ".PNG", out at))
                        {
                            t.Png = new byte[at[1]];
                            Array.Copy(d, at[0], t.Png, 0, at[1]);
                        }
                        set.List.Add(t);
                    }
                    if (set.List.Count == 0) continue;
                    set.ReadEarned(p, Tag(conf, "npcommid"));
                    return set;
                }
                catch { }
            }
            return null;
        }

        // GT5\gamedata\trophies\<set>.json, written by the game: { "trophies": [ { "id": 15, "timestamp": 1795058439 }, ... ] }.
        void ReadEarned(Paths p, string commId)
        {
            try
            {
                string dir = Path.Combine(p.Gt5, "gamedata", "trophies");
                if (!Directory.Exists(dir)) return;
                foreach (string f in Directory.GetFiles(dir, "*.json"))
                {
                    string stem = Path.GetFileNameWithoutExtension(f);
                    if (commId != "" && !commId.StartsWith(stem, StringComparison.OrdinalIgnoreCase)) continue;
                    var top = new JavaScriptSerializer().DeserializeObject(File.ReadAllText(f)) as Dictionary<string, object>;
                    object rows;
                    if (top == null || !top.TryGetValue("trophies", out rows) || !(rows is object[])) continue;
                    foreach (object row in (object[])rows)
                    {
                        var r = row as Dictionary<string, object>;
                        object id, ts;
                        if (r == null || !r.TryGetValue("id", out id)) continue;
                        int n = Convert.ToInt32(id, CultureInfo.InvariantCulture);
                        foreach (var t in List)
                        {
                            if (t.Id != n) continue;
                            t.Earned = true;
                            if (r.TryGetValue("timestamp", out ts))
                            {
                                long secs = Convert.ToInt64(ts, CultureInfo.InvariantCulture);
                                if (secs > 0) t.When = new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc).AddSeconds(secs).ToLocalTime();
                            }
                        }
                    }
                }
            }
            catch { }
        }
    }

    class TrophiesForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        readonly TrophySet set;
        readonly ListBox list;
        readonly Dictionary<int, Image> pictures = new Dictionary<int, Image>();
        readonly Font nameFont = Look.F(10.5f, FontStyle.Bold), textFont = Look.F(9f, FontStyle.Regular);
        public int Count { get { return list.Items.Count; } }

        public static string GradeName(string g)
        {
            return T.Get(g == "P" ? "tro.p" : g == "G" ? "tro.g" : g == "S" ? "tro.s" : "tro.b");
        }
        static Color GradeColor(string g)
        {
            return g == "P" ? Color.FromArgb(160, 200, 235) : g == "G" ? Color.FromArgb(226, 186, 82) : g == "S" ? Color.FromArgb(190, 196, 206) : Color.FromArgb(196, 132, 86);
        }

        public TrophiesForm(TrophySet s)
        {
            set = s;
            Text = T.Get("tro.title");
            ClientSize = new Size(760, 640);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 20, y = 16;
            Controls.Add(new Label { Text = T.Get("tro.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            // "6 of 57", then each grade's share.
            var sb = new StringBuilder(string.Format(T.Get("tro.count"), set.Earned, set.List.Count));
            foreach (string g in new[] { "P", "G", "S", "B" })
            {
                int all = 0, got = 0;
                foreach (var t in set.List) if (t.Grade == g) { all++; if (t.Earned) got++; }
                if (all > 0) sb.Append("      " + GradeName(g) + "  " + got + " / " + all);
            }
            Controls.Add(new Label { Text = sb.ToString(), AutoSize = true, Location = new Point(x, y) });
            y += 26;
            var intro = new Label { Text = T.Get("tro.intro"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), Location = new Point(x, y),
                                    MaximumSize = new Size(720, 0), AutoSize = true };
            Controls.Add(intro);
            y += intro.PreferredHeight + 12;
            list = new ListBox { DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 72, IntegralHeight = false, BorderStyle = BorderStyle.None,
                                 BackColor = Look.Panel, ForeColor = Look.Text, Location = new Point(x, y), Size = new Size(720, 580 - y),
                                 SelectionMode = SelectionMode.None };
            list.DrawItem += Draw;
            // Earned ones first (the newest on top), then the rest in the game's order.
            var rows = new List<Trophy>(set.List);
            rows.Sort(delegate (Trophy a, Trophy b)
            {
                if (a.Earned != b.Earned) return a.Earned ? -1 : 1;
                if (a.Earned && a.When != b.When) return b.When.CompareTo(a.When);
                return a.Id.CompareTo(b.Id);
            });
            foreach (var t in rows) list.Items.Add(t);
            Controls.Add(list);
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(620, 592), Size = new Size(120, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(close);
            Shown += delegate { try { int on = 1; DwmSetWindowAttribute(Handle, 20, ref on, 4); } catch { } };
            Disposed += delegate { foreach (var i in pictures.Values) i.Dispose(); nameFont.Dispose(); textFont.Dispose(); };
        }

        Image Picture(Trophy t)
        {
            Image img;
            if (pictures.TryGetValue(t.Id, out img)) return img;
            try { if (t.Png != null) img = Image.FromStream(new MemoryStream(t.Png)); } catch { img = null; }
            pictures[t.Id] = img;
            return img;
        }

        void Draw(object sender, DrawItemEventArgs e)
        {
            if (e.Index < 0 || e.Index >= list.Items.Count) return;
            var t = (Trophy)list.Items[e.Index];
            var g = e.Graphics;
            Rectangle r = e.Bounds;
            using (var back = new SolidBrush(e.Index % 2 == 0 ? Look.Panel : Color.FromArgb(28, 31, 41))) g.FillRectangle(back, r);
            bool secret = t.Hidden && !t.Earned;
            var box = new Rectangle(r.X + 10, r.Y + 8, 56, 56);
            Image img = secret ? null : Picture(t);
            if (img != null)
            {
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                if (t.Earned) g.DrawImage(img, box);
                else
                    using (var dim = new System.Drawing.Imaging.ImageAttributes())
                    {
                        // not earned yet: grey and darker
                        var m = new System.Drawing.Imaging.ColorMatrix(new[] {
                            new[] { 0.12f, 0.12f, 0.12f, 0f, 0f }, new[] { 0.22f, 0.22f, 0.22f, 0f, 0f }, new[] { 0.06f, 0.06f, 0.06f, 0f, 0f },
                            new[] { 0f, 0f, 0f, 1f, 0f }, new[] { 0f, 0f, 0f, 0f, 1f } });
                        dim.SetColorMatrix(m);
                        g.DrawImage(img, box, 0, 0, img.Width, img.Height, GraphicsUnit.Pixel, dim);
                    }
            }
            else
                using (var b = new SolidBrush(Look.NavHot)) g.FillRectangle(b, box);
            Color nameColor = t.Earned ? Look.Text : Look.Dim;
            string name = secret ? T.Get("tro.hidden") : t.Name, detail = secret ? T.Get("tro.hidden.detail") : t.Detail;
            const TextFormatFlags One = TextFormatFlags.Left | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix;
            const TextFormatFlags Wrap = TextFormatFlags.Left | TextFormatFlags.WordBreak | TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix;
            TextRenderer.DrawText(g, name, nameFont, new Rectangle(r.X + 78, r.Y + 8, r.Width - 78 - 190, 22), nameColor, One);
            TextRenderer.DrawText(g, detail, textFont, new Rectangle(r.X + 78, r.Y + 31, r.Width - 78 - 190, 36), Look.Dim, Wrap);
            const TextFormatFlags Right = TextFormatFlags.Right | TextFormatFlags.NoPrefix;
            TextRenderer.DrawText(g, GradeName(t.Grade), textFont, new Rectangle(r.Right - 186, r.Y + 10, 172, 20), t.Earned ? GradeColor(t.Grade) : Look.Dim, Right);
            if (t.Earned)
                TextRenderer.DrawText(g, t.When.Year > 1971 ? t.When.ToString("d", CultureInfo.CurrentCulture) : T.Get("tro.earned"), textFont,
                                      new Rectangle(r.Right - 186, r.Y + 32, 172, 20), Look.Text, Right);
        }
    }

    static class Look
    {
        public static readonly Color Bg = Color.FromArgb(14, 16, 22);
        public static readonly Color Panel = Color.FromArgb(24, 27, 36);
        public static readonly Color Nav = Color.FromArgb(19, 21, 29);
        public static readonly Color NavHot = Color.FromArgb(34, 38, 50);
        public static readonly Color Text = Color.FromArgb(232, 234, 240);
        public static readonly Color Dim = Color.FromArgb(150, 156, 172);
        public static readonly Color Accent = Color.FromArgb(214, 32, 40);
        public static readonly Color AccentHot = Color.FromArgb(236, 56, 62);
        public static readonly Color Blue = Color.FromArgb(64, 140, 230);
        public static readonly Color Line = Color.FromArgb(44, 48, 62);
        // Segoe UI has no Chinese: Windows then mixes fonts character by character, in different weights. In Chinese
        // the whole launcher uses Microsoft YaHei UI (every Windows since 8 has it), as the update window already did.
        public static Font F(float size, FontStyle st) { return new Font(T.Zh ? "Microsoft YaHei UI" : "Segoe UI", size, st, GraphicsUnit.Point); }
    }

    class FlatButton : Button
    {
        public Color Normal, Hot;
        public FlatButton(string text, Color normal, Color hot)
        {
            Text = text; Normal = normal; Hot = hot; BackColor = normal; ForeColor = Look.Text;
            FlatStyle = FlatStyle.Flat; FlatAppearance.BorderSize = 0; Cursor = Cursors.Hand;
            FlatAppearance.MouseOverBackColor = hot; FlatAppearance.MouseDownBackColor = hot;
            Font = Look.F(10f, FontStyle.Regular); UseVisualStyleBackColor = false;
        }
    }

    // ---- Game version and DLC (Help page) ------------------------------------------------------------------
    // Which official update the game is at, and a change to another: 1.00 (the disc) up to 2.17. What the game is
    // at now and the megabytes each version would still download come from game_version.ps1 -Show; the change
    // itself is a job (RunVersion). DLC is the player's own packages, through the .pkg picker as before.
    class VersionForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        public string Choice;          // "version", "dlc" or null
        public string Version;         // "02.11", with Choice "version"
        string title = "", installed = "";
        bool modOn, read;
        readonly List<string> vers = new List<string>();
        readonly Dictionary<string, long> mb = new Dictionary<string, long>();
        readonly ComboBox box;
        readonly Label info;
        readonly FlatButton change;

        static string ShowVer(string v) { return v.StartsWith("0") ? v.Substring(1) : v; }
        internal static string RegionName(string id)
        {
            switch (id)
            {
                case "BCES00569": return T.Zh ? "欧洲" : "Europe";
                case "BCUS98114": return T.Zh ? "北美" : "North America";
                case "BCAS20108": return T.Zh ? "亚洲" : "Asia";
                case "BCJS30001": return T.Zh ? "日本" : "Japan";
            }
            return id;
        }

        public VersionForm(string script, string gt5)
        {
            ReadState(script, gt5);
            Text = T.Get("help.version");
            ClientSize = new Size(600, 420);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 24, w = 552, y = 18;
            var head = new Label { Text = T.Get("ver.heading"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) };
            Controls.Add(head); y += 40;
            var yours = new Label { ForeColor = Look.Dim, AutoSize = false, Size = new Size(w, 22), Location = new Point(x, y),
                                    Text = !read || title == "" ? T.Get("ver.unknown")
                                         : installed == "unknown" ? string.Format(T.Get("ver.yours.upd"), RegionName(title), title)
                                         : string.Format(T.Get("ver.yours"), RegionName(title), title, ShowVer(installed)) };
            Controls.Add(yours); y += 32;
            var to = new Label { Text = T.Get("ver.to"), AutoSize = true, Location = new Point(x, y + 4) };
            Controls.Add(to);
            box = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, Location = new Point(x + 110, y), Size = new Size(300, 28),
                                 BackColor = Look.Panel, ForeColor = Look.Text, FlatStyle = FlatStyle.Flat };
            for (int i = 0; i < vers.Count; i++)
            {
                string v = vers[i], s = ShowVer(v);
                if (v == "01.00") s = string.Format(T.Get("ver.disc"), s);
                else if (v == "02.11") s = string.Format(T.Get("ver.mm"), s);
                else if (i == vers.Count - 1) s = string.Format(T.Get("ver.newest"), s);
                box.Items.Add(s);
            }
            Controls.Add(box); y += 40;
            info = new Label { AutoSize = false, Size = new Size(w, 66), Location = new Point(x, y) };
            Controls.Add(info); y += 70;
            var note = new Label { Text = T.Get("ver.note"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Size = new Size(w, 40), Location = new Point(x, y) };
            Controls.Add(note); y += 50;
            var line = new Panel { BackColor = Look.Line, Location = new Point(x, y), Size = new Size(w, 1) };
            Controls.Add(line); y += 12;
            var dh = new Label { Text = T.Get("ver.dlc.head"), Font = Look.F(11f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) };
            Controls.Add(dh); y += 28;
            var dt = new Label { Text = T.Get("ver.dlc.text"), ForeColor = Look.Dim, AutoSize = false, Size = new Size(w, 40), Location = new Point(x, y) };
            Controls.Add(dt); y += 44;
            var dlc = new FlatButton(T.Get("ver.dlc.btn"), Look.Panel, Look.NavHot) { Location = new Point(x, y), Size = new Size(220, 34) };
            dlc.Click += delegate { Choice = "dlc"; Close(); };
            Controls.Add(dlc);
            change = new FlatButton(T.Get("ver.change"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(x + w - 260, y), Size = new Size(120, 34) };
            change.Click += delegate
            {
                if (box.SelectedIndex < 0 || box.SelectedIndex >= vers.Count) return;
                Choice = "version"; Version = vers[box.SelectedIndex]; Close();
            };
            Controls.Add(change);
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(x + w - 130, y), Size = new Size(130, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(close);
            box.SelectedIndexChanged += delegate { Explain(); };
            int at = vers.IndexOf(installed);
            // An update whose version can't be read is most often 2.11 copied in by hand for the Master Mod: 2.11 is
            // offered first rather than 1.00 (which would remove the update's data).
            if (at < 0 && installed == "unknown") at = vers.IndexOf("02.11");
            if (box.Items.Count > 0) box.SelectedIndex = at >= 0 ? at : 0;
            Explain();
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }

        // game_version.ps1 -Show: title=, installed=, mod=, then version=<v> mb=<n> for each version.
        void ReadState(string script, string gt5)
        {
            try
            {
                var psi = new ProcessStartInfo("powershell.exe",
                    "-NoProfile -ExecutionPolicy Bypass -File \"" + script + "\" -Show -Gt5 \"" + gt5 + "\"")
                { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, StandardOutputEncoding = Encoding.UTF8 };
                using (var p = Process.Start(psi))
                {
                    string all = p.StandardOutput.ReadToEnd();
                    p.WaitForExit(20000);
                    foreach (string raw in all.Split('\n'))
                    {
                        string l = raw.Trim();
                        if (l.StartsWith("title=")) title = l.Substring(6);
                        else if (l.StartsWith("installed=")) installed = l.Substring(10);
                        else if (l.StartsWith("mod=")) modOn = l.Substring(4) == "1";
                        else if (l.StartsWith("version="))
                        {
                            var m = Regex.Match(l, @"^version=([\d.]+) mb=(\d+)");
                            if (m.Success) { vers.Add(m.Groups[1].Value); mb[m.Groups[1].Value] = long.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture); }
                        }
                    }
                    read = installed != "";
                }
            }
            catch { read = false; }
        }

        void Explain()
        {
            string v = box.SelectedIndex >= 0 && box.SelectedIndex < vers.Count ? vers[box.SelectedIndex] : null;
            bool can = v != null && v != installed && !modOn;
            change.Enabled = can;
            change.BackColor = can ? Look.Blue : Look.Panel;
            change.ForeColor = can ? Look.Text : Look.Dim;
            info.ForeColor = Look.Text;
            if (v == null) { info.Text = T.Get("ver.unknown"); return; }
            if (v == installed) { info.Text = T.Get("ver.same"); return; }
            if (modOn) { info.Text = T.Get("ver.modon"); info.ForeColor = Color.FromArgb(240, 190, 90); return; }
            if (v == "01.00") { info.Text = T.Get("ver.to100"); return; }
            long n; mb.TryGetValue(v, out n);
            string s = n > 0 ? string.Format(T.Get("ver.dl"), n) : T.Get("ver.dl0");
            double a, b;
            if (double.TryParse(v, NumberStyles.Float, CultureInfo.InvariantCulture, out a) && double.TryParse(installed, NumberStyles.Float, CultureInfo.InvariantCulture, out b) && a < b)
                s += " " + T.Get("ver.back");
            info.Text = s;
        }
    }

    // The GT5 Master Mod in one window (Help > GT5 Master Mod): what is installed, the newest version on the mod's site,
    // and one button that does the rest (master_mod.ps1 -Get, after game_version.ps1 -To 2.11 when the game isn't there).
    // What it shows comes from master_mod.ps1 -Show; the work is the main window's (RunMasterMod).
    class MasterModForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        public string Choice;          // "get", "remove", "zip" or null
        public bool NeedsVersion;      // with "get": the game goes to 2.11 first
        string title = "", version = "", mod = "", mmver = "", newest = "";
        long mb211 = -1;

        public MasterModForm(string script, string gt5)
        {
            ReadState(script, gt5);
            Text = T.Get("help.mm");
            ClientSize = new Size(600, 380);
            StartPosition = FormStartPosition.CenterParent;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false; MinimizeBox = false; ShowInTaskbar = false;
            BackColor = Look.Bg; ForeColor = Look.Text; Font = Look.F(10f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            int x = 24, w = 552, y = 18;
            Controls.Add(new Label { Text = T.Get("help.mm"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(x, y) });
            y += 40;
            Controls.Add(new Label { Text = T.Get("mm.about"), ForeColor = Look.Dim, AutoSize = false, Size = new Size(w, 58), Location = new Point(x, y) });
            y += 64;
            // version "": an update whose version can't be read (data copied in by hand without its PARAM.SFO); the mod's
            // own check of the game's files decides, so the button doesn't offer to change the version.
            string game = title == "" ? T.Get("ver.unknown")
                        : version == "" ? string.Format(T.Get("ver.yours.upd"), VersionForm.RegionName(title), title)
                        : string.Format(T.Get("ver.yours"), VersionForm.RegionName(title), title, version);
            Controls.Add(new Label { Text = game, AutoSize = false, Size = new Size(w, 22), Location = new Point(x, y) });
            y += 26;
            string have = mmver != "" ? string.Format(T.Get("mm.installed"), mmver) : mod != "" ? string.Format(T.Get("mm.installed.other"), mod) : T.Get("mm.none");
            Controls.Add(new Label { Text = have, AutoSize = false, Size = new Size(w, 22), Location = new Point(x, y) });
            y += 26;
            Controls.Add(new Label { Text = newest != "" ? string.Format(T.Get("mm.newest"), newest) : T.Get("mm.offline"),
                                     ForeColor = newest != "" ? Look.Text : Color.FromArgb(240, 190, 90), AutoSize = false, Size = new Size(w, 22), Location = new Point(x, y) });
            y += 34;
            // What the button does, in one go.
            bool can = title != "" && newest != "";
            string info, btn;
            NeedsVersion = version != "2.11" && version != "";
            if (title == "") { info = ""; btn = T.Get("mm.btn.install"); }
            else if (newest == "") { info = T.Get("mm.do.offline"); btn = T.Get("mm.btn.install"); }
            else if (NeedsVersion) { info = mb211 > 0 ? string.Format(T.Get("mm.do.ver"), mb211) : T.Get("mm.do.ver0"); btn = T.Get("mm.btn.install"); }
            else if (mmver == "" && mod == "") { info = string.Format(T.Get("mm.do.new"), newest); btn = T.Get("mm.btn.install"); }
            else if (mmver == newest) { info = T.Get("mm.do.same"); btn = T.Get("mm.btn.same"); can = false; }
            else { info = string.Format(T.Get("mm.do.upd"), newest); btn = string.Format(T.Get("mm.btn.update"), newest); }
            // With a mod installed and the game not at 2.11 the version can't change: remove it first (game_version.ps1 refuses).
            if (NeedsVersion && mod != "") { info = T.Get("ver.modon"); can = false; }
            Controls.Add(new Label { Text = info, AutoSize = false, Size = new Size(w, 62), Location = new Point(x, y) });
            y += 66;
            Controls.Add(new Label { Text = T.Get("mm.save"), ForeColor = Look.Dim, Font = Look.F(9f, FontStyle.Regular), AutoSize = false, Size = new Size(w, 36), Location = new Point(x, y) });
            y += 44;
            var zip = new FlatButton(T.Get("mm.btn.zip"), Look.Panel, Look.NavHot) { Location = new Point(x, y), Size = new Size(130, 34) };
            zip.Click += delegate { Choice = "zip"; Close(); };
            Controls.Add(zip);
            if (mod != "")
            {
                var rem = new FlatButton(T.Get("mm.btn.remove"), Look.Panel, Look.NavHot) { Location = new Point(x + 140, y), Size = new Size(110, 34) };
                rem.Click += delegate { Choice = "remove"; Close(); };
                Controls.Add(rem);
            }
            var get = new FlatButton(btn, can ? Look.Blue : Look.Panel, can ? Color.FromArgb(90, 160, 240) : Look.Panel) { Location = new Point(x + w - 300, y), Size = new Size(160, 34), Enabled = can };
            if (!can) get.ForeColor = Look.Dim;
            get.Click += delegate { Choice = "get"; Close(); };
            Controls.Add(get);
            var close = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Location = new Point(x + w - 130, y), Size = new Size(130, 34) };
            close.Click += delegate { Close(); };
            Controls.Add(close);
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }

        // master_mod.ps1 -Show: title=, version=, mod=, mmver=, newest=, file=, mb211=
        void ReadState(string script, string gt5)
        {
            try
            {
                var psi = new ProcessStartInfo("powershell.exe",
                    "-NoProfile -ExecutionPolicy Bypass -File \"" + script + "\" -Show -Gt5 \"" + gt5 + "\"")
                { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, StandardOutputEncoding = Encoding.UTF8 };
                using (var p = Process.Start(psi))
                {
                    string all = p.StandardOutput.ReadToEnd();
                    p.WaitForExit(40000);
                    foreach (string raw in all.Split('\n'))
                    {
                        string l = raw.Trim();
                        if (l.StartsWith("title=")) title = l.Substring(6);
                        else if (l.StartsWith("version=")) version = l.Substring(8);
                        else if (l.StartsWith("mod=")) mod = l.Substring(4);
                        else if (l.StartsWith("mmver=")) mmver = l.Substring(6);
                        else if (l.StartsWith("newest=")) newest = l.Substring(7);
                        else if (l.StartsWith("mb211=")) long.TryParse(l.Substring(6), NumberStyles.Integer, CultureInfo.InvariantCulture, out mb211);
                    }
                }
            }
            catch { }
        }
    }

    // ---- The update window (#39) -----------------------------------------------------------------------
    // "Update now" used to open update.ps1 in a console window. The launcher can't show the progress
    // itself, as it closes so the build can replace GT5Launcher.exe; it starts a copy of itself
    // (GT5Updater.exe in %TEMP%) with --update-window, and the copy runs update.ps1 without a console:
    // the player's own Photo Mode pictures behind it (the GT logo when there are none), a car that drives
    // along one bar following the real steps (the build's own [n/total] count), the full text one click
    // away and in GT5\logs\update.log, and the new launcher opened at the end.
    class UpdateForm : Form
    {
        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        static readonly Regex NinjaLine = new Regex(@"^\[(\d+)/(\d+)\]");
        static readonly Regex SwitchLine = new Regex(@"^Switching from (.+) to (.+)$");
        static readonly Regex AddProgress = new Regex(@"^GT5_ADD (\w+) (\d+|-) ?(.*)$");
        // gt5.exe --prepare-shaders: "GT5_SHADERS done total" (rsx_shader_prep.inc)
        internal static readonly Regex ShaderLine = new Regex(@"^GT5_SHADERS (\d+) (\d+)$");
        string addPrev;   // the step's words while an add-on runs
        readonly Paths P;
        readonly string relaunch;
        readonly string[] updArgs;
        readonly bool modsOnly;   // -Mods: the game built again for the mods (Mods page), no switch
        Process proc;
        readonly object qlock = new object();
        readonly List<string> queue = new List<string>();
        readonly List<string> tail = new List<string>();   // the last lines, for Details (the log has them all)
        bool tailChanged;
        StreamWriter log;
        readonly System.Windows.Forms.Timer tick = new System.Windows.Forms.Timer();
        readonly DateTime t0 = DateTime.Now;
        DateTime stepT0 = DateTime.Now, exitSeen = DateTime.MinValue, doneAt = DateTime.MinValue;
        // Each step owns a slice [lo, hi] of the bar. A step that prints no count creeps through its slice
        // over about `secs`; the build follows ninja's own count.
        double lo, hi = 0.05, within, shown, secs = 20;
        bool counted, relifted, finished, failed, upToDate, opened;
        string step, sub = "", raw = "", label = "", failMsg = "";
        readonly List<string> photos = new List<string>();
        Image bg, logo;
        int photoIdx;
        DateTime photoT = DateTime.Now;
        float wheel;
        readonly TextBox details;
        readonly FlatButton detailsBtn, openBtn, closeBtn;

        public UpdateForm(string root, string launcher, string[] args)
        {
            P = new Paths(root);
            relaunch = launcher;
            updArgs = args;
            modsOnly = Array.IndexOf(args, "-Mods") >= 0;
            try { T.SetLang(new Settings(P.Settings).Get("GT5_LAUNCHER_LANG")); } catch { }
            step = T.Get("uw.start");
            Text = T.Get(modsOnly ? "uw.mtitle" : "uw.title");
            ClientSize = new Size(960, 540);
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedSingle; MaximizeBox = false;
            BackColor = Look.Bg; ForeColor = Look.Text;
            SetStyle(ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.UserPaint, true);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            try { if (File.Exists(P.Icon0)) logo = Image.FromStream(new MemoryStream(File.ReadAllBytes(P.Icon0))); } catch { }
            FindPhotos();
            NextPhoto();

            details = new TextBox
            {
                Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, WordWrap = false,
                BackColor = Color.FromArgb(10, 11, 15), ForeColor = Look.Dim, BorderStyle = BorderStyle.None,
                Font = new Font("Consolas", 9f), Location = new Point(24, 24), Size = new Size(912, 330), Visible = false
            };
            Controls.Add(details);
            detailsBtn = new FlatButton(T.Get("uw.details"), Look.Panel, Look.NavHot) { Size = new Size(130, 34), Location = new Point(806, 490) };
            detailsBtn.Click += delegate { ShowDetails(!details.Visible); };
            Controls.Add(detailsBtn);
            openBtn = new FlatButton(T.Get("uw.open"), Look.Blue, Color.FromArgb(90, 160, 240)) { Size = new Size(170, 34), Location = new Point(482, 490), Visible = false };
            openBtn.Click += delegate { OpenLauncher(); Close(); };
            Controls.Add(openBtn);
            closeBtn = new FlatButton(T.Get("uw.close"), Look.Panel, Look.NavHot) { Size = new Size(140, 34), Location = new Point(660, 490), Visible = false };
            closeBtn.Click += delegate { Close(); };
            Controls.Add(closeBtn);
            foreach (var bt in new[] { detailsBtn, openBtn, closeBtn }) bt.Font = UF(10f, FontStyle.Regular);

            tick.Interval = 40;
            tick.Tick += delegate { OnTick(); };
            Shown += delegate { Start(); };
        }

        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }

        // Photo Mode saves to hdd0\game\<disc>\USRDIR\photo: the newest pictures first.
        void FindPhotos()
        {
            try
            {
                var found = new List<FileInfo>();
                var games = Path.Combine(P.Gt5, "hdd0", "game");
                if (Directory.Exists(games))
                    foreach (var d in Directory.GetDirectories(games))
                    {
                        var ph = Path.Combine(d, "USRDIR", "photo");
                        if (!Directory.Exists(ph)) continue;
                        foreach (var f in new DirectoryInfo(ph).GetFiles("*.jpg"))
                            if (!f.Name.EndsWith("_t.jpg", StringComparison.OrdinalIgnoreCase)) found.Add(f);   // not the thumbnails
                    }
                found.Sort(delegate(FileInfo a, FileInfo b) { return b.LastWriteTimeUtc.CompareTo(a.LastWriteTimeUtc); });
                for (int i = 0; i < found.Count && i < 40; i++) photos.Add(found[i].FullName);
            }
            catch { }
        }

        void NextPhoto()
        {
            for (int tries = 0; tries < photos.Count; tries++)
            {
                string p = photos[photoIdx % photos.Count]; photoIdx++;
                try
                {
                    var img = Image.FromStream(new MemoryStream(File.ReadAllBytes(p)));
                    if (bg != null) bg.Dispose();
                    bg = img;
                    return;
                }
                catch { }
            }
        }

        void Start()
        {
            if (!File.Exists(P.Update)) { Fail(T.Get("upd.nogit")); return; }
            try
            {
                Directory.CreateDirectory(P.Logs);
                string lp = Path.Combine(P.Logs, "update.log");
                try { if (File.Exists(lp)) File.Copy(lp, Path.Combine(P.Logs, "update.prev.log"), true); } catch { }
                log = new StreamWriter(lp, false, new UTF8Encoding(false));
                log.AutoFlush = true;
                log.WriteLine("update window " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss") + ", in " + P.Root);
            }
            catch { log = null; }
            var a = new StringBuilder("-NoProfile -NonInteractive -ExecutionPolicy Bypass -File \"" + P.Update + "\"");
            foreach (var x in updArgs) a.Append(" \"" + x.Replace("\"", "") + "\"");
            var psi = new ProcessStartInfo("powershell.exe", a.ToString());
            psi.WorkingDirectory = P.Root;
            psi.UseShellExecute = false; psi.CreateNoWindow = true;
            psi.RedirectStandardOutput = true; psi.RedirectStandardError = true; psi.RedirectStandardInput = true;
            psi.StandardOutputEncoding = Encoding.UTF8; psi.StandardErrorEncoding = Encoding.UTF8;
            psi.EnvironmentVariables["GIT_TERMINAL_PROMPT"] = "0";
            try
            {
                proc = new Process { StartInfo = psi };
                proc.OutputDataReceived += Got;
                proc.ErrorDataReceived += Got;
                proc.Start();
                // Below normal, and so is everything it starts (git, the compiler): the PC stays usable meanwhile.
                try { proc.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }
                proc.StandardInput.Close();
                proc.BeginOutputReadLine(); proc.BeginErrorReadLine();
            }
            catch (Exception e) { Fail(e.Message); return; }
            tick.Start();
        }

        void Got(object s, DataReceivedEventArgs e)
        {
            if (e.Data == null) return;
            lock (qlock) queue.Add(e.Data);
        }

        void Step(double l, double h, string text, double expect)
        {
            lo = Math.Max(l, shown); hi = Math.Max(h, lo); step = text; sub = ""; secs = expect; addPrev = null;
            within = 0; counted = false; stepT0 = DateTime.Now;
        }

        void Line(string l)
        {
            if (log != null) { try { log.WriteLine(l); } catch { } }
            tail.Add(l); if (tail.Count > 1500) tail.RemoveRange(0, 300); tailChanged = true;
            // The script's own lines are read for the steps, never shown under the bar (Details has them all).
            string t = l.Trim();
            Match m = NinjaLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (n >= of) { Step(0.97, 0.995, T.Get("uw.finish"), 15); return; }
                    if (!counted) { counted = true; stepT0 = DateTime.Now; }
                    within = n / of;
                    sub = string.Format(T.Get("uw.files"), n, of);
                }
                return;
            }
            // The parts update.ps1 builds with the game or next to it (GT5\scripts\addon_common.ps1: "GT5_ADD phase
            // percent words"): shown as what the step is doing, then the step's own words come back.
            m = AddProgress.Match(t);
            if (m.Success)
            {
                string ph = m.Groups[1].Value;
                if (ph == "start") { addPrev = step; step = string.Format(T.Get("uw.addon"), m.Groups[3].Value.Trim()); sub = ""; }
                else if (ph == "done" || ph == "skip" || ph == "fail") { if (addPrev != null) step = addPrev; addPrev = null; sub = ""; }
                else if (addPrev != null && m.Groups[2].Value != "-") sub = m.Groups[2].Value + "%";
                return;
            }
            // The shaders, made again for the new version before the game starts: "Preparing shaders 1,234 of 9,876".
            m = ShaderLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (step != T.Get("uw.shaders")) { Step(0.97, 0.995, T.Get("uw.shaders"), 60); counted = true; }
                    within = Math.Min(1, n / of);
                    sub = string.Format(T.Get("uw.shcount"), n, of);
                }
                return;
            }
            m = SwitchLine.Match(t);
            if (m.Success) { label = m.Groups[2].Value.Trim(); Step(0.02, 0.08, T.Get("uw.fetch"), 15); return; }
            if (t.StartsWith("Reinstalling ")) { label = t.Substring(13).Trim(); Step(0.02, 0.08, T.Get("uw.fetch"), 15); return; }
            if (t.StartsWith("Already on ")) { upToDate = true; return; }
            if (t.StartsWith("ps3recomp:")) { Step(0.08, 0.12, T.Get("uw.prep"), 40); return; }
            if (t.StartsWith("Re-lifting")) { relifted = true; Step(0.12, 0.55, T.Get("uw.relift"), 600); return; }
            if (t.StartsWith("Building (only what changed)")) { Step(relifted ? 0.55 : 0.12, 0.97, T.Get("uw.build"), 300); return; }
            if (t.StartsWith("The build stopped. Trying again")) { counted = false; return; }   // a retry is Details' business
            if (t.StartsWith("update: ")) { failMsg = t.Substring(8); return; }
        }

        void OnTick()
        {
            List<string> got = null;
            lock (qlock) { if (queue.Count > 0) { got = new List<string>(queue); queue.Clear(); } }
            if (got != null) foreach (var l in got) Line(l);

            if (!finished && proc != null && proc.HasExited)
            {
                // The last lines arrive just after the exit.
                if (exitSeen == DateTime.MinValue) exitSeen = DateTime.Now;
                else if ((DateTime.Now - exitSeen).TotalSeconds > 1.5) Finish(proc.ExitCode);
            }
            if (!finished && !counted)
            {
                double el = (DateTime.Now - stepT0).TotalSeconds;
                within = Math.Min(0.95, 1 - Math.Exp(-el / Math.Max(1, secs)));
            }
            double target = finished && !failed ? 1.0 : lo + (hi - lo) * within;
            if (target > shown) { double d = (target - shown) * 0.12; shown += Math.Max(d, Math.Min(0.0005, target - shown)); }
            wheel += finished ? 0 : (float)(4 + 40 * Math.Max(0, target - shown) * 50);
            if (photos.Count > 1 && (DateTime.Now - photoT).TotalSeconds > 9) { photoT = DateTime.Now; NextPhoto(); }
            if (details.Visible && tailChanged) RefreshDetails();
            if (finished && !failed && !opened && (DateTime.Now - doneAt).TotalSeconds > 2.5)
            {
                opened = true; OpenLauncher(); Close(); return;
            }
            Invalidate();
        }

        void Finish(int code)
        {
            finished = true; doneAt = DateTime.Now;
            if (log != null) { try { log.WriteLine("update.ps1 ended with exit code " + code); } catch { } }
            if (code != 0)
            {
                // update.ps1's own words ("update: close the game first") are for the log; the window says it plainly.
                string f = failMsg.ToLowerInvariant();
                Fail(T.Get(f.Contains("close the game") ? "uw.f.game" : f.Contains("couldn't reach") || f.Contains("couldn't clone") ? "uw.f.net" : "uw.f.other"));
                return;
            }
            within = 1; shown = Math.Max(shown, 0.999);
            step = modsOnly ? T.Get("uw.mdone") : upToDate ? T.Get("uw.uptodate") : label != "" ? string.Format(T.Get("uw.done"), label) : T.Get("uw.donegen");
            sub = T.Get("uw.opening");
        }

        // Segoe UI has no Chinese: Windows then mixes fonts character by character.
        static Font UF(float size, FontStyle st) { return Look.F(size, st); }

        void Fail(string why)
        {
            finished = true; failed = true;
            step = T.Get("uw.failed");
            sub = why.Length > 0 ? char.ToUpperInvariant(why[0]) + why.Substring(1) : why;
            raw = T.Get("uw.log");
            openBtn.Visible = File.Exists(relaunch);
            closeBtn.Visible = true;
            ShowDetails(true);
            Invalidate();
        }

        void ShowDetails(bool on)
        {
            details.Visible = on;
            detailsBtn.Text = T.Get(on ? "uw.hide" : "uw.details");
            if (on) RefreshDetails();
        }

        void RefreshDetails()
        {
            tailChanged = false;
            details.Text = string.Join("\r\n", tail.ToArray());
            details.SelectionStart = details.TextLength; details.ScrollToCaret();
        }

        void OpenLauncher()
        {
            try
            {
                if (!File.Exists(relaunch)) return;
                var psi = new ProcessStartInfo(relaunch) { WorkingDirectory = P.Root, UseShellExecute = true };
                Process.Start(psi);
            }
            catch { }
        }

        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (!finished && proc != null && !proc.HasExited && e.CloseReason == CloseReason.UserClosing)
            {
                if (MessageBox.Show(this, T.Get("uw.stop"), T.Get("uw.title"), MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes)
                { e.Cancel = true; return; }
                try
                {
                    // update.ps1 and everything it started (git, the build).
                    var k = new ProcessStartInfo("taskkill.exe", "/T /F /PID " + proc.Id) { CreateNoWindow = true, UseShellExecute = false };
                    Process.Start(k).WaitForExit(5000);
                }
                catch { }
                if (log != null) { try { log.WriteLine("stopped from the update window"); } catch { } }
            }
            tick.Stop();
            if (log != null) { try { log.Dispose(); } catch { } log = null; }
            base.OnFormClosing(e);
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.TextRenderingHint = System.Drawing.Text.TextRenderingHint.ClearTypeGridFit;
            int W = ClientSize.Width, H = ClientSize.Height;
            // The picture, filling the window.
            if (bg != null)
            {
                float s = Math.Max((float)W / bg.Width, (float)H / bg.Height);
                float iw = bg.Width * s, ih = bg.Height * s;
                g.InterpolationMode = InterpolationMode.HighQualityBilinear;
                g.DrawImage(bg, (W - iw) / 2, (H - ih) / 2, iw, ih);
            }
            else
            {
                using (var b = new LinearGradientBrush(new Rectangle(0, 0, W, H), Color.FromArgb(28, 32, 44), Look.Bg, 90f)) g.FillRectangle(b, 0, 0, W, H);
                if (logo != null && !details.Visible)
                {
                    float lw = 480, lh = lw * logo.Height / logo.Width;
                    g.DrawImage(logo, (W - lw) / 2, 70, lw, lh);
                }
            }
            // A dark band at the bottom for the text.
            var band = new Rectangle(0, H - 210, W, 210);
            using (var b = new LinearGradientBrush(band, Color.FromArgb(0, 8, 9, 12), Color.FromArgb(235, 8, 9, 12), 90f))
                g.FillRectangle(b, band.X, band.Y + 1, band.Width, band.Height);

            using (var f = UF(9.5f, FontStyle.Bold))
            using (var br = new SolidBrush(Color.FromArgb(200, Look.Text)))
                if (!details.Visible) g.DrawString(T.Get(modsOnly ? "uw.mtitle" : "uw.title").ToUpperInvariant(), f, br, 24, 20);

            // The step, its detail and the time so far.
            using (var f = UF(15f, FontStyle.Bold))
            using (var br = new SolidBrush(failed ? Look.AccentHot : Look.Text))
                g.DrawString(step, f, br, 22, H - 190);
            using (var f = UF(10f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Text))
                g.DrawString(sub, f, br, new RectangleF(24, H - 156, W - 48, 20), new StringFormat { Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap });
            var el = DateTime.Now - t0;
            string right = (finished ? "" : ((int)(shown * 100)).ToString(CultureInfo.InvariantCulture) + "%   ") +
                           string.Format(CultureInfo.InvariantCulture, "{0}:{1:00}", (int)el.TotalMinutes, el.Seconds);
            using (var f = UF(10f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Dim))
            {
                var sz = g.MeasureString(right, f);
                g.DrawString(right, f, br, W - 24 - sz.Width, H - 184);
            }

            // The road and the car.
            float rx = 24, rw = W - 48, ry = H - 92, rh = 10;
            using (var b = new SolidBrush(Color.FromArgb(200, 40, 44, 56))) FillRound(g, b, rx, ry, rw, rh);
            float carLen = 66, x = rx + carLen + (float)shown * (rw - carLen);
            using (var b = new LinearGradientBrush(new RectangleF(rx, ry, rw, rh), Look.Blue, Color.FromArgb(120, 190, 255), 0f))
                if (x - rx > 4) FillRound(g, b, rx, ry, x - rx - 6, rh);
            using (var pen = new Pen(Color.FromArgb(110, 255, 255, 255), 2f) { DashPattern = new float[] { 6f, 6f } })
                g.DrawLine(pen, x + 8, ry + rh / 2, rx + rw - 4, ry + rh / 2);
            DrawCar(g, x, ry, failed ? Look.Dim : Look.Accent);

            using (var f = UF(8.5f, FontStyle.Regular))
            using (var br = new SolidBrush(Look.Dim))
                g.DrawString(raw, f, br, new RectangleF(24, H - 70, W - 48 - 290, 18), new StringFormat { Trimming = StringTrimming.EllipsisCharacter, FormatFlags = StringFormatFlags.NoWrap });
        }

        static void FillRound(Graphics g, Brush b, float x, float y, float w, float h)
        {
            if (w < h) w = h;
            using (var p = new GraphicsPath())
            {
                p.AddArc(x, y, h, h, 90, 180);
                p.AddArc(x + w - h, y, h, h, 270, 180);
                p.CloseFigure();
                g.FillPath(b, p);
            }
        }

        // A low coupe seen from the side, its nose at x, its wheels on the road at y.
        void DrawCar(Graphics g, float x, float y, Color body)
        {
            float b = y - 1;
            using (var p = new GraphicsPath())
            {
                p.AddBezier(x - 66, b - 6, x - 66, b - 13, x - 60, b - 15, x - 50, b - 16);
                p.AddBezier(x - 50, b - 16, x - 42, b - 26, x - 26, b - 27, x - 16, b - 17);
                p.AddBezier(x - 16, b - 17, x - 6, b - 16, x, b - 12, x, b - 7);
                p.AddLine(x, b - 7, x - 2, b - 3);
                p.AddLine(x - 2, b - 3, x - 64, b - 3);
                p.CloseFigure();
                using (var br = new SolidBrush(body)) g.FillPath(br, p);
            }
            using (var p = new GraphicsPath())   // the side window
            {
                p.AddBezier(x - 46, b - 17, x - 40, b - 24, x - 28, b - 25, x - 21, b - 18);
                p.AddLine(x - 21, b - 18, x - 46, b - 17);
                p.CloseFigure();
                using (var br = new SolidBrush(Color.FromArgb(220, 20, 24, 34))) g.FillPath(br, p);
            }
            foreach (float wx in new[] { x - 52, x - 15 })
            {
                using (var br = new SolidBrush(Color.FromArgb(18, 18, 22))) g.FillEllipse(br, wx - 6.5f, b - 9, 13, 13);
                using (var br = new SolidBrush(Color.FromArgb(170, 176, 190))) g.FillEllipse(br, wx - 3.5f, b - 6, 7, 7);
                using (var pen = new Pen(Color.FromArgb(18, 18, 22), 1.5f))
                {
                    double a = wheel * Math.PI / 180;
                    float dx = (float)(Math.Cos(a) * 3.5), dy = (float)(Math.Sin(a) * 3.5);
                    g.DrawLine(pen, wx - dx, b - 2.5f - dy, wx + dx, b - 2.5f + dy);
                }
            }
        }
    }

    // ---- Add-ons: rows on the Display page that add something to the game -------------------------------
    // One row each: a name, one line of small text (with an optional link), and one button: Add, or "Added" with
    // Remove beside it. It is there when all its Files exist (read again each time the page is shown and after each
    // run). Add and Remove run its script hidden, with the progress in the launcher (TaskStrip). NVIDIA DLSS is the
    // first; AMD FSR 3 frame generation (add_fsr.ps1) and DLSS Frame Generation (add_dlss.ps1 again, plus one more
    // file) are each one more Addon in LauncherForm.Addons() and their texts in T.
    class Addon
    {
        public string Id;                              // "dlss"
        public string ForKey;                          // the setting it serves (LD_AA): greyed with that setting's row
        public string NameKey;                         // the row's label
        public string NoteKey, NoteAddedKey;           // the small line before and after adding; [[...]] is the link
        public string Link;                            // where that link goes (null: no link)
        public string Script;                          // its script in GT5\scripts
        public string[] AddArgs, RemoveArgs;           // the script's arguments for Add and for Remove
        public string[] Files;                         // all there = added
        public string AddTitleKey, RemoveTitleKey;     // the strip's title while it runs
        public string RemoveAskKey, RemoveTextKey;     // the one question before Remove
        public string AddedKey, NotAddedKey, RemovedKey, NotRemovedKey;   // the status line afterwards
        public string FirstKey;                        // the status line when a choice that needs it is picked
        public string Log;                             // GT5\logs\<Log>.log (Remove: <Log>-remove.log)
        public string WatchPath, CleanOnStop;          // see HelperJob
        public bool Present()
        {
            foreach (var f in Files) if (!File.Exists(f)) return false;
            return true;
        }
    }

    // ---- Helpers: scripts run with no window, their progress inside the launcher ---------------------------
    // One helper run: the script, its arguments, and how the launcher tells that it worked. The add-ons, Vulkan,
    // joining GT.VOL and installing .pkg files are each one of these, run and shown by the TaskStrip.
    class HelperJob
    {
        public string TitleKey;                        // a few plain words: "Adding NVIDIA DLSS"
        public string StartKey = "st.start";           // what the strip says before the script says more
        public string Script;                          // the .ps1
        public List<string> Args = new List<string>();
        public Dictionary<string, string> Env = new Dictionary<string, string>();
        public string[] DoneFiles;                     // all there at the end: it worked (null: exit code 0 says so)
        public bool DoneWhenGone;                      // a removal: it worked when none of DoneFiles is left
        public string Log;                             // GT5\logs\<Log>.log
        public string DoneKey;                         // the sentence after "Done."
        public string WatchPath;                       // a folder or file that grows while it downloads or joins: its size is the figure
        public long WatchTotal;                        // that size when it's finished, if known (then the bar follows it)
        public string CleanOnStop;                     // deleted when Cancel stops it while it downloads (a half fetch would stop the next try)
        public bool AutoHide = true;                   // the strip goes away by itself a few seconds after "Done."
        public Func<string, bool, string> Explain;     // (an output line, it worked) -> the text key for the end, or null
        public Action<bool> Ended;                     // on the window's thread, once the end is shown
    }

    // A script run by powershell.exe with no window at all: CreateNoWindow, its output and errors read on two threads
    // (the window never waits for it), stdin closed so nothing can wait for a key, and the whole process tree in a job
    // object, so Cancel ends all of it (git, cmake, the compiler) and so does the launcher closing or crashing.
    class HelperProcess
    {
        [StructLayout(LayoutKind.Sequential)]
        struct BasicLimits
        {
            public long PerProcessUserTimeLimit, PerJobUserTimeLimit; public uint LimitFlags;
            public UIntPtr MinimumWorkingSetSize, MaximumWorkingSetSize; public uint ActiveProcessLimit;
            public UIntPtr Affinity; public uint PriorityClass, SchedulingClass;
        }
        [StructLayout(LayoutKind.Sequential)]
        struct IoCounters { public ulong ReadOps, WriteOps, OtherOps, ReadBytes, WriteBytes, OtherBytes; }
        [StructLayout(LayoutKind.Sequential)]
        struct ExtendedLimits
        {
            public BasicLimits Basic; public IoCounters Io;
            public UIntPtr ProcessMemoryLimit, JobMemoryLimit, PeakProcessMemoryUsed, PeakJobMemoryUsed;
        }
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern IntPtr CreateJobObject(IntPtr attrs, string name);
        [DllImport("kernel32.dll")] static extern bool SetInformationJobObject(IntPtr job, int infoClass, ref ExtendedLimits info, int size);
        [DllImport("kernel32.dll")] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
        [DllImport("kernel32.dll")] static extern bool TerminateJobObject(IntPtr job, uint code);
        [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);

        // Kind 0: a line. 1: text ended by a lone \r (a progress line that the next one writes over, as in a console).
        // 2: that \r was followed by \n after all, so the text before it was a whole line.
        public struct Item { public int Stream, Kind; public string Text; }
        Process proc;
        IntPtr job = IntPtr.Zero;
        readonly object qlock = new object();
        List<Item> queue = new List<Item>();
        int open;
        DateTime exitSeen = DateTime.MinValue;

        public int Id { get { try { return proc.Id; } catch { return 0; } } }

        // One argument as the command line takes it (quotes, and backslashes before a quote or the end doubled).
        public static string Quote(string a)
        {
            if (a.Length > 0 && a.IndexOfAny(new[] { ' ', '\t', '"' }) < 0) return a;
            var sb = new StringBuilder("\"");
            int bs = 0;
            foreach (char c in a)
            {
                if (c == '\\') { bs++; continue; }
                if (c == '"') { sb.Append('\\', bs * 2 + 1); sb.Append('"'); bs = 0; continue; }
                sb.Append('\\', bs); bs = 0; sb.Append(c);
            }
            sb.Append('\\', bs * 2); sb.Append('"');
            return sb.ToString();
        }

        public string CommandLine(string script, IList<string> args)
        {
            var a = new StringBuilder("-NoProfile -NonInteractive -ExecutionPolicy Bypass -File " + Quote(script));
            foreach (var x in args) a.Append(' ').Append(Quote(x));
            return a.ToString();
        }

        // Throws when powershell.exe can't be started.
        public void Start(string script, IList<string> args, string dir, IDictionary<string, string> env)
        {
            var psi = new ProcessStartInfo("powershell.exe", CommandLine(script, args));
            psi.WorkingDirectory = dir;
            psi.UseShellExecute = false; psi.CreateNoWindow = true; psi.WindowStyle = ProcessWindowStyle.Hidden;
            psi.RedirectStandardOutput = true; psi.RedirectStandardError = true; psi.RedirectStandardInput = true;
            psi.StandardOutputEncoding = Encoding.UTF8; psi.StandardErrorEncoding = Encoding.UTF8;
            psi.EnvironmentVariables["GIT_TERMINAL_PROMPT"] = "0";   // git never waits for a password
            psi.EnvironmentVariables["GCM_INTERACTIVE"] = "never";   // nor opens a sign-in window
            if (env != null) foreach (var kv in env) psi.EnvironmentVariables[kv.Key] = kv.Value;
            proc = new Process { StartInfo = psi };
            proc.Start();
            // Below normal, inherited by what it starts (git, the compiler): the PC stays usable while it builds.
            try { proc.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }
            try
            {
                job = CreateJobObject(IntPtr.Zero, null);
                var info = new ExtendedLimits();
                info.Basic.LimitFlags = 0x2000;   // JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
                if (job != IntPtr.Zero && !(SetInformationJobObject(job, 9, ref info, Marshal.SizeOf(typeof(ExtendedLimits))) &&
                                            AssignProcessToJobObject(job, proc.Handle)))
                { CloseHandle(job); job = IntPtr.Zero; }
            }
            catch { job = IntPtr.Zero; }
            try { proc.StandardInput.Close(); } catch { }
            open = 2;
            Read(proc.StandardOutput, 0);
            Read(proc.StandardError, 1);
        }

        void Read(StreamReader r, int stream)
        {
            var th = new Thread(delegate ()
            {
                var buf = new char[4096];
                var sb = new StringBuilder();
                bool cr = false;
                try
                {
                    int n;
                    while ((n = r.Read(buf, 0, buf.Length)) > 0)
                        for (int i = 0; i < n; i++)
                        {
                            char c = buf[i];
                            if (cr) { cr = false; if (c == '\n') { Post(stream, 2, ""); continue; } }
                            if (c == '\r') { Post(stream, 1, sb.ToString()); sb.Length = 0; cr = true; }
                            else if (c == '\n') { Post(stream, 0, sb.ToString()); sb.Length = 0; }
                            else sb.Append(c);
                        }
                }
                catch { }
                if (sb.Length > 0) Post(stream, 0, sb.ToString());
                Interlocked.Decrement(ref open);
            });
            th.IsBackground = true;
            th.Start();
        }

        void Post(int s, int k, string t) { lock (qlock) queue.Add(new Item { Stream = s, Kind = k, Text = t }); }

        public List<Item> Take()
        {
            lock (qlock) { var q = queue; queue = new List<Item>(); return q; }
        }

        // Over: the script has exited and all its output is read (or 3 s after the exit, if something it left
        // behind still holds the pipe).
        public bool Ended
        {
            get
            {
                if (proc == null) return true;
                bool exited;
                try { exited = proc.HasExited; } catch { exited = true; }
                if (!exited) return false;
                if (exitSeen == DateTime.MinValue) exitSeen = DateTime.Now;
                return Thread.VolatileRead(ref open) <= 0 || (DateTime.Now - exitSeen).TotalSeconds > 3;
            }
        }

        public int ExitCode { get { try { return proc.ExitCode; } catch { return -1; } } }

        // Ends the script and everything it started.
        public void Stop()
        {
            if (job != IntPtr.Zero && TerminateJobObject(job, 1)) return;
            try
            {
                var k = new ProcessStartInfo("taskkill.exe", "/T /F /PID " + proc.Id) { CreateNoWindow = true, UseShellExecute = false };
                Process.Start(k).WaitForExit(5000);
            }
            catch { }
            try { if (!proc.HasExited) proc.Kill(); } catch { }
        }

        public void Close()
        {
            if (job != IntPtr.Zero) { CloseHandle(job); job = IntPtr.Zero; }
            try { proc.Dispose(); } catch { }
        }
    }

    // ---- The task strip: questions and progress inside the launcher ---------------------------------------
    // Before, the helpers (DLSS, Vulkan, joining GT.VOL, .pkg files) opened console windows over the launcher, with
    // their own questions in them. Now they run with no window and this strip shows them, docked at the bottom of the
    // page area: on every page, so the rest of the launcher stays usable while one runs. It asks (a question with two
    // buttons), runs one HelperJob at a time, says in a few plain words what is happening with a bar that shows a
    // real figure when the output has one (git's percentages, the build's [n/m], bytes of a download or a joined file;
    // a moving bar when not), has the full text under Details and in GT5\logs\<name>.log, and Cancel. It ends with
    // "Done." or one sentence of what went wrong, and "Open the log". A strip rather than a window of its own: it can't
    // be lost behind the launcher or pop up over the game, and a long build doesn't hold the rest of the launcher.
    class TaskStrip : Panel
    {
        enum Mode { Hidden, Ask, Note, Run, End, Confirm }
        static readonly Regex GitLine = new Regex(@"^(remote:\s*)?(Receiving objects|Resolving deltas|Updating files|Checking out files|Counting objects|Compressing objects|Enumerating objects|Unpacking objects):\s+(\d+)%");
        static readonly Regex GitSize = new Regex(@",\s*([\d.]+)\s*(KiB|MiB|GiB)");
        static readonly Regex NinjaLine = new Regex(@"^\[(\d+)/(\d+)\]");
        static readonly Regex BytesLine = new Regex(@"([\d.]+)\s*(MB|MiB)\s*(?:of|/)\s*([\d.]+)\s*(MB|MiB)", RegexOptions.IgnoreCase);
        static readonly Regex AddProgress = new Regex(@"^GT5_ADD (\w+) (\d+|-) ?(.*)$");
        bool addFmt;       // the script prints GT5_ADD lines: they lead the bar
        string addEnd;     // the words of its last "fail" or "skip" line
        const int Pad = 16;

        public string Logs, Gt5;   // GT5\logs, and the folder the scripts run in
        Mode mode = Mode.Hidden;
        HelperJob job;
        HelperProcess hp;
        string titleKey = "", textKey = "", headKey = "", phase = "st.start", figure = "";
        bool ok, stopped, cleaning;
        double pct = -1, watchPct = -1, shown;
        float marquee;
        DateTime t0, endAt;
        readonly List<string> lines = new List<string>();
        readonly string[] live = new string[2];
        bool linesChanged;
        DateTime detailsT;
        StreamWriter log;
        string logPath;
        Action yes, no, onStopped;
        long watched = -1;
        bool[] watchAlive;
        readonly FlatButton[] btn = new FlatButton[3];
        readonly Action[] act = new Action[3];
        readonly TextBox details;
        readonly System.Windows.Forms.Timer tick = new System.Windows.Forms.Timer();
        readonly Font fTitle = Look.F(10.5f, FontStyle.Bold), fText = Look.F(9.5f, FontStyle.Regular), fBold = Look.F(9.5f, FontStyle.Bold);
        int textY = 40, textH = 20, headW;

        public TaskStrip()
        {
            Dock = DockStyle.Bottom; Visible = false; BackColor = Look.Panel; DoubleBuffered = true;
            for (int i = 0; i < btn.Length; i++)
            {
                int k = i;
                btn[i] = new FlatButton("", Look.NavHot, Look.NavHot) { Height = 30, Visible = false };
                btn[i].Click += delegate { if (act[k] != null) act[k](); };
                Controls.Add(btn[i]);
            }
            details = new TextBox
            {
                Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, WordWrap = true, Visible = false,
                BackColor = Color.FromArgb(10, 11, 15), ForeColor = Look.Dim, BorderStyle = BorderStyle.None, Font = new Font("Consolas", 9f)
            };
            Controls.Add(details);
            tick.Interval = 40;
            tick.Tick += delegate { OnTick(); };
            Resize += delegate { Arrange(); };
        }

        public TextBox Details { get { return details; } }
        // A script runs (or its partial download is being removed): nothing else can start meanwhile.
        public bool Busy { get { return mode == Mode.Run || mode == Mode.Confirm || cleaning; } }
        public string Showing { get { return mode.ToString(); } }

        // A question with two buttons; nothing runs until the first is pressed. A question still open is answered
        // with its second button first.
        public bool Ask(string title, string text, string yesKey, string noKey, Action onYes, Action onNo)
        {
            if (Busy) return false;
            DropAsk();
            mode = Mode.Ask; titleKey = title; textKey = text; yes = onYes; no = onNo;
            Buttons(new[] { yesKey, noKey }, new[] { 1, 0 }, new Action[] {
                delegate { var y = yes; yes = null; no = null; Close2(); if (y != null) y(); },
                delegate { var n = no; yes = null; no = null; Close2(); if (n != null) n(); } });
            Open();
            return true;
        }

        // One calm sentence and Close (nothing was started: the game is running, say).
        public void Note(string title, string sentence)
        {
            if (Busy) return;
            DropAsk();
            mode = Mode.Note; titleKey = title; textKey = sentence;
            Buttons(new[] { "uw.close" }, new[] { 0 }, new Action[] { Close2 });
            Open();
        }

        void DropAsk()
        {
            if (mode != Mode.Ask) return;
            var n = no; yes = null; no = null;
            if (n != null) n();
        }

        public bool Run(HelperJob j)
        {
            if (Busy) return false;
            DropAsk();
            job = j; mode = Mode.Run; titleKey = j.TitleKey; phase = j.StartKey; figure = "";
            pct = -1; watchPct = -1; shown = 0; stopped = false; ok = false; onStopped = null; addFmt = false; addEnd = null;
            lines.Clear(); live[0] = live[1] = null; linesChanged = true; watched = -1; t0 = DateTime.Now;
            RunButtons();
            StartLog();
            hp = new HelperProcess();
            if (log != null) { try { log.WriteLine("powershell.exe " + hp.CommandLine(j.Script, j.Args)); } catch { } }
            try { hp.Start(j.Script, j.Args, Gt5, j.Env); }
            catch (Exception e)
            {
                hp = null;
                AddLine("powershell.exe could not be started: " + e.Message);
                Open();
                End(false, "st.failed", "fail.start");
                return true;
            }
            if (j.WatchPath != null) StartWatch(j.WatchPath);
            Open();
            return true;
        }

        void RunButtons()
        {
            Buttons(new[] { details.Visible ? "uw.hide" : "uw.details", "st.cancel" }, new[] { 0, 0 }, new Action[] { ToggleDetails, Cancel });
        }

        // The launcher is closing while a script runs: ask here, in the strip.
        public void AskClose(Action closeNow)
        {
            if (!Busy) { closeNow(); return; }
            if (mode == Mode.Confirm) return;
            mode = Mode.Confirm; textKey = "st.closeask";
            Buttons(new[] { "st.stopclose", "st.keepgoing" }, new[] { 2, 0 }, new Action[] {
                delegate { mode = Mode.Run; RunButtons(); onStopped = closeNow; Cancel(); Arrange(); Invalidate(); },
                delegate { mode = Mode.Run; RunButtons(); Arrange(); Invalidate(); } });
            Open();
        }

        // The launcher closes for another reason (Windows shutting down): end the script and all it started.
        public void Kill() { if (hp != null) hp.Stop(); }

        void Cancel()
        {
            if (hp == null || stopped) return;
            stopped = true;
            btn[1].Enabled = false;
            AddLine("[launcher] stopped by the player");
            hp.Stop();
            Invalidate();
        }

        void Open()
        {
            Visible = true;
            Arrange();
            Invalidate();
            tick.Start();
        }

        // Hides the strip (not while something runs).
        public void Close2()
        {
            if (Busy) return;
            mode = Mode.Hidden;
            details.Visible = false;
            Visible = false;
            tick.Stop();
        }

        // Done and shown: hide now (Play goes on after joining GT.VOL, say).
        public void HideIfDone() { if (mode == Mode.End && ok) Close2(); }

        void StartLog()
        {
            CloseLog();
            logPath = null;
            try
            {
                Directory.CreateDirectory(Logs);
                logPath = Path.Combine(Logs, job.Log + ".log");
                log = new StreamWriter(logPath, false, new UTF8Encoding(false));
                log.AutoFlush = true;
                log.WriteLine("GT5 Launcher, " + DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss", CultureInfo.InvariantCulture) + ": " + T.Get(job.TitleKey));
            }
            catch { log = null; }
        }

        void CloseLog()
        {
            if (log == null) return;
            try { log.Dispose(); } catch { }
            log = null;
        }

        void ShowLogFile()
        {
            if (logPath == null || !File.Exists(logPath)) return;
            try { Process.Start(new ProcessStartInfo(logPath) { UseShellExecute = true }); }
            catch
            {
                try { Process.Start(new ProcessStartInfo("notepad.exe", HelperProcess.Quote(logPath)) { UseShellExecute = true }); } catch { }
            }
        }

        void ToggleDetails()
        {
            details.Visible = !details.Visible;
            for (int i = 0; i < btn.Length; i++)
                if (act[i] == (Action)ToggleDetails) { btn[i].Text = T.Get(details.Visible ? "uw.hide" : "uw.details"); FitButton(btn[i]); }
            if (details.Visible) RefreshDetails();
            Arrange();
            Invalidate();
        }

        void RefreshDetails()
        {
            linesChanged = false;
            detailsT = DateTime.Now;
            var sb = new StringBuilder();
            for (int i = Math.Max(0, lines.Count - 600); i < lines.Count; i++) sb.Append(lines[i]).Append("\r\n");
            foreach (var l in live) if (l != null) sb.Append(l).Append("\r\n");
            details.Text = sb.ToString();
            details.SelectionStart = details.TextLength;
            details.ScrollToCaret();
        }

        void AddLine(string l)
        {
            lines.Add(l);
            if (lines.Count > 5000) lines.RemoveRange(0, 1000);
            if (log != null) { try { log.WriteLine(l); } catch { } }
            linesChanged = true;
        }

        void Take(HelperProcess.Item it)
        {
            int s = it.Stream;
            if (it.Kind == 1) { live[s] = it.Text; Parse(it.Text); linesChanged = true; return; }
            if (it.Kind == 2) { if (live[s] != null) { AddLine(live[s]); live[s] = null; } return; }
            live[s] = null;   // a new line over a progress line: that one is gone, as in a console
            AddLine(it.Text);
            Parse(it.Text);
        }

        void Phase(string key)
        {
            if (phase == key) return;
            phase = key; pct = -1; watchPct = -1; shown = 0; figure = "";
        }

        static string PhaseOf(string step)
        {
            string l = step.ToLowerInvariant();
            if (l.Contains("fetching") || l.Contains("download")) return "st.download";
            if (l.Contains("building gt5") || l.Contains("building the game")) return "st.buildgame";
            if (l.Contains("configure") || l.Contains("turning")) return "st.prepare";
            if (l.Contains("build")) return "st.build";
            if (l.Contains("remov")) return "st.remove";
            return "st.working";
        }

        static double Mb(double v, string unit)
        {
            return unit.StartsWith("G", StringComparison.OrdinalIgnoreCase) ? v * 1024 : unit.StartsWith("K", StringComparison.OrdinalIgnoreCase) ? v / 1024 : v;
        }

        // What the script is doing, from its own output: the "== step" lines the GT5 scripts print, git's progress,
        // the build's [n/m] count, "x MB of y MB".
        void Parse(string text)
        {
            string t = text.Trim();
            if (t.Length == 0) return;
            // The add scripts' own progress lines (GT5\scripts\addon_common.ps1): the phase, and the whole run's
            // percent, which then leads the bar (git's and the build's own figures only fill in the words).
            Match m = UpdateForm.ShaderLine.Match(t);   /* gt5.exe --prepare-shaders */
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                double of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (phase != "st.shaders") Phase("st.shaders");
                    pct = Math.Min(100, n * 100 / of);
                    figure = string.Format(T.Get("uw.shcount"), n, of);
                }
                return;
            }
            m = AddProgress.Match(t);
            if (m.Success)
            {
                addFmt = true;
                string ph = m.Groups[1].Value;
                string key = ph == "fetch" ? "st.download" : ph == "check" ? "st.prepare" : ph == "build" ? "st.build" :
                             ph == "game" ? "st.buildgame" : ph == "remove" ? "st.remove" : null;
                if (key != null && key != phase) { phase = key; figure = ""; }
                if (m.Groups[2].Value != "-") pct = Math.Min(100, double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture));
                if (ph == "fail" || ph == "skip") addEnd = m.Groups[3].Value.Trim();
                return;
            }
            if (addFmt)
            {
                m = NinjaLine.Match(t);
                if (m.Success) figure = string.Format(T.Get("uw.files"), double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture), double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture));
                return;
            }
            m = GitLine.Match(t);
            if (m.Success)
            {
                if (m.Groups[1].Length > 0) { Phase("st.download"); return; }   // the server counting: no figure yet
                string what = m.Groups[2].Value;
                Phase(what == "Receiving objects" || what == "Unpacking objects" ? "st.download" : "st.unpack");
                pct = double.Parse(m.Groups[3].Value, CultureInfo.InvariantCulture);
                Match sz = GitSize.Match(t);
                double v;
                if (sz.Success && double.TryParse(sz.Groups[1].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out v))
                    figure = string.Format(CultureInfo.InvariantCulture, "{0:0} MB", Mb(v, sz.Groups[2].Value));
                return;
            }
            m = NinjaLine.Match(t);
            if (m.Success)
            {
                double n = double.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture), of = double.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                if (of > 0)
                {
                    if (phase != "st.build" && phase != "st.buildgame") Phase("st.build");
                    pct = Math.Min(100, n * 100 / of);
                    figure = string.Format(T.Get("uw.files"), n, of);
                }
                return;
            }
            m = BytesLine.Match(t);
            if (m.Success)
            {
                double a, b;
                if (double.TryParse(m.Groups[1].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out a) &&
                    double.TryParse(m.Groups[3].Value, NumberStyles.Float, CultureInfo.InvariantCulture, out b) && b > 0)
                {
                    a = Mb(a, m.Groups[2].Value); b = Mb(b, m.Groups[4].Value);
                    pct = Math.Min(100, a * 100 / b);
                    figure = string.Format(CultureInfo.InvariantCulture, "{0:0} MB", a);
                }
                return;
            }
            if (t.StartsWith("== ")) { Phase(PhaseOf(t.Substring(3))); return; }
            if (t.StartsWith("Installing ")) { Phase("st.install"); return; }
            if (t.StartsWith("Copying ")) { Phase("st.copy"); return; }
            if (t.IndexOf("joining them", StringComparison.OrdinalIgnoreCase) >= 0) { Phase("st.join"); return; }
        }

        // The size of WatchPath, on a thread of its own once a second (a folder being downloaded into can hold
        // thousands of files).
        void StartWatch(string path)
        {
            var alive = new[] { true };
            watchAlive = alive;
            var th = new Thread(delegate ()
            {
                while (alive[0])
                {
                    Interlocked.Exchange(ref watched, SizeOf(path));
                    Thread.Sleep(1000);
                }
            });
            th.IsBackground = true;
            th.Start();
        }

        static long SizeOf(string path)
        {
            try
            {
                if (File.Exists(path)) return new FileInfo(path).Length;
                if (!Directory.Exists(path)) return -1;
                long n = 0;
                foreach (var f in Directory.GetFiles(path, "*", SearchOption.AllDirectories)) { try { n += new FileInfo(f).Length; } catch { } }
                return n;
            }
            catch { return -1; }
        }

        void OnTick()
        {
            if (hp != null)
            {
                foreach (var it in hp.Take()) Take(it);
                if (job.WatchPath != null && pct < 0 && (phase == "st.download" || phase == "st.join"))
                {
                    long w = Interlocked.Read(ref watched);
                    if (w > 0)
                    {
                        figure = string.Format(CultureInfo.InvariantCulture, "{0:0} MB", w / 1048576.0);
                        if (job.WatchTotal > 0) watchPct = Math.Min(100, w * 100.0 / job.WatchTotal);
                    }
                }
                if (hp.Ended)
                {
                    foreach (var it in hp.Take()) Take(it);
                    Finish();
                }
            }
            double bar = pct >= 0 ? pct : watchPct;
            if (bar >= 0) shown += (bar / 100.0 - shown) * 0.2;
            else marquee = (marquee + 0.01f) % 1.3f;
            if (details.Visible && linesChanged && (DateTime.Now - detailsT).TotalMilliseconds > 250) RefreshDetails();
            if (mode == Mode.End && ok && job != null && job.AutoHide && !details.Visible && (DateTime.Now - endAt).TotalSeconds > 6 &&
                !RectangleToScreen(ClientRectangle).Contains(Cursor.Position))
                Close2();
            if (mode == Mode.Run || mode == Mode.Confirm) Invalidate();
        }

        void Finish()
        {
            if (watchAlive != null) watchAlive[0] = false;
            for (int s = 0; s < 2; s++) if (live[s] != null) { AddLine(live[s]); live[s] = null; }
            int code = hp.ExitCode;
            hp.Close();
            hp = null;
            AddLine("[launcher] the script ended with exit code " + code + (stopped ? " (stopped)" : ""));
            bool worked;
            if (job.DoneFiles != null)
            {
                int there = 0;
                foreach (var f in job.DoneFiles) if (File.Exists(f)) there++;
                worked = job.DoneWhenGone ? there == 0 : there == job.DoneFiles.Length;
            }
            else worked = code == 0;
            if (worked) { End(true, "st.done", Explained(true) ?? job.DoneKey); return; }
            if (!stopped) { End(false, "st.failed", Explained(false) ?? ByPhase()); return; }
            // Stopped while downloading: what was half fetched goes, so the next try starts clean.
            string clean = job.CleanOnStop;
            if (clean == null || phase != "st.download" || !Inside(clean, Gt5)) { End(false, "st.stopped", "st.again"); return; }
            cleaning = true;
            AddLine("[launcher] removing the part-downloaded " + clean);
            var th = new Thread(delegate ()
            {
                DeleteTree(clean);
                try { BeginInvoke((MethodInvoker)delegate { cleaning = false; End(false, "st.stopped", "st.again"); }); } catch { }
            });
            th.IsBackground = true;
            th.Start();
        }

        static bool Inside(string path, string root)
        {
            try
            {
                string p = Path.GetFullPath(path).TrimEnd('\\'), r = Path.GetFullPath(root).TrimEnd('\\') + "\\";
                return p.StartsWith(r, StringComparison.OrdinalIgnoreCase);
            }
            catch { return false; }
        }

        // git leaves its files read-only, which Directory.Delete won't remove; a process that was just ended can
        // hold a file a moment longer.
        static void DeleteTree(string dir)
        {
            for (int tries = 0; tries < 6 && Directory.Exists(dir); tries++)
            {
                try
                {
                    foreach (var f in Directory.GetFiles(dir, "*", SearchOption.AllDirectories)) { try { File.SetAttributes(f, FileAttributes.Normal); } catch { } }
                    Directory.Delete(dir, true);
                }
                catch { Thread.Sleep(500); }
            }
        }

        // The sentence for the end: the job's own reading of the output first, then what the GT5 scripts say
        // when they stop (in their own words, which stay in Details and the log).
        string Explained(bool worked)
        {
            int from = Math.Max(0, lines.Count - 60);
            if (job.Explain != null)
            {
                if (worked) { for (int i = from; i < lines.Count; i++) { string k = job.Explain(lines[i].Trim(), true); if (k != null) return k; } }
                else for (int i = lines.Count - 1; i >= from; i--) { string k = job.Explain(lines[i].Trim(), false); if (k != null) return k; }
            }
            if (worked) return null;
            // The add scripts say why in their last GT5_ADD line (addon_common.ps1).
            switch (addEnd ?? "")
            {
                case "Game running": return "fail.game";
                case "No internet": return "fail.net";
                case "Update first": return "fail.update";
                case "No game build": return "fail.notbuilt";
                case "No compiler": return "fail.tools";
                case "Build failed": return "fail.build";
                case "No NVIDIA RTX card": return "fail.nonvidia";
            }
            for (int i = lines.Count - 1; i >= from; i--)
            {
                string l = lines[i];
                if (Has(l, "The game is running")) return "fail.game";
                if (Has(l, "internet connection") || Has(l, "Could not resolve host") || Has(l, "unable to access") || Has(l, "Failed to connect")) return "fail.net";
                if (Has(l, "update first")) return "fail.update";
                if (Has(l, "no game build")) return "fail.notbuilt";
                if (Has(l, "set up the compiler") || Has(l, "find clang-cl")) return "fail.tools";
                if (Has(l, "Free some space") || Has(l, "not enough space")) return "fail.space";
                if (Has(l, "No NVIDIA graphics card")) return "fail.nonvidia";
            }
            return null;
        }

        static bool Has(string l, string what) { return l.IndexOf(what, StringComparison.OrdinalIgnoreCase) >= 0; }

        string ByPhase()
        {
            if (phase == "st.download") return "fail.net";
            if (phase == "st.build" || phase == "st.buildgame" || phase == "st.prepare") return "fail.build";
            return "fail.other";
        }

        void End(bool good, string head, string sentence)
        {
            CloseLog();
            mode = Mode.End; ok = good; headKey = head; textKey = sentence; endAt = DateTime.Now;
            if (good) shown = 1;
            var keys = new List<string>(); var acts = new List<Action>();
            if (logPath != null && File.Exists(logPath)) { keys.Add("st.log"); acts.Add(ShowLogFile); }
            keys.Add(details.Visible ? "uw.hide" : "uw.details"); acts.Add(ToggleDetails);
            keys.Add("uw.close"); acts.Add(Close2);
            Buttons(keys.ToArray(), new int[keys.Count], acts.ToArray());
            if (details.Visible) RefreshDetails();
            Arrange();
            Invalidate();
            var j = job;
            if (j != null && j.Ended != null) j.Ended(good);
            if (onStopped != null) { var a = onStopped; onStopped = null; a(); }
        }

        // Styles: 0 plain, 1 blue (the answer that goes ahead), 2 red (stops something).
        void Buttons(string[] keys, int[] styles, Action[] acts)
        {
            for (int i = 0; i < btn.Length; i++)
            {
                bool on = i < keys.Length;
                act[i] = on ? acts[i] : null;
                btn[i].Visible = on;
                if (!on) continue;
                var b = btn[i];
                b.Text = T.Get(keys[i]); b.Enabled = true;
                Color n = styles[i] == 1 ? Look.Blue : styles[i] == 2 ? Look.Accent : Look.NavHot;
                Color h = styles[i] == 1 ? Color.FromArgb(90, 160, 240) : styles[i] == 2 ? Look.AccentHot : Color.FromArgb(52, 57, 74);
                b.Normal = n; b.Hot = h; b.BackColor = n;
                b.FlatAppearance.MouseOverBackColor = h; b.FlatAppearance.MouseDownBackColor = h;
                b.Font = styles[i] == 1 ? Look.F(10f, FontStyle.Bold) : Look.F(10f, FontStyle.Regular);
                FitButton(b);
            }
        }

        static void FitButton(FlatButton b) { b.Width = Math.Max(90, TextRenderer.MeasureText(b.Text, b.Font).Width + 30); }

        string Title()
        {
            if (mode == Mode.Confirm || mode == Mode.Run || mode == Mode.End) return T.Get(job != null ? job.TitleKey : titleKey);
            return T.Get(titleKey);
        }

        // Places the text, buttons and Details for the mode, and sets the strip's height.
        void Arrange()
        {
            int W = Math.Max(320, ClientSize.Width), y;
            if (mode == Mode.Run)
            {
                PlaceButtons(W, 34);
                y = 92;
            }
            else
            {
                headW = mode == Mode.End ? TextRenderer.MeasureText(T.Get(headKey), fBold).Width : 0;
                int w = W - 2 * Pad - (headW > 0 ? headW + 4 : 0);
                textY = 40;
                textH = TextRenderer.MeasureText(T.Get(textKey), fText, new Size(w, 2000), TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl).Height;
                int by = textY + textH + 12;
                PlaceButtons(W, by);
                y = by + 30 + 14;
            }
            if (details.Visible && (mode == Mode.Run || mode == Mode.End || mode == Mode.Confirm))
            {
                details.SetBounds(Pad, y - 4, W - 2 * Pad, 170);
                y += 180;
            }
            else details.Visible = false;
            if (Height != y)
            {
                Height = y;
                // A new height set during the page area's own layout (this runs on Resize) isn't placed until the
                // next one: without this the strip's bottom went under the edge of the page area.
                if (IsHandleCreated) BeginInvoke((MethodInvoker)delegate { if (Parent != null) Parent.PerformLayout(); });
            }
        }

        void PlaceButtons(int W, int y)
        {
            int total = 0;
            foreach (var b in btn) if (b.Visible) total += b.Width + 8;
            int x = W - Pad - total + 8;
            foreach (var b in btn) if (b.Visible) { b.Location = new Point(x, y); x += b.Width + 8; }
        }

        protected override void OnPaint(PaintEventArgs e)
        {
            base.OnPaint(e);
            var g = e.Graphics;
            int W = ClientSize.Width;
            using (var pen = new Pen(Look.Line)) g.DrawLine(pen, 0, 0, W, 0);
            var flags = TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine | TextFormatFlags.EndEllipsis;
            TextRenderer.DrawText(g, Title(), fTitle, new Rectangle(Pad, 11, W - 2 * Pad - 120, 24), Look.Text, flags);
            if (mode == Mode.Run || mode == Mode.End)
            {
                var el = (mode == Mode.End ? endAt : DateTime.Now) - t0;
                double bar = pct >= 0 ? pct : watchPct;
                string right = (mode == Mode.Run && bar >= 0 ? ((int)bar).ToString(CultureInfo.InvariantCulture) + "%    " : "") +
                               string.Format(CultureInfo.InvariantCulture, "{0}:{1:00}", (int)el.TotalMinutes, el.Seconds);
                TextRenderer.DrawText(g, right, fText, new Rectangle(W - Pad - 160, 12, 160, 22), Look.Dim, flags | TextFormatFlags.Right);
            }
            if (mode == Mode.Run)
            {
                string now = T.Get(stopped ? "st.stopping" : phase);
                TextRenderer.DrawText(g, now, fText, new Point(Pad, 39), Look.Text, TextFormatFlags.NoPrefix);
                if (figure != "" && !stopped)
                {
                    int nw = TextRenderer.MeasureText(g, now, fText, new Size(1000, 30), TextFormatFlags.NoPrefix).Width;
                    TextRenderer.DrawText(g, "·  " + figure, fText, new Point(Pad + nw + 4, 39), Look.Dim, TextFormatFlags.NoPrefix);
                }
                DrawBar(g, Pad, 74, W - 2 * Pad, 6);
                return;
            }
            var wrap = TextFormatFlags.NoPrefix | TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl;
            int x = Pad;
            if (mode == Mode.End)
            {
                TextRenderer.DrawText(g, T.Get(headKey), fBold, new Point(Pad, textY), headKey == "st.failed" ? Look.AccentHot : Look.Text, TextFormatFlags.NoPrefix);
                x += headW + 4;
            }
            TextRenderer.DrawText(g, T.Get(textKey), fText, new Rectangle(x, textY, W - Pad - x, textH + 4), Look.Text, wrap);
        }

        void DrawBar(Graphics g, float x, float y, float w, float h)
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var b = new SolidBrush(Color.FromArgb(40, 44, 56))) Round(g, b, x, y, w, h);
            double bar = pct >= 0 ? pct : watchPct;
            if (stopped) return;
            using (var b = new LinearGradientBrush(new RectangleF(x, y, w, h), Look.Blue, Color.FromArgb(120, 190, 255), 0f))
            {
                if (bar >= 0) { float fw = (float)(w * Math.Max(0, Math.Min(1, shown))); if (fw > 1) Round(g, b, x, y, fw, h); }
                else
                {
                    // No figure: a piece of the bar moving along it.
                    float seg = w * 0.22f, sx = x + (marquee - 0.22f) * w;
                    float a = Math.Max(x, sx), z = Math.Min(x + w, sx + seg);
                    if (z - a > 1) Round(g, b, a, y, z - a, h);
                }
            }
        }

        static void Round(Graphics g, Brush b, float x, float y, float w, float h)
        {
            if (w < h) w = h;
            using (var p = new GraphicsPath())
            {
                p.AddArc(x, y, h, h, 90, 180);
                p.AddArc(x + w - h, y, h, h, 270, 180);
                p.CloseFigure();
                g.FillPath(b, p);
            }
        }
    }

    // ---- The window -----------------------------------------------------------------------------------
    class LauncherForm : Form
    {
        [DllImport("user32.dll")] static extern int GetWindowLong(IntPtr h, int i);
        [DllImport("user32.dll")] static extern int SetWindowLong(IntPtr h, int i, int v);
        [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int hh, uint f);
        [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int cmd);
        [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
        const int GWL_STYLE = -16; const int WS_POPUP = unchecked((int)0x80000000); const int WS_VISIBLE = 0x10000000;
        const int WS_OVERLAPPEDWINDOW = 0x00CF0000;

        readonly Paths P = new Paths();
        Settings S;
        readonly Panel content = new Panel();
        readonly Dictionary<string, Panel> pages = new Dictionary<string, Panel>();
        readonly Dictionary<string, FlatButton> navButtons = new Dictionary<string, FlatButton>();
        FlatButton playButton;
        Label status, versionLabel, updateBadge, latestLabel, installedLabel;
        TextBox notes;
        FlatButton updateButton;
        // The test build beside Update now (a GitHub pre-release named test-build-<n>, made by ship-test.ps1).
        FlatButton testButton, notesRelBtn, notesTestBtn;
        Label testLabel;
        string testTag = "", testBody = "", testDate = "", relBody = "";
        bool testNewer;
        static readonly Color Amber = Color.FromArgb(196, 128, 36), AmberHot = Color.FromArgb(222, 152, 56);
        string page = "nav.play";
        volatile bool running;
        string latestTag = "";
        Image logo;
        // Helpers (add-ons, Vulkan, GT.VOL, .pkg): their questions and progress, at the bottom of the page area.
        TaskStrip strip;
        readonly Dictionary<string, ComboBox> combos = new Dictionary<string, ComboBox>();
        readonly Dictionary<string, AddonRow> addonRows = new Dictionary<string, AddonRow>();
        List<Addon> addons = new List<Addon>();
        string busyAddon;     // the add-on whose script runs now
        bool busyRemove;       // ... to remove it
        bool comboQuiet;       // a list or tick box being set by the launcher itself (nothing saved, nothing asked)
        bool closeNow;         // "Stop and close" was pressed
        GpuInfo Gpu;           // what this PC's graphics cards can run (NVIDIA DLSS needs an RTX card)
        // The line after a crash or a freeze (ProblemReport): the run it is about, its sentence, what the line said
        // before it, and its buttons.
        RunVerdict repRun;
        string repText, repBefore;
        bool repSaved;
        FlatButton repSave, repPage, repHide;
        // Each setting's row, by its key (label, list or tick box, help line; an add-on row joins the row of the
        // setting it serves): a row can be greyed as a whole, and hidden as a whole with the rows below moving up.
        class Row { public string Key; public Panel Page; public int Top, Bottom; public readonly List<Control> Ctl = new List<Control>(); }
        readonly Dictionary<string, Row> rows = new Dictionary<string, Row>();
        // Every page control's place as the page was built (rows hidden above it move it up by their height).
        readonly Dictionary<Control, int> builtTop = new Dictionary<Control, int>();
        // Each list, tick box and number set again from the settings (after the game's own menu changed the file).
        readonly List<Action> refreshers = new List<Action>();
        Action playRefresh;
        // Settings the Vulkan renderer does nothing with yet: their rows are greyed while Vulkan is chosen, with one
        // line under Renderer. The rows the game's own menu hides on Vulkan (rsx_vulkan_backend.c, vk_menu_start, after
        // the Vulkan menu's first stage); take a key out when Vulkan gains that feature.
        static readonly string[] VulkanLacks = { "LD_FG_METHOD", "LD_FRAMEGEN_MULT", "PS3_TEX_DUMP", "LD_SHADERS",
                                                 "GT5_LOOK", "GT5_LOOK_COLOUR", "GT5_LOOK_CONTRAST", "GT5_LOOK_BRIGHT", "GT5_LOOK_WARM", "GT5_LOOK_PIXELS" };
        // New shaders (LD_SHADERS) when not chosen ("" = this): false = wait for them, true = build in the background.
        // The game has the same constant (gt5_settings.h, GT5_SHADERS_BG_DEFAULT): flip both together.
        static readonly bool ShadersBgDefault = true;
        // The smallest window (its inside): the widest page row (the add-on rows, 700) beside the page list, and
        // room for a few rows above Play.
        const int MinClientW = 960, MinClientH = 540;

        readonly bool shots;
        public void SaveScreenshots(string dir)
        {
            Directory.CreateDirectory(dir);
            foreach (var k in new List<string>(pages.Keys))
            {
                ShowPage(k); Application.DoEvents();
                using (var bmp = new Bitmap(Width, Height))
                {
                    DrawToBitmap(bmp, new Rectangle(0, 0, Width, Height));
                    bmp.Save(Path.Combine(dir, "launcher_" + k.Substring(4) + ".png"), System.Drawing.Imaging.ImageFormat.Png);
                }
                // For testing: GT5_SHOT_SCROLL=400,800 also saves each page scrolled down that far (launcher_<page>_s400.png).
                foreach (string s in (Environment.GetEnvironmentVariable("GT5_SHOT_SCROLL") ?? "").Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries))
                {
                    int by;
                    if (!int.TryParse(s.Trim(), out by) || by <= 0 || pages[k].DisplayRectangle.Height <= pages[k].ClientSize.Height + by - 200) continue;
                    pages[k].AutoScrollPosition = new Point(0, by); Application.DoEvents();
                    using (var bmp = new Bitmap(Width, Height))
                    {
                        DrawToBitmap(bmp, new Rectangle(0, 0, Width, Height));
                        bmp.Save(Path.Combine(dir, "launcher_" + k.Substring(4) + "_s" + by + ".png"), System.Drawing.Imaging.ImageFormat.Png);
                    }
                    pages[k].AutoScrollPosition = new Point(0, 0);
                }
            }
            // The Help page's Game version and DLC window, with what game_version.ps1 -Show reads for this install.
            if (File.Exists(VersionScript()))
            {
                using (var f = new VersionForm(VersionScript(), P.Gt5))
                {
                    f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                    f.Show(); Application.DoEvents();
                    using (var bmp = new Bitmap(f.Width, f.Height))
                    {
                        f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                        bmp.Save(Path.Combine(dir, "launcher_version.png"), System.Drawing.Imaging.ImageFormat.Png);
                    }
                    f.Close();
                }
            }
            // And the GT5 Master Mod window.
            if (File.Exists(MasterScript()))
            {
                using (var f = new MasterModForm(MasterScript(), P.Gt5))
                {
                    f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                    f.Show(); Application.DoEvents();
                    using (var bmp = new Bitmap(f.Width, f.Height))
                    {
                        f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                        bmp.Save(Path.Combine(dir, "launcher_mastermod.png"), System.Drawing.Imaging.ImageFormat.Png);
                    }
                    f.Close();
                }
            }
            // And Mods > Add patches from RPCS3, with this copy's list when one was fetched before.
            if (File.Exists(ModTools.Script(P)))
            {
                using (var f = new Rpcs3Form(P))
                {
                    f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                    f.Show();
                    var until = DateTime.Now.AddSeconds(30);
                    while (!f.Ready && DateTime.Now < until) { Application.DoEvents(); Thread.Sleep(50); }
                    Application.DoEvents();
                    using (var bmp = new Bitmap(f.Width, f.Height))
                    {
                        f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                        bmp.Save(Path.Combine(dir, "launcher_rpcs3.png"), System.Drawing.Imaging.ImageFormat.Png);
                    }
                    f.Close();
                }
            }
            using (var f = new CarStatsForm(P))
            {
                f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                f.Show();
                Application.DoEvents();
                using (var bmp = new Bitmap(f.Width, f.Height))
                {
                    f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                    bmp.Save(Path.Combine(dir, "launcher_carstats.png"), System.Drawing.Imaging.ImageFormat.Png);
                }
                f.Close();
            }
            // And Mods > Course Maker tracks, with this install's tracks.
            using (var f = new TracksForm(P, null))
            {
                f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                f.Show();
                var until = DateTime.Now.AddSeconds(30);   // the list comes from course_tracks.py
                do { Application.DoEvents(); Thread.Sleep(50); } while (!f.Ready && DateTime.Now < until);
                Application.DoEvents();
                using (var bmp = new Bitmap(f.Width, f.Height))
                {
                    f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                    bmp.Save(Path.Combine(dir, "launcher_tracks.png"), System.Drawing.Imaging.ImageFormat.Png);
                }
                f.Close();
            }
            // And Mods > Ghost laps > Ghosts, with this install's ghosts.
            using (var f = new GhostsForm(P, null))
            {
                f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                f.Show();
                var until = DateTime.Now.AddSeconds(30);   // the list comes from ghosts.py
                do { Application.DoEvents(); Thread.Sleep(50); } while (!f.Ready && DateTime.Now < until);
                Application.DoEvents();
                using (var bmp = new Bitmap(f.Width, f.Height))
                {
                    f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                    bmp.Save(Path.Combine(dir, "launcher_ghosts.png"), System.Drawing.Imaging.ImageFormat.Png);
                }
                f.Close();
            }
            // And Play > Trophies, with this install's trophies.
            TrophySet tro = TrophySet.Load(P, T.Lang, true);
            if (tro != null)
                using (var f = new TrophiesForm(tro))
                {
                    f.StartPosition = FormStartPosition.Manual; f.Location = new Point(-4000, -4000);
                    f.Show();
                    Application.DoEvents();
                    using (var bmp = new Bitmap(f.Width, f.Height))
                    {
                        f.DrawToBitmap(bmp, new Rectangle(0, 0, f.Width, f.Height));
                        bmp.Save(Path.Combine(dir, "launcher_trophies.png"), System.Drawing.Imaging.ImageFormat.Png);
                    }
                    f.Close();
                }
        }

        // (A first start used to pick 720p from the processor count: a graphics choice made from the CPU, while the
        // Play page went on saying 1080p. Every install now starts with the game's own defaults.)
        public LauncherForm(bool screenshots)
        {
            shots = screenshots;
            S = new Settings(P.Settings);
            // v0.1.20-v0.1.22 chose 30 fps by themselves for small CPUs and laptops; it rarely helps, so
            // those installs go back to every frame once (it can be chosen again on the Display page).
            if (S.Get("GT5_LAUNCHER_REV") == "")
            {
                if (!S.Fresh && S.Get("GT5_SPEED") == "30") S.Set("GT5_SPEED", "");
                // Saved again by those versions, the Speed lines became settings of their own (LD_WATCH=2,
                // which the launcher never offers), so 30 fps stayed on with Speed set back.
                if (!S.Fresh && S.Get("LD_WATCH") == "2") { S.Set("LD_WATCH", ""); S.V.Remove("LD_WATCH_PRIORITY"); }
                S.Set("GT5_LAUNCHER_REV", "23");
                if (!S.Fresh) { try { S.Save(); } catch { } }
            }
            T.SetLang(S.Get("GT5_LAUNCHER_LANG"));
            Text = "Gran Turismo 5 — PC";
            BackColor = Look.Bg; ForeColor = Look.Text;
            // A window like any other: its border sizes it, it maximises, and it opens where it was left. The
            // smallest size still shows a whole row of settings (the pages scroll up and down).
            FormBorderStyle = FormBorderStyle.Sizable; MaximizeBox = true;
            AutoScaleMode = AutoScaleMode.Dpi;
            ClientSize = new Size(980, 620);
            MinimumSize = SizeFromClientSize(new Size(MinClientW, MinClientH));
            StartPosition = FormStartPosition.CenterScreen;
            if (!shots) LoadPlacement();
            Gpu = GpuInfo.Read();
            Normalize();
            Font = Look.F(9.5f, FontStyle.Regular);
            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            try { if (File.Exists(P.Icon0)) logo = Image.FromFile(P.Icon0); } catch { }
            DoubleBuffered = true;
            strip = new TaskStrip();   // after the language is known: its fonts are made with it
            strip.Logs = P.Logs; strip.Gt5 = P.Gt5;
            DarkScroll(strip.Details);
            Build();
            ShowPage("nav.play");
            // After the window exists: the check answers on the UI thread through BeginInvoke. Unticked ("" or "0")
            // means no check: the tick box writes "1" or nothing.
            Shown += delegate { if (S.Get("GT5_LAUNCHER_AUTOCHECK") == "1" && !shots) CheckForUpdates(false); };
            // The last run, when it crashed or froze and its line wasn't dismissed or used. Screenshots: the line itself
            // with GT5_LAUNCHER_REPORT_TEST=crash / freeze / nostart / saved; cpu / cpuold: the words after a start the
            // processor check stopped (the install's own play.err counts too).
            if (!shots) Shown += delegate { CheckLastRun(); };
            else
            {
                string rt = Environment.GetEnvironmentVariable("GT5_LAUNCHER_REPORT_TEST") ?? "";
                // (Once shown, as after a real run: the strip places its buttons only in a window on the screen.)
                if (rt == "cpu" || rt == "cpuold") { bool again = rt == "cpu"; Shown += delegate { CpuNeedsBuild(again ? 1 : 2, again); }; rt = ""; }
                else if (BuildPending(P)) UpdateUnfinished();
                else { int cpu = ProblemReport.CpuRefused(P); if (cpu != 0) CpuNeedsBuild(cpu, false); }
                if (rt != "") ShowReportLine(new RunVerdict { Kind = rt == "freeze" ? RunEnd.Freeze : rt == "nostart" ? RunEnd.NoStart : RunEnd.Crash });
                if (rt == "saved") { repSaved = true; repSave.Visible = false; SetReportText("rep.saved"); }
            }
            // The game's own menu (F1) writes the same settings: read them again whenever the launcher comes to the front.
            Activated += delegate { if (!shots) ReloadSettings(); };
        }

        // Values this launcher can't show as they are, put the way it writes them. At start and after each read.
        void Normalize()
        {
            bool changed = false;
            // Settings this PC's graphics card can't use, from another PC or an older launcher: back to their default.
            // (DLSS's modes only: AMD FSR's run on any card.)
            if (!Gpu.Rtx && S.Get("LD_AA").StartsWith("dl", StringComparison.OrdinalIgnoreCase)) { S.Set("LD_AA", ""); changed = true; }
            if (S.Get("LD_FG_METHOD") == "dlss" && !(Gpu.Rtx && Gpu.RtxFrameGen)) { S.Set("LD_FG_METHOD", ""); changed = true; }
            // The game's video mode (Display > Game's video mode, PS3_VIDEO_MODE): 1080p by default, 720p kept when it
            // is chosen. Until v0.1.214 a 720 here was turned back into 1080, so a hand-set 720 never reached the game
            // (#64); on a screen wider than 16:9 the 720p mode draws races at the full width, sharper across. Anything
            // else the game can't be offered becomes the default.
            { string vm = S.Get("PS3_VIDEO_MODE"); if (vm != "720" && vm != "1080") { S.Set("PS3_VIDEO_MODE", "1080"); changed = true; } }
            // Vulkan saved as the renderer but not in gt5.exe (an older launcher's choice, or a build that left it
            // out): DirectX 12, which is what play.bat starts then anyway.
            if (S.Get("GT5_RENDERER") == "vulkan" && !VulkanBuilt()) { S.Set("GT5_RENDERER", ""); changed = true; }
            if (NormalizeFrameGen()) changed = true;
            // Triggers: "ps3" was v0.1.108's name for the game's own layout, which is the default ("") again.
            if (S.Get("PAD_TRIGGERS").Trim().ToLowerInvariant() == "ps3") { S.Set("PAD_TRIGGERS", ""); changed = true; }
            // The half-rate mod's tick (Game page, GT5_MOD_HALF_RATE) is Frame rate's 30 now: a tick that was on
            // becomes 30 where Frame rate was left unset, and the line goes either way.
            if (S.V.ContainsKey("GT5_MOD_HALF_RATE"))
            {
                if (S.Get("GT5_MOD_HALF_RATE") == "1" && S.Get("GT5_SPEED") == "") S.Set("GT5_SPEED", "30");
                S.V.Remove("GT5_MOD_HALF_RATE");
                changed = true;
            }
            // Frame rate is 60 ("") or 30. A test build's other values: "30fg" is 30, "60" and "auto" are 60.
            string sp = S.Get("GT5_SPEED").Trim().ToLowerInvariant();
            if (sp == "30fg") { S.Set("GT5_SPEED", "30"); changed = true; }
            else if (sp == "60" || sp == "auto") { S.Set("GT5_SPEED", ""); changed = true; }
            // Speed lines an older launcher left after the keys (its 30 fps): saved again without them.
            if (S.HasSpeedLines) changed = true;
            if (changed) SaveQuiet();
        }

        // The settings file again, when it changed since the launcher last read or wrote it (the game's F1 menu writes
        // it too): every list and tick box shows what is in it now.
        void ReloadSettings()
        {
            if (S == null || !S.ChangedOnDisk() || !S.Reload()) return;
            Normalize();
            string was = T.Lang;
            T.SetLang(S.Get("GT5_LAUNCHER_LANG"));
            if (T.Lang != was) { string pg = page; Build(); ShowPage(pg); return; }
            RefreshControls();
        }

        void RefreshControls()
        {
            comboQuiet = true;
            try { foreach (var a in refreshers) a(); }
            finally { comboQuiet = false; }
            if (keyMap != null) { keyMap = KeyBinds.Parse(S.Get("PS3_KEYS")); ShowKeys(); }
            ApplyRows();
            if (playRefresh != null) playRefresh();
        }

        // -- layout --
        void Build()
        {
            Controls.Clear(); pages.Clear(); navButtons.Clear(); combos.Clear(); addonRows.Clear(); rows.Clear();
            builtTop.Clear(); refreshers.Clear(); playRefresh = null; keyMap = null;
            // The pages of the Build before (the launcher's language changed) go. They used to stay in the page area,
            // and the one that was showing kept covering the new pages.
            var old = new List<Control>();
            foreach (Control c in content.Controls) if (c != strip) old.Add(c);
            content.Controls.Clear();
            foreach (var c in old) c.Dispose();
            var header = new Panel { Dock = DockStyle.Top, Height = 118, BackColor = Look.Bg };
            header.Paint += PaintHeader;
            var title = new Label { Text = "GRAN TURISMO 5", Font = Look.F(22f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, BackColor = Color.Transparent, Location = new Point(logo != null ? 230 : 28, 26) };
            var sub = new Label { Text = T.Get("subtitle"), Font = Look.F(11f, FontStyle.Regular), ForeColor = Look.Dim, AutoSize = true, BackColor = Color.Transparent, Location = new Point(title.Left + 3, 68) };
            versionLabel = new Label { Font = Look.F(9.5f, FontStyle.Regular), ForeColor = Look.Dim, AutoSize = true, BackColor = Color.Transparent };
            updateBadge = new Label { Font = Look.F(9.5f, FontStyle.Bold), ForeColor = Color.White, BackColor = Look.Blue, AutoSize = true, Padding = new Padding(8, 4, 8, 4), Cursor = Cursors.Hand, Visible = false };
            updateBadge.Click += delegate { ShowPage("nav.updates"); };
            header.Controls.Add(title); header.Controls.Add(sub); header.Controls.Add(versionLabel); header.Controls.Add(updateBadge);
            header.Resize += delegate { PlaceHeaderRight(header); };

            var nav = new Panel { Dock = DockStyle.Left, Width = 180, BackColor = Look.Nav, Padding = new Padding(0, 8, 0, 0) };
            // Online parties only when ticked on the LAN page (GT5_PARTIES), or while this PC is in a party.
            bool parties = S.Get("GT5_PARTIES") == "1" || File.Exists(PartyFile("link_session.json"));
            string[] names = parties ? new[] { "nav.play", "nav.display", "nav.detail", "nav.controls", "nav.game", "nav.mods", "nav.lan", "nav.party", "nav.updates", "nav.help" }
                                     : new[] { "nav.play", "nav.display", "nav.detail", "nav.controls", "nav.game", "nav.mods", "nav.lan", "nav.updates", "nav.help" };
            int y = 10;
            // Ten pages (with Online parties) are one more than the list's height holds at the usual size.
            int pitch = names.Length > 9 ? 41 : 46;
            foreach (var n in names)
            {
                var b = new FlatButton("   " + T.Get(n), Look.Nav, Look.NavHot) { TextAlign = ContentAlignment.MiddleLeft, Font = Look.F(11f, FontStyle.Regular), Size = new Size(180, pitch - 2), Location = new Point(0, y) };
                string key = n;
                b.Click += delegate { ShowPage(key); };
                nav.Controls.Add(b); navButtons[n] = b; y += pitch;
            }

            var bottom = new Panel { Dock = DockStyle.Bottom, Height = 84, BackColor = Look.Panel };
            playButton = new FlatButton(T.Get("play"), Look.Accent, Look.AccentHot) { Font = Look.F(18f, FontStyle.Bold), Size = new Size(230, 56), Anchor = AnchorStyles.Right | AnchorStyles.Top };
            playButton.Click += delegate { Play(); };
            status = new Label { ForeColor = Look.Dim, AutoSize = false, Location = new Point(24, 18), Size = new Size(500, 48), Text = T.Get("ready"), TextAlign = ContentAlignment.MiddleLeft };
            bottom.Controls.Add(playButton); bottom.Controls.Add(status);
            bottom.Resize += delegate { playButton.Location = new Point(bottom.Width - playButton.Width - 24, 14); status.Width = Math.Max(100, playButton.Left - 48); };
            BuildReportLine(bottom);

            content.Dock = DockStyle.Fill; content.BackColor = Look.Bg; content.Padding = new Padding(28, 18, 28, 10);
            Controls.Add(content); Controls.Add(nav); Controls.Add(bottom); Controls.Add(header);

            addons = Addons();
            pages["nav.play"] = BuildPlayPage();
            pages["nav.display"] = BuildDisplayPage();
            pages["nav.detail"] = BuildDetailPage();
            pages["nav.controls"] = BuildControlsPage();
            pages["nav.game"] = BuildGamePage();
            pages["nav.mods"] = BuildModsPage();
            pages["nav.lan"] = BuildLanPage();
            if (parties) pages["nav.party"] = BuildPartyPage();
            pages["nav.updates"] = BuildUpdatesPage();
            pages["nav.help"] = BuildHelpPage();
            foreach (var p in pages.Values)
            {
                foreach (Control c in p.Controls) builtTop[c] = c.Top;   // where each one was put, before any row hides
                p.Dock = DockStyle.Fill; p.Visible = false;
                // Up and down only: the pages are never wider than the window, but when the task strip below made a
                // page shorter, WinForms added a horizontal scroll bar that then stayed.
                p.HorizontalScroll.Maximum = 0; p.HorizontalScroll.Visible = false;
                p.AutoScroll = true;
                DarkScroll(p); content.Controls.Add(p);
            }
            // The strip is docked first (last in the list), so the page fills what's left above it.
            content.Controls.Add(strip);
            strip.SendToBack();
            DarkScroll(notes);
            RefreshVersion();
            PlaceHeaderRight(header);
            bottom.Width = ClientSize.Width;
            ApplyRows();
            RefreshPlayButton();
        }

        // -- the window's size and place, kept in .gt5\launcher-window.txt ("x y width height max") --
        string PlacementFile { get { return Path.Combine(P.Root ?? P.Gt5, ".gt5", "launcher-window.txt"); } }

        void LoadPlacement()
        {
            try
            {
                var f = File.ReadAllText(PlacementFile).Split(new[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries);
                if (f.Length < 4) return;
                var r = new Rectangle(int.Parse(f[0], CultureInfo.InvariantCulture), int.Parse(f[1], CultureInfo.InvariantCulture),
                                      int.Parse(f[2], CultureInfo.InvariantCulture), int.Parse(f[3], CultureInfo.InvariantCulture));
                r.Width = Math.Max(r.Width, MinimumSize.Width); r.Height = Math.Max(r.Height, MinimumSize.Height);
                // Only where it can be seen and dragged: its title bar on a screen there now (a second screen may be gone).
                var bar = new Rectangle(r.X + 40, r.Y, Math.Max(1, r.Width - 80), 30);
                bool seen = false;
                foreach (var s in Screen.AllScreens) if (s.WorkingArea.IntersectsWith(bar)) seen = true;
                if (!seen) return;
                StartPosition = FormStartPosition.Manual;
                Bounds = r;
                if (f.Length > 4 && f[4] == "max") WindowState = FormWindowState.Maximized;
            }
            catch { }
        }

        void SavePlacement()
        {
            if (shots) return;
            try
            {
                var r = WindowState == FormWindowState.Normal ? Bounds : RestoreBounds;
                if (r.Width < 100 || r.Height < 100) return;
                Directory.CreateDirectory(Path.GetDirectoryName(PlacementFile));
                File.WriteAllText(PlacementFile, string.Format(CultureInfo.InvariantCulture, "{0} {1} {2} {3}{4}", r.X, r.Y, r.Width, r.Height,
                                  WindowState == FormWindowState.Maximized ? " max" : ""));
            }
            catch { }
        }

        // -- rows: greyed for the renderer chosen, hidden while they mean nothing (as in the game's menu) --
        // The controls added to page p since `from` belong to the row of `key`, which spans y0..y1 of the page.
        void RowControls(string key, Panel p, int from, int y0, int y1)
        {
            Row r;
            if (!rows.TryGetValue(key, out r)) { rows[key] = r = new Row { Key = key, Page = p, Top = y0, Bottom = y1 }; }
            r.Top = Math.Min(r.Top, y0); r.Bottom = Math.Max(r.Bottom, y1);
            for (int i = from; i < p.Controls.Count; i++) r.Ctl.Add(p.Controls[i]);
        }

        // Vulkan chosen (and in this gt5.exe): its row is greyed for each setting it does nothing with yet.
        bool RowOff(string key)
        {
            // LAN play's rows are greyed unless the game is at 2.11 with the Master Mod (lanReady, BuildLanPage).
            if (key != null && Array.IndexOf(LanRows, key) >= 0 && !lanReady) return true;
            return key != null && VulkanChosen() && Array.IndexOf(VulkanLacks, key) >= 0;
        }
        bool VulkanChosen() { return S.Get("GT5_RENDERER") == "vulkan" && VulkanBuilt(); }

        static bool IsOn(string v)
        {
            v = (v ?? "").Trim().ToLowerInvariant();
            return v != "" && v != "0" && v != "off" && v != "no" && v != "false";
        }
        // Frame generation as the game reads it (rsx_framegen.c): LD_FRAMEGEN set, or a multiplier of 2 or more.
        bool FgOn()
        {
            int m;
            return IsOn(S.Get("LD_FRAMEGEN")) || (int.TryParse(S.Get("LD_FRAMEGEN_MULT"), out m) && m >= 2);
        }
        // AMD's and NVIDIA's generators make one frame between two (2x): the one named, or the one Auto takes here
        // (rsx_framegen.c, fg_method_auto: NVIDIA's where it runs and is added, then AMD's when added, else built-in).
        bool FgOneFrame()
        {
            string m = S.Get("LD_FG_METHOD").ToLowerInvariant();
            if (m == "fsr" || m == "dlss") return true;
            if (m != "") return false;
            var dlss = addons.Find(delegate (Addon a) { return a.Id == "dlss"; });
            var fsr = addons.Find(delegate (Addon a) { return a.Id == "fsr"; });
            return (dlss != null && Gpu.RtxFrameGen && dlss.Present()) || (fsr != null && fsr.Present());
        }

        // A row that means nothing while another setting has some value is not shown, as in the game's menu
        // (gt5_menu_ui.cpp, row_idle_reason): nothing greyed out, no reasons to read.
        bool RowIdle(string key)
        {
            switch (key)
            {
                case "renderer.note": return !VulkanChosen();
                // 30 is the half-rate mod's switch: no row without it (as the game's menu leaves it out then).
                case "GT5_SPEED": return !File.Exists(Path.Combine(P.Mods, "half-rate", "mod.json"));
                case "LD_FG_METHOD": return !FgOn();
                case "LD_FRAMEGEN_MULT": return !FgOn() || FgOneFrame();
                // [mon] One monitor: nothing to choose (a number set before stays shown).
                case "PS3_MONITOR": return Screen.AllScreens.Length < 2 && S.Get("PS3_MONITOR") == "";
                case "PS3_WINDOW_SIZE":
                    {
                        string w = S.Get("GT5_LAUNCH_WINDOW");
                        return w != "" && !w.Equals("windowed", StringComparison.OrdinalIgnoreCase);
                    }
                case "PS3_MOUSE_STEER_SENS": case "PS3_MOUSE_STEER_CENTER": return !IsOn(S.Get("PS3_MOUSE_STEER"));
                // [radar] Its style, range, place and size with the radar off; the own place's two numbers without "Own place"
                // (or both set by hand: the game places it by them then too).
                case "GT5_HUD_RADAR_RANGE": case "GT5_HUD_RADAR_POS": case "GT5_HUD_RADAR_SIZE": case "GT5_HUD_RADAR_STYLE": return S.Get("GT5_HUD_RADAR").Trim() == "";
                case "GT5_HUD_RADAR_X": case "GT5_HUD_RADAR_Y":
                    return S.Get("GT5_HUD_RADAR").Trim() == "" ||
                           !(S.Get("GT5_HUD_RADAR_POS").Trim().Equals("custom", StringComparison.OrdinalIgnoreCase) ||
                             (S.Get("GT5_HUD_RADAR_X").Trim() != "" && S.Get("GT5_HUD_RADAR_Y").Trim() != ""));
                // [padsteer] Mouse steering wins when both are on.
                case "PS3_PAD_STEER_LOCK": return !IsOn(S.Get("PS3_PAD_STEER")) || IsOn(S.Get("PS3_MOUSE_STEER"));
                case "PS3_WHEEL_RANGE": case "PS3_WHEEL_FFB": case "PS3_WHEEL_FFB_INVERT": case "PS3_WHEEL_PEDAL_DEADZONE":
                    {
                        string w = S.Get("PS3_WHEEL").Trim().ToLowerInvariant();
                        return w == "off" || w == "0" || w == "no" || IsOn(S.Get("PS3_MOUSE_STEER")) || IsOn(S.Get("PS3_PAD_STEER"));
                    }
            }
            return false;
        }

        // Every row as the settings are now: hidden or shown, greyed or not, and the rows below a hidden one moved up.
        void ApplyRows()
        {
            var addonCtl = new HashSet<Control>();
            foreach (var a in addonRows.Values) { addonCtl.Add(a.Add); addonCtl.Add(a.Tick); addonCtl.Add(a.Added); addonCtl.Add(a.Remove); }
            foreach (var r in rows.Values)
            {
                bool hide = RowIdle(r.Key), off = RowOff(r.Key);
                foreach (var c in r.Ctl)
                {
                    if (hide) c.Visible = false;
                    else if (!addonCtl.Contains(c)) c.Visible = true;   // Add or Added/Remove: ShowAddonRow
                    if (!(c is FlatButton)) c.Enabled = !off;            // add-on buttons: ShowAddonRow
                }
            }
            foreach (var a in addonRows.Values) { Row r; if (!rows.TryGetValue(a.A.ForKey ?? "", out r) || !RowIdle(r.Key)) ShowAddonRow(a); }
            foreach (var p in pages.Values) Relayout(p);
            foreach (var cb in combos.Values) cb.Invalidate();
        }

        // Each control at its built place, less the height of every hidden row above it on its page. A page that has
        // been scrolled counts from its scroll position (a hidden control isn't moved when the page scrolls).
        void Relayout(Panel p)
        {
            var hidden = new List<Row>();
            foreach (var r in rows.Values) if (r.Page == p && RowIdle(r.Key)) hidden.Add(r);
            int sy = p.AutoScrollPosition.Y;
            p.SuspendLayout();
            foreach (Control c in p.Controls)
            {
                int b;
                if (!builtTop.TryGetValue(c, out b)) continue;
                int up = 0;
                foreach (var r in hidden) if (r.Top <= b && !r.Ctl.Contains(c)) up += r.Bottom - r.Top;
                int top = b - up + sy;
                if (c.Top != top) c.Top = top;
            }
            p.ResumeLayout();
        }

        void PlaceHeaderRight(Panel header)
        {
            versionLabel.Location = new Point(header.Width - versionLabel.Width - 28, 30);
            updateBadge.Location = new Point(header.Width - updateBadge.Width - 28, 62);
        }

        void PaintHeader(object sender, PaintEventArgs e)
        {
            var g = e.Graphics; var r = ((Control)sender).ClientRectangle;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var br = new LinearGradientBrush(r, Color.FromArgb(30, 34, 48), Look.Bg, LinearGradientMode.Vertical)) g.FillRectangle(br, r);
            // A few racing stripes on the right.
            using (var p1 = new SolidBrush(Color.FromArgb(40, Look.Accent)))
            using (var p2 = new SolidBrush(Color.FromArgb(28, Look.Blue)))
            {
                for (int i = 0; i < 3; i++)
                {
                    int x = r.Width - 420 + i * 46;
                    g.FillPolygon(i % 2 == 0 ? (Brush)p1 : p2, new[] { new Point(x, r.Height), new Point(x + 30, r.Height), new Point(x + 150, 0), new Point(x + 120, 0) });
                }
            }
            if (logo != null)
            {
                int h = 96, w = (int)(logo.Width * (h / (float)logo.Height));
                g.InterpolationMode = InterpolationMode.HighQualityBicubic;
                g.DrawImage(logo, new Rectangle(24, 11, w, h));
            }
            using (var pen = new Pen(Look.Accent, 3)) g.DrawLine(pen, 0, r.Height - 2, r.Width, r.Height - 2);
        }

        void ShowPage(string key)
        {
            page = key;
            if (keyWait != null) { keyWait = null; ShowKeys(); }
            foreach (var kv in pages) kv.Value.Visible = kv.Key == key;
            foreach (var kv in navButtons)
            {
                bool on = kv.Key == key;
                kv.Value.Normal = on ? Look.NavHot : Look.Nav; kv.Value.BackColor = kv.Value.Normal;
                kv.Value.ForeColor = on ? Color.White : Look.Dim;
                kv.Value.Font = Look.F(11f, on ? FontStyle.Bold : FontStyle.Regular);
            }
            // LAN play: the Master Mod may have come or gone since the page was made (Help > GT5 Master Mod): the pages
            // again, as for a change of language.
            if ((key == "nav.lan" || key == "nav.party") && IsHandleCreated && MasterModInstalled() != lanReady)
                BeginInvoke((MethodInvoker)delegate { string pg = page; Build(); ShowPage(pg); });
            if (key == "nav.party" && !PartyIn()) PartyFetch();
            // The Mods page: a mod, the Master Mod or a texture pack may have come or gone since it was made.
            if (key == "nav.mods" && ModsSignature() != modsSig) RebuildModsPage();
        }

        // -- page helpers --
        Panel NewPage() { return new Panel { BackColor = Look.Bg }; }
        int AddHeading(Panel p, string text, int y)
        {
            p.Controls.Add(new Label { Text = text, Font = Look.F(13f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y) });
            return y + 34;
        }
        int AddHelp(Panel p, string text, int y, int x)
        {
            if (string.IsNullOrEmpty(text)) return y + 6;   // nothing to say: the label is enough
            var l = new Label { Text = text, ForeColor = Look.Dim, Font = Look.F(8.75f, FontStyle.Regular), Location = new Point(x, y), MaximumSize = new Size(700 - x, 0), AutoSize = true };
            p.Controls.Add(l);
            return y + l.PreferredHeight + 12;
        }
        // Frame generation as older versions wrote it (a multiplier alone meant "on", and LD_FRAMEGEN could name
        // the generator), put the way the game's menu writes it: LD_FRAMEGEN = 1 for on with a multiplier of 2 or
        // more, LD_FG_METHOD for the generator (empty = automatic). On stays on and off stays off. True: changed.
        bool NormalizeFrameGen()
        {
            string on = S.Get("LD_FRAMEGEN"), mult = S.Get("LD_FRAMEGEN_MULT"), how = S.Get("LD_FG_METHOD");
            bool multOn = mult == "2" || mult == "3" || mult == "4", changed = false;
            if (on != "" && on != "1")
            {
                if (how == "" && (on == "2" || on == "fsr" || on == "dlss")) S.Set("LD_FG_METHOD", on);
                S.Set("LD_FRAMEGEN", IsOn(on) || on == "2" || on == "fsr" || on == "dlss" ? "1" : ""); on = S.Get("LD_FRAMEGEN"); changed = true;
            }
            if (on == "" && multOn) { S.Set("LD_FRAMEGEN", "1"); on = "1"; changed = true; }
            if (on == "1" && !multOn) { S.Set("LD_FRAMEGEN_MULT", "2"); changed = true; }
            return changed;
        }

        // A value the list doesn't have (written by hand, or by a newer game menu): shown as it is, not as the first choice.
        static string Unlisted(string key, string v)
        {
            if (key == "LD_AA" && v.Equals("dlss_c", StringComparison.OrdinalIgnoreCase)) return T.Get("aa.c");
            Match m = Regex.Match(v, @"^(\d+)\s*[xX]\s*(\d+)$");
            return m.Success ? m.Groups[1].Value + " x " + m.Groups[2].Value : v;
        }
        // Two spellings of one value: a target of 1080 lines is the game's own 1080p mode (scale 1), an empty screen
        // shape is Auto.
        static string Same(string key, string v)
        {
            if (key == "LD_RES_TARGET" && v == "1080") return "";
            if (key == "PS3_ASPECT" && v == "") return "auto";
            return v;
        }
        static int SelectValue(ComboBox cb, string key, string cur)
        {
            cur = Same(key, cur);
            for (int i = 0; i < cb.Items.Count; i++) if (string.Equals(Same(key, ((Choice)cb.Items[i]).Value), cur, StringComparison.OrdinalIgnoreCase)) return i;
            if (cur == "") return 0;
            cb.Items.Add(new Choice(cur, Unlisted(key, cur)));
            return cb.Items.Count - 1;
        }

        int AddCombo(Panel p, string labelKey, string helpKey, string key, Choice[] choices, int y)
        {
            int c0 = p.Controls.Count, y0 = y;
            y = AddComboRow(p, labelKey, helpKey, key, choices, y);
            RowControls(key, p, c0, y0, y);
            return y;
        }
        int AddComboRow(Panel p, string labelKey, string helpKey, string key, Choice[] choices, int y)
        {
            p.Controls.Add(new Label { Text = T.Get(labelKey), AutoSize = true, Location = new Point(0, y + 4), ForeColor = Look.Text });
            var cb = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Look.Panel, ForeColor = Look.Text, Location = new Point(250, y), Width = 300,
                                    DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 };
            cb.DrawItem += DrawDarkItem;
            WheelScrollsPage(cb);
            foreach (var c in choices) cb.Items.Add(c);
            var prev = new[] { SelectValue(cb, key, S.Get(key)) };
            cb.SelectedIndex = prev[0];
            combos[key] = cb;
            refreshers.Add(delegate { prev[0] = SelectValue(cb, key, S.Get(key)); if (cb.SelectedIndex != prev[0]) cb.SelectedIndex = prev[0]; });
            cb.SelectedIndexChanged += delegate
            {
                if (comboQuiet) return;
                var ch = (Choice)cb.SelectedItem;
                // A choice whose add-on isn't there (a DLSS mode without NVIDIA DLSS) is greyed: picking it asks
                // nothing; the choice goes back and the add-on's row is pointed at.
                if (ch.Off) { PutBack(cb, prev[0]); PointAt(ch.Needs); return; }
                prev[0] = cb.SelectedIndex;
                // Frame generation is one switch, as in the game's menu: On gives 2x unless a multiplier is chosen,
                // Off clears both.
                if (key == "LD_FRAMEGEN")
                {
                    int m;
                    if (ch.Value == "") S.Set("LD_FRAMEGEN_MULT", "");
                    else if (!int.TryParse(S.Get("LD_FRAMEGEN_MULT"), out m) || m < 2) S.Set("LD_FRAMEGEN_MULT", "2");
                }
                // [radar] One of the four places: the own place's numbers go (both set, they would still place the radar).
                if (key == "GT5_HUD_RADAR_POS" && ch.Value != "custom") { S.Set("GT5_HUD_RADAR_X", ""); S.Set("GT5_HUD_RADAR_Y", ""); }
                S.Set(key, ch.Value); SaveQuiet();
                if (key == "GT5_LAUNCHER_LANG")   // the launcher's own language: redraw everything in it
                {
                    BeginInvoke((MethodInvoker)delegate { T.SetLang(S.Get(key)); string pg = page; Build(); ShowPage(pg); if (latestTag != "") CheckForUpdates(false); });
                    return;
                }
                // Rows that depend on this one appear or go, other lists follow (Frame generation sets the multiplier).
                BeginInvoke((MethodInvoker)RefreshControls);
            };
            p.Controls.Add(cb);
            y += 34;
            return helpKey != null ? AddHelp(p, T.Get(helpKey), y - 2, 250) : y + 6;
        }
        // The mouse wheel over a list or a number scrolled the page until it reached one, then changed that setting:
        // Windows sends the wheel to whatever is under the pointer, so scrolling down the Display page could switch
        // Renderer to Vulkan without a click. Now the wheel over a closed list, or over a number box the player hasn't
        // clicked into, scrolls the page like anywhere else; an open list and a number being edited still take it.
        static void WheelScrollsPage(Control c)
        {
            c.MouseWheel += delegate(object sender, MouseEventArgs e)
            {
                var cb = c as ComboBox;
                if (cb != null ? cb.DroppedDown : c.ContainsFocus) return;
                var h = e as HandledMouseEventArgs;
                if (h != null) h.Handled = true;
                for (Control p = c.Parent; p != null; p = p.Parent)
                {
                    var sp = p as ScrollableControl;
                    if (sp == null || !sp.AutoScroll) continue;
                    // As a page scrolls itself: the wheel's own distance, kept inside the page.
                    sp.AutoScrollPosition = new Point(-sp.AutoScrollPosition.X, Math.Max(0, -sp.AutoScrollPosition.Y - e.Delta));
                    break;
                }
            };
        }
        // A number typed or stepped with the arrows (Up/Down, the mouse wheel once clicked into); the default value saves
        // as nothing.
        int AddNumber(Panel p, string labelKey, string helpKey, string key, decimal min, decimal max, decimal step, decimal def, int decimals, string unit, int y)
        {
            int c0 = p.Controls.Count, y0 = y;
            p.Controls.Add(new Label { Text = T.Get(labelKey), AutoSize = true, Location = new Point(0, y + 4), ForeColor = Look.Text });
            var n = new NumericUpDown { Minimum = min, Maximum = max, Increment = step, DecimalPlaces = decimals, BackColor = Look.Panel, ForeColor = Look.Text,
                                        BorderStyle = BorderStyle.FixedSingle, Location = new Point(250, y), Width = 90, TextAlign = HorizontalAlignment.Right };
            WheelScrollsPage(n);
            Func<decimal> stored = delegate
            {
                decimal cur;
                string s = S.Get(key).Trim().Replace(',', '.');
                if (s == "" || !decimal.TryParse(s, NumberStyles.Float, CultureInfo.InvariantCulture, out cur)) cur = def;
                return Math.Max(min, Math.Min(max, cur));
            };
            n.Value = stored();
            n.ValueChanged += delegate
            {
                if (comboQuiet) return;
                S.Set(key, n.Value == def ? "" : n.Value.ToString(decimals > 0 ? "0.#" : "0", CultureInfo.InvariantCulture)); SaveQuiet();
            };
            refreshers.Add(delegate { decimal v = stored(); if (n.Value != v) n.Value = v; });
            p.Controls.Add(n);
            p.Controls.Add(new Label { Text = unit, AutoSize = true, Location = new Point(346, y + 4), ForeColor = Look.Dim });
            y += 34;
            y = helpKey != null ? AddHelp(p, T.Get(helpKey), y - 2, 250) : y + 6;
            RowControls(key, p, c0, y0, y);
            return y;
        }
        // A line of text, saved as typed (without quotes, which settings.bat can't hold, or control characters).
        // rowKey: the row's own name when the same setting has a row on another page too (Player name on LAN play).
        // plain: only A-Z, a-z, digits, space, - and _ are kept (the LAN password: the same bytes on every PC, whatever
        // its language, and nothing settings.bat would read as its own).
        int AddText(Panel p, string labelKey, string helpKey, string key, int maxChars, int y, string rowKey = null, bool plain = false)
        {
            int c0 = p.Controls.Count, y0 = y;
            p.Controls.Add(new Label { Text = T.Get(labelKey), AutoSize = true, Location = new Point(0, y + 4), ForeColor = Look.Text });
            var t = new TextBox { MaxLength = maxChars, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle,
                                  Location = new Point(250, y), Width = 300, Text = S.Get(key) };
            Func<string, string> clean = delegate(string v)
            {
                var sb = new StringBuilder();
                foreach (char ch in v)
                {
                    if (ch == '"' || char.IsControl(ch)) continue;
                    if (plain && !((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-' || ch == '_')) continue;
                    sb.Append(ch);
                }
                return sb.ToString().Trim();
            };
            t.TextChanged += delegate
            {
                if (comboQuiet) return;
                string v = clean(t.Text);
                if (v == S.Get(key)) return;
                S.Set(key, v); SaveQuiet();
            };
            refreshers.Add(delegate { if (!t.Focused && clean(t.Text) != S.Get(key)) { comboQuiet = true; try { t.Text = S.Get(key); } finally { comboQuiet = false; } } });
            p.Controls.Add(t);
            y += 34;
            y = helpKey != null ? AddHelp(p, T.Get(helpKey), y - 2, 250) : y + 6;
            RowControls(rowKey ?? key, p, c0, y0, y);
            return y;
        }
        int AddCheck(Panel p, string labelKey, string helpKey, string key, string onValue, int y)
        {
            int c0 = p.Controls.Count, y0 = y;
            var c = new CheckBox { Text = T.Get(labelKey), AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text, Checked = S.Get(key) == onValue };
            c.CheckedChanged += delegate
            {
                if (comboQuiet) return;
                S.Set(key, c.Checked ? onValue : ""); SaveQuiet();
                BeginInvoke((MethodInvoker)RefreshControls);   // rows that depend on it (mouse steering's speed)
            };
            refreshers.Add(delegate { bool on = S.Get(key) == onValue; if (c.Checked != on) c.Checked = on; });
            p.Controls.Add(c);
            y += 30;
            y = helpKey != null ? AddHelp(p, T.Get(helpKey), y - 4, 20) : y + 4;
            RowControls(key, p, c0, y0, y);
            return y;
        }
        // A heading or a line of its own that no setting owns, hidden by RowIdle(key) like a row.
        void Own(string key, Panel p, int c0, int y0, int y1) { RowControls(key, p, c0, y0, y1); }
        void SaveQuiet() { try { S.Save(); } catch { } }

        // A combo set back by the launcher, without saving or asking anything.
        void PutBack(ComboBox cb, int i)
        {
            comboQuiet = true;
            try { cb.SelectedIndex = i; } finally { comboQuiet = false; }
        }

        // Sets a setting's combo to the choice with this value, as if picked (saved), or just the setting when it
        // has no combo now.
        void SetChoice(string key, string value)
        {
            ComboBox cb;
            if (combos.TryGetValue(key, out cb) && !cb.IsDisposed)
                for (int i = 0; i < cb.Items.Count; i++)
                    if (((Choice)cb.Items[i]).Value == value) { if (cb.SelectedIndex != i) cb.SelectedIndex = i; return; }
            S.Set(key, value); SaveQuiet();
        }

        // Dark dropdowns: Windows draws DropDownList boxes in light colours unless they're drawn by hand. A choice
        // whose add-on isn't there is drawn greyed.
        internal static void DrawDarkItem(object sender, DrawItemEventArgs e)
        {
            var cb = (ComboBox)sender;
            bool hot = (e.State & DrawItemState.Selected) != 0 && (e.State & DrawItemState.ComboBoxEdit) == 0;
            var ch = e.Index >= 0 ? cb.Items[e.Index] as Choice : null;
            bool off = (ch != null && ch.Off) || !cb.Enabled;
            // The highlighted choice in blue, as in the game's menu (red is kept for a real failure).
            using (var b = new SolidBrush(hot ? (off ? Look.NavHot : Look.Blue) : Look.Panel)) e.Graphics.FillRectangle(b, e.Bounds);
            if (e.Index >= 0)
                TextRenderer.DrawText(e.Graphics, cb.Items[e.Index].ToString(), cb.Font, new Rectangle(e.Bounds.X + 6, e.Bounds.Y, e.Bounds.Width - 6, e.Bounds.Height),
                                      off ? Color.FromArgb(98, 103, 118) : Look.Text, TextFormatFlags.VerticalCenter | TextFormatFlags.Left | TextFormatFlags.EndEllipsis);
        }

        [DllImport("dwmapi.dll")] static extern int DwmSetWindowAttribute(IntPtr h, int attr, ref int v, int size);
        [DllImport("uxtheme.dll", CharSet = CharSet.Unicode)] static extern int SetWindowTheme(IntPtr h, string app, string id);
        protected override void OnHandleCreated(EventArgs e)
        {
            base.OnHandleCreated(e);
            try { int on = 1; if (DwmSetWindowAttribute(Handle, 20, ref on, 4) != 0) DwmSetWindowAttribute(Handle, 19, ref on, 4); } catch { }
        }
        static void DarkScroll(Control c)
        {
            c.HandleCreated += delegate { try { SetWindowTheme(c.Handle, "DarkMode_Explorer", null); } catch { } };
        }

        // -- pages --
        Panel BuildPlayPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.play"), y);
            var summary = new Label { ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y), MaximumSize = new Size(700, 0), Font = Look.F(10.5f, FontStyle.Regular) };
            p.Controls.Add(summary);
            // Under the settings: how to reach the game's own settings, and what would stop the game (not installed,
            // its data missing or in pieces), in plain text: Play is greyed while it can't start.
            var menu = new Label { ForeColor = Look.Dim, AutoSize = true, Location = new Point(0, y + 150), MaximumSize = new Size(700, 0), Font = Look.F(10f, FontStyle.Regular) };
            var warn = new Label { ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y + 186), MaximumSize = new Size(700, 0), Font = Look.F(10f, FontStyle.Regular) };
            p.Controls.Add(menu); p.Controls.Add(warn);
            // The game's trophies: how many are earned, and the list (only when this install has the game's trophy file).
            var troLine = new Label { ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y + 246), Font = Look.F(10f, FontStyle.Regular), Visible = false };
            var troBtn = new FlatButton(T.Get("tro.button"), Look.Panel, Look.NavHot) { Location = new Point(0, y + 274), Size = new Size(170, 32), Visible = false };
            troBtn.Click += delegate { OpenTrophies(); };
            p.Controls.Add(troLine); p.Controls.Add(troBtn);
            Action trophies = delegate
            {
                TrophySet set = TrophySet.Load(P, T.Lang, false);
                troLine.Visible = troBtn.Visible = set != null;
                if (set != null) troLine.Text = string.Format(T.Get("tro.line"), set.Earned, set.List.Count);
            };
            Action refresh = delegate { summary.Text = Summary(); menu.Text = string.Format(T.Get("menukey"), MenuKeys()); warn.Text = Warning(); RefreshPlayButton(); trophies(); };
            p.VisibleChanged += delegate { if (p.Visible) refresh(); };
            playRefresh = refresh;
            refresh();
            return p;
        }

        void OpenTrophies()
        {
            TrophySet set = TrophySet.Load(P, T.Lang, true);
            if (set == null) return;
            using (var f = new TrophiesForm(set)) f.ShowDialog(this);
        }

        // The languages of the game's own list (gt5_settings_table.h, k_ch_lang).
        static Choice[] LangChoices()
        {
            return new[] {
                new Choice("", T.Get("lang.system")), new Choice("en", "English (US)"), new Choice("en-gb", "English (UK)"),
                new Choice("fr", "Français"), new Choice("es", "Español"), new Choice("de", "Deutsch"), new Choice("it", "Italiano"),
                new Choice("nl", "Nederlands"), new Choice("pt", "Português"), new Choice("pt-br", "Português (Brasil)"),
                new Choice("ru", "Русский"), new Choice("pl", "Polski"), new Choice("tr", "Türkçe"), new Choice("fi", "Suomi"),
                new Choice("sv", "Svenska"), new Choice("da", "Dansk"), new Choice("no", "Norsk"), new Choice("ja", "日本語"),
                new Choice("ko", "한국어"), new Choice("zh-t", "中文（繁體）"), new Choice("zh-s", "中文（简体）") };
        }
        static string LabelOf(Choice[] list, string v)
        {
            foreach (var c in list) if (string.Equals(c.Value, v, StringComparison.OrdinalIgnoreCase)) return c.Label;
            return v;
        }

        // The menu key (GT5_MENU_KEY, F1 when not set) and the controller's buttons for it (GT5_MENU_PAD).
        string MenuKeys()
        {
            string k = S.Get("GT5_MENU_KEY").Trim();
            k = k == "" ? "F1" : KeyBinds.Pretty(KeyBinds.Canon(k) ?? k);
            string pad = S.Get("GT5_MENU_PAD").Trim().ToLowerInvariant();
            if (pad == "off") return k;
            return k + " (" + (pad == "l3r3" ? "L3 + R3" : pad == "guide" ? "Xbox button" : "Select + Start") + ")";
        }

        // What the game will start with, as it reads the settings.
        string Summary()
        {
            bool vk = VulkanChosen();
            // Vulkan draws the game's own 1080p mode for now (Resolution is greyed there).
            string t = Same("LD_RES_TARGET", S.Get("LD_RES_TARGET"));
            string res = vk || t == "" ? "1080p" : t == "720" ? "720p" : t == "1440" ? "1440p" : t == "2160" ? "4K" : t == "2880" ? "5K" : t;
            string wm = S.Get("GT5_LAUNCH_WINDOW").ToLowerInvariant();
            string win = wm == "borderless" ? T.Get("window.borderless") : wm == "max" ? T.Get("window.max") : T.Get("window.windowed");
            string size = S.Get("PS3_WINDOW_SIZE");
            if (wm != "borderless" && wm != "max" && size != "") win += ", " + Unlisted("PS3_WINDOW_SIZE", size);
            string wheel = IsOn(S.Get("PS3_MOUSE_STEER")) ? T.Get("mouse.short") : IsOn(S.Get("PS3_PAD_STEER")) ? T.Get("padsteer.short") : S.Get("PS3_WHEEL").ToLowerInvariant() == "off" ? T.Get("off") : T.Get("wheel.on");
            var sb = new StringBuilder();
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("renderer"), T.Get(vk ? "renderer.vk" : "renderer.dx12")));
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("res"), res));
            if (S.Get("PS3_VIDEO_MODE") == "720") sb.AppendLine(string.Format("{0}:  {1}", T.Get("vmode"), "720p"));
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("window"), win));
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("speed"), T.Get(S.Get("GT5_SPEED") == "30" ? "speed.30" : "speed.full")));
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("wheel"), wheel));
            sb.AppendLine(string.Format("{0}:  {1}", T.Get("lang"), LabelOf(LangChoices(), S.Get("PS3_LANG"))));
            return sb.ToString();
        }

        string Warning()
        {
            if (!File.Exists(P.Exe)) return T.Get("notbuilt");
            if (!File.Exists(P.Elf)) return T.Get("noelf");
            if (!File.Exists(P.Vol)) return T.Get(P.VolInPieces() ? "volparts.page" : "novol");
            return "";
        }

        // Play only when the game can start (and nothing else runs): a missing part is said on the Play page.
        bool CanStart() { return File.Exists(P.Exe) && File.Exists(P.Elf) && (File.Exists(P.Vol) || (P.VolInPieces() && File.Exists(P.FixFiles))); }
        void RefreshPlayButton()
        {
            if (playButton == null || playButton.IsDisposed) return;
            playButton.Enabled = !running && CanStart();
        }

        Panel BuildDisplayPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.display"), y);
            // The renderers this gt5.exe has: Vulkan is built in by setup and updates (build\SDL2.dll says so); a game
            // built without it (its libraries couldn't be had) lists DirectX 12 alone until the next update adds it.
            if (VulkanBuilt())
            {
                y = AddCombo(p, "renderer", null, "GT5_RENDERER", new[] { new Choice("", T.Get("renderer.dx12")), new Choice("vulkan", T.Get("renderer.vk")) }, y);
                // While Vulkan is chosen, one line says why some rows below are greyed.
                int c0 = p.Controls.Count, y0 = y;
                y = AddHelp(p, T.Get("renderer.dx12only"), y - 4, 250) + 4;
                Own("renderer.note", p, c0, y0, y);
            }
            else
            {
                p.Controls.Add(new Label { Text = T.Get("renderer"), AutoSize = true, Location = new Point(0, y + 4), ForeColor = Look.Text });
                p.Controls.Add(new Label { Text = T.Get("renderer.dx12"), AutoSize = true, Location = new Point(256, y + 4), ForeColor = Look.Text });
                y += 40;
            }
            // The rows in the game's order (its Display page, then its Performance page's Frame rate). One Resolution:
            // the renderer scales the game's video mode (1080p unless Game's video mode, below, says 720p) to it.
            y = AddCombo(p, "res", null, "LD_RES_TARGET", new[] { new Choice("240", "240p"), new Choice("360", "360p"), new Choice("480", "480p"), new Choice("540", "540p"),
                new Choice("720", "720p"), new Choice("", "1080p"), new Choice("1440", "1440p"), new Choice("2160", "4K"), new Choice("2880", "5K") }, y);
            // Anti-aliasing: the game's own SMAA on any PC, NVIDIA DLSS on a PC with an NVIDIA RTX card, AMD FSR on any
            // (all DirectX 12). It never asks: without its add-on a mode is greyed; the row under it adds DLSS, the
            // Generator row's adds FSR. (The game's FXAA and MSAA entries can't be picked anywhere yet.)
            var dlss = addons.Find(delegate (Addon a) { return a.Id == "dlss"; });
            var fsr = addons.Find(delegate (Addon a) { return a.Id == "fsr"; });
            var aas = new List<Choice> { new Choice("", T.Get("aa.off")), new Choice("smaa", T.Get("aa.smaa")) };
            if (dlss != null)
            {
                aas.Add(new Choice("dlss_q", T.Get("aa.q")) { Needs = dlss }); aas.Add(new Choice("dlss_b", T.Get("aa.b")) { Needs = dlss });
                aas.Add(new Choice("dlss_p", T.Get("aa.p")) { Needs = dlss }); aas.Add(new Choice("dlss_u", T.Get("aa.u")) { Needs = dlss });
                aas.Add(new Choice("dlaa", T.Get("aa.dlaa")) { Needs = dlss });
            }
            if (fsr != null)
            {
                aas.Add(new Choice("fsr_q", T.Get("aa.fsr_q")) { Needs = fsr }); aas.Add(new Choice("fsr_b", T.Get("aa.fsr_b")) { Needs = fsr });
                aas.Add(new Choice("fsr_p", T.Get("aa.fsr_p")) { Needs = fsr }); aas.Add(new Choice("fsr_aa", T.Get("aa.fsr_aa")) { Needs = fsr });
            }
            y = AddCombo(p, "aa", null, "LD_AA", aas.ToArray(), y);
            if (dlss != null) y = AddAddonRow(p, dlss, y);   // part of the Anti-aliasing row (Addon.ForKey)
            // Shadows: DirectX 12 draws the sun's shadow map at 2x (High, the default) or 4x with soft edges.
            y = AddCombo(p, "shadows", null, "LD_SHADOWS", new[] { new Choice("standard", T.Get("shadows.standard")), new Choice("", T.Get("shadows.high")), new Choice("ultra", T.Get("shadows.ultra")) }, y);
            // New shaders: wait for them, or build them in the background (DirectX 12; Vulkan always builds in the background).
            y = AddCombo(p, "shaders", null, "LD_SHADERS", ShadersBgDefault
                ? new[] { new Choice("", T.Get("shaders.bg")), new Choice("wait", T.Get("shaders.wait")) }
                : new[] { new Choice("", T.Get("shaders.wait")), new Choice("bg", T.Get("shaders.bg")) }, y);
            p.VisibleChanged += delegate { if (p.Visible) RefreshAddons(); };
            // Frame generation, as in the game's menu: one switch; the generator (automatic unless one is named;
            // NVIDIA's and AMD's each need their add-on) and the multiplier only while it is on.
            y = AddCombo(p, "framegen", null, "LD_FRAMEGEN", new[] { new Choice("", T.Get("fg.off")), new Choice("1", T.Get("fg.on")) }, y);
            // NVIDIA's generator only on a card that runs it (an RTX 40 series or newer).
            var gens = new List<Choice> { new Choice("", T.Get("fgmethod.auto")) };
            if (dlss != null && Gpu.RtxFrameGen) gens.Add(new Choice("dlss", "NVIDIA DLSS") { Needs = dlss });
            gens.Add(new Choice("fsr", "AMD FSR 3") { Needs = fsr });
            gens.Add(new Choice("2", T.Get("fgmethod.builtin")));
            y = AddCombo(p, "fgmethod", null, "LD_FG_METHOD", gens.ToArray(), y);
            y = AddAddonRow(p, fsr, y);   // part of the Generator row (Addon.ForKey)
            // 3x and 4x: the built-in generator (the others make one frame between two: the row goes, as in the game).
            y = AddCombo(p, "fgmult", null, "LD_FRAMEGEN_MULT", new[] { new Choice("2", "2x"), new Choice("3", "3x"), new Choice("4", "4x") }, y);
            // Vertical sync, as the game's menu has it (LD_PRESENT_SYNC: on unless 0). Off lets a G-Sync / FreeSync
            // screen follow uneven frames (it tears on a fixed-refresh one).
            y = AddCombo(p, "vsync", null, "LD_PRESENT_SYNC", new[] { new Choice("", T.Get("vsync.on")), new Choice("0", T.Get("vsync.off")) }, y);
            y = AddCombo(p, "window", "window.help", "GT5_LAUNCH_WINDOW", new[] { new Choice("windowed", T.Get("window.windowed")), new Choice("max", T.Get("window.max")), new Choice("borderless", T.Get("window.borderless")) }, y);
            // [mon] (#89) The monitor the game opens on (libs\video\display_aspect.c, PS3_MONITOR: the n of \\.\DISPLAYn).
            y = AddCombo(p, "monitor", "monitor.help", "PS3_MONITOR", MonitorChoices(), y);
            y = AddCombo(p, "size", "size.help", "PS3_WINDOW_SIZE", WindowSizes(), y);
            y = AddCombo(p, "shape", "shape.help", "PS3_ASPECT", new[] { new Choice("auto", T.Get("shape.auto")), new Choice("16:9", "16:9"), new Choice("21:9", "21:9"), new Choice("32:9", "32:9") }, y);
            // [vmode] (#64) The video mode the game is offered (PS3_VIDEO_MODE, libs\video\cellVideoOut.c). 1080p draws
            // the race 1280 pixels across and, on a wider screen, stretches it; 720p draws it at the screen's shape
            // (display_aspect.c, up to 1920x720), measured much sharper across at 21:9 (TacticalTurtleneck, 9 Dec).
            y = AddCombo(p, "vmode", "vmode.help", "PS3_VIDEO_MODE", new[] { new Choice("1080", T.Get("vmode.1080")), new Choice("720", T.Get("vmode.720")) }, y);
            // [fill] LD_FILL (on unless 0): GT5 draws inside a 90 % frame with a black border; on, the window shows only
            // the part drawn in (enlarged by 1/0.9); off, the whole frame 1:1, border and all (JohnnyGusta, #ideas, 6 Dec).
            y = AddCombo(p, "fill", null, "LD_FILL", new[] { new Choice("", T.Get("fill.on")), new Choice("0", T.Get("fill.off")) }, y);
            // [conv] The game's copy of the 3D scene to the screen sets the RSX kernel filter; read as point unless
            // LD_CONV_FILTER=linear (rsx_live_draw.c decode_sampler; steiner_77's blocky rain drops, 9 Dec). A test.
            y = AddCheck(p, "conv", "conv.help", "LD_CONV_FILTER", "linear", y);
            // Frame rate: 30 fps is the game's own 30 frames a second, at real speed (its half rate: the game's menu,
            // Performance page; libs\video\rsx_frame_rate.c). Frame generation, above, doubles either.
            y = AddCombo(p, "speed", null, "GT5_SPEED", new[] { new Choice("", T.Get("speed.full")), new Choice("30", T.Get("speed.30")) }, y);
            // The colour look (GT5\src\menu\gt5_look_dx12.cpp, DirectX 12): a named look ("" = none), and four numbers
            // on top of it (nothing written = the game's own: 100, 100, 0, 0).
            y = AddHeading(p, T.Get("colours"), y + 10);
            y = AddCombo(p, "collook", "collook.help", "GT5_LOOK", new[] { new Choice("", T.Get("cockpit.game")), new Choice("vivid", T.Get("collook.vivid")),
                new Choice("warm", T.Get("collook.warm")), new Choice("cool", T.Get("collook.cool")), new Choice("soft", T.Get("collook.soft")),
                new Choice("mono", T.Get("collook.mono")) }, y);
            y = AddNumber(p, "lcolour", null, "GT5_LOOK_COLOUR", 0m, 200m, 5m, 100m, 0, "%", y);
            y = AddNumber(p, "lcontrast", null, "GT5_LOOK_CONTRAST", 50m, 150m, 2m, 100m, 0, "%", y);
            y = AddNumber(p, "lbright", null, "GT5_LOOK_BRIGHT", -20m, 20m, 1m, 0m, 0, "", y);
            y = AddNumber(p, "lwarm", "lnums.help", "GT5_LOOK_WARM", -20m, 20m, 1m, 0m, 0, "", y);
            // The old-console picture (gt5_look_dx12.cpp, the same pass): big pixels, fewer colours. "" = off.
            y = AddCombo(p, "lpixels", "lpixels.help", "GT5_LOOK_PIXELS", new[] { new Choice("", T.Get("lpixels.off")), new Choice("480", T.Get("lpixels.480")),
                new Choice("360", T.Get("lpixels.360")), new Choice("240", T.Get("lpixels.240")), new Choice("144", T.Get("lpixels.144")) }, y + 4);
            return p;
        }

        // Detail: what a slow PC can leave out. Each row is one of the game's own settings.bat keys and is also in the
        // game's menu (F1: Performance and Display pages); nothing is changed until the player picks something.
        // Car and track detail and the cars' passes are game-side (GT5\src\gt5_carlod.cpp) and work with either
        // renderer; the two texture rows are the renderers' samplers (LD_TEX_DETAIL, LD_TEX_FILTER), from the next start.
        // The one Detail setting (GT5_DETAIL): a step writes the settings in DetailTable; nothing in the game reads the
        // key itself. The game's menu has the same table (k_detail_keys in GT5\src\menu\gt5_menu_ui.cpp): change both
        // together. "^" = the player's own value stays, unless it is one a step puts there (then back to the game's).
        static readonly string[] DetailSteps = { "", "lighter", "light", "vlight", "1999" };
        static readonly string[][] DetailTable =
        {
            new[] { "PS3_CAR_DETAIL",     "",  "50",       "50",       "35",       "10" },
            new[] { "PS3_WORLD_DETAIL",   "",  "",         "50",       "35",       "10" },
            new[] { "PS3_SHADOW_DIST",    "",  "",         "75",       "50",       "25" },
            new[] { "PS3_SHADOW_CASCADES", "", "",         "",         "2",        "1" },
            new[] { "PS3_LIGHT_SHADOWS",  "",  "",         "",         "1",        "0" },
            new[] { "PS3_WORLD_ROUGHEST", "",  "",         "",         "",         "1" },
            new[] { "PS3_NO_CROWD",       "",  "",         "1",        "1",        "1" },
            new[] { "PS3_NO_WINDOW_FX",   "",  "",         "",         "1",        "1" },
            new[] { "PS3_NO_MIRROR",      "",  "",         "",         "",         "1" },
            new[] { "PS3_SHADOW_RATE",    "",  "",         "",         "",         "" },
            new[] { "PS3_ENVMAP_RATE",    "",  "",         "",         "4",        "8" },
            new[] { "LD_SHADOWS",         "^", "standard", "standard", "standard", "standard" },
            new[] { "PS3_CAR_NO_REFLECT", "",  "",         "1",        "1",        "1" },
            new[] { "PS3_CAR_NO_SHADOW",  "",  "",         "",         "1",        "1" },
            new[] { "GT5_SPEED",          "",  "",         "",         "30",       "30" },
            new[] { "LD_RES_TARGET",      "^", "^",        "^",        "720",      "240" },
            new[] { "LD_TEX_DETAIL",      "",  "",         "",         "half",     "quarter" },
            new[] { "LD_TEX_FILTER",      "^", "^",        "^",        "^",        "sharp" },
            new[] { "GT5_LOOK_PIXELS",    "^", "^",        "^",        "^",        "240" },
        };
        string DetailStored(string key)
        {
            string v = (S.Get(key) ?? "").Trim();
            return key == "LD_RES_TARGET" && v == "1080" ? "" : v;
        }
        static bool DetailLadderValue(string[] row, string cur)
        {
            for (int i = 1; i < row.Length; i++) if (row[i] != "" && row[i] != "^" && row[i] == cur) return true;
            return false;
        }
        bool DetailHolds(int step)
        {
            foreach (var row in DetailTable)
            {
                string cur = DetailStored(row[0]), want = row[1 + step];
                if (want == "^") { if (DetailLadderValue(row, cur)) return false; }
                else if (cur != want) return false;
            }
            return true;
        }
        void DetailApply(int step)
        {
            foreach (var row in DetailTable)
            {
                string cur = DetailStored(row[0]), want = row[1 + step];
                if (want == "^") { if (DetailLadderValue(row, cur)) S.Set(row[0], ""); }
                else if (cur != want) S.Set(row[0], want);
            }
        }
        // A step whose settings no longer hold (a row changed by hand, here or in the game's menu) becomes Custom.
        void DetailSync()
        {
            int i = Array.IndexOf(DetailSteps, S.Get("GT5_DETAIL"));
            if (i >= 0 && !DetailHolds(i)) { S.Set("GT5_DETAIL", "custom"); SaveQuiet(); }
        }

        Panel BuildDetailPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("detail.title"), y);
            y = AddHelp(p, T.Get("detail.intro"), y, 0) + 6;
            refreshers.Add(DetailSync);   // before the list's own refresher, which then shows what this left
            DetailSync();
            y = AddCombo(p, "detail", "detail.help", "GT5_DETAIL", new[] { new Choice("", T.Get("detail.orig")), new Choice("lighter", T.Get("detail.lighter")),
                new Choice("light", T.Get("detail.light")), new Choice("vlight", T.Get("detail.vlight")), new Choice("1999", "1999"), new Choice("custom", T.Get("detail.custom")) }, y);
            combos["GT5_DETAIL"].SelectedIndexChanged += delegate
            {
                if (comboQuiet) return;
                int i = Array.IndexOf(DetailSteps, S.Get("GT5_DETAIL"));
                if (i < 0) return;
                DetailApply(i); SaveQuiet();
                BeginInvoke((MethodInvoker)RefreshControls);
            };
            y = AddCheck(p, "autodetail", "autodetail.help", "GT5_AUTO_DETAIL", "1", y + 2);   // [gov] not in DetailTable
            y += 6;
            Func<string, Choice[]> percent = delegate (string key)
            {
                return new[] { new Choice("", T.Get("cockpit.game")), new Choice("200", T.Get("det.200")), new Choice("140", "140 %"), new Choice("70", "70 %"),
                               new Choice("50", T.Get("det.50")), new Choice("35", "35 %"), new Choice("20", "20 %"), new Choice("10", T.Get("det.10")) };
            };
            y = AddCombo(p, "racecars", "racecars.help", "PS3_RACE_CARS", new[] { new Choice("", T.Get("cockpit.game")), new Choice("12", "12"),
                new Choice("8", "8"), new Choice("6", "6"), new Choice("4", "4") }, y);
            y = AddCombo(p, "cardetail", "cardetail.help", "PS3_CAR_DETAIL", percent("car"), y);
            y = AddCombo(p, "worlddetail", "worlddetail.help", "PS3_WORLD_DETAIL", percent("world"), y);
            y = AddCombo(p, "shadowdist", "shadowdist.help", "PS3_SHADOW_DIST", new[] { new Choice("", T.Get("cockpit.game")), new Choice("75", "75 %"),
                new Choice("50", "50 %"), new Choice("25", "25 %"), new Choice("10", "10 %") }, y);
            y = AddCombo(p, "shadowlayers", "shadowlayers.help", "PS3_SHADOW_CASCADES", new[] { new Choice("", T.Get("cockpit.game")), new Choice("2", "2"), new Choice("1", "1"), new Choice("0", T.Get("off")) }, y);
            y = AddCombo(p, "lampshadows", "lampshadows.help", "PS3_LIGHT_SHADOWS", new[] { new Choice("", T.Get("cockpit.game")), new Choice("1", T.Get("lampshadows.one")),
                new Choice("0", T.Get("chead.none")) }, y);
            y = AddCombo(p, "shadowrate", "shadowrate.help", "PS3_SHADOW_RATE", new[] { new Choice("", T.Get("redraw.every")), new Choice("2", T.Get("redraw.30")), new Choice("4", T.Get("redraw.15")), new Choice("8", T.Get("redraw.8")) }, y);
            y = AddCombo(p, "envrate", "envrate.help", "PS3_ENVMAP_RATE", new[] { new Choice("", T.Get("redraw.every")), new Choice("2", T.Get("redraw.30")), new Choice("4", T.Get("redraw.15")), new Choice("8", T.Get("redraw.8")) }, y);
            y = AddCheck(p, "roughest", "roughest.help", "PS3_WORLD_ROUGHEST", "1", y + 4);
            y = AddCheck(p, "nomirror", "nomirror.help", "PS3_NO_MIRROR", "1", y);
            y = AddCheck(p, "nocrowd", "nocrowd.help", "PS3_NO_CROWD", "1", y);
            y = AddCheck(p, "noglassfx", "noglassfx.help", "PS3_NO_WINDOW_FX", "1", y);
            y = AddCheck(p, "nointerior", "nointerior.help", "PS3_NO_INTERIOR", "1", y);
            y = AddCheck(p, "carnoshadow", "carnoshadow.help", "PS3_CAR_NO_SHADOW", "1", y);
            y = AddCombo(p, "carshadownear", "carshadownear.help", "PS3_CAR_SHADOW_NEAR", new[] { new Choice("", T.Get("csn.all")), new Choice("5", T.Get("csn.5")),
                new Choice("3", T.Get("csn.3")), new Choice("1", T.Get("csn.1")), new Choice("0", T.Get("csn.0")) }, y);
            y = AddCombo(p, "carshadowdist", "carshadowdist.help", "PS3_CAR_SHADOW_DIST", new[] { new Choice("", T.Get("csd.any")), new Choice("80", "80 m"),
                new Choice("50", "50 m"), new Choice("30", "30 m"), new Choice("15", "15 m") }, y);
            y = AddCheck(p, "carnoreflect", "carnoreflect.help", "PS3_CAR_NO_REFLECT", "1", y);
            y = AddCombo(p, "texdetail", "texdetail.help", "LD_TEX_DETAIL", new[] { new Choice("", T.Get("texdetail.full")), new Choice("half", T.Get("texdetail.half")),
                new Choice("quarter", T.Get("texdetail.quarter")), new Choice("eighth", T.Get("texdetail.eighth")) }, y + 4);
            y = AddCombo(p, "texfilter", "texfilter.help", "LD_TEX_FILTER", new[] { new Choice("", T.Get("texfilter.smooth")), new Choice("sharp", T.Get("texfilter.sharp")) }, y);
            y = AddHelp(p, T.Get("detail.more"), y + 6, 0);
            return p;
        }

        // [mon] Each monitor as Windows numbers it (Screen.DeviceName \\.\DISPLAYn, the n the game looks for), "" = the one
        // the mouse is on when the game opens (where Play was pressed), as before there was a choice.
        static Choice[] MonitorChoices()
        {
            var l = new List<Choice> { new Choice("", T.Get("monitor.mouse")) };
            var mons = new List<KeyValuePair<int, Screen>>();
            foreach (var s in Screen.AllScreens)
            {
                int i = s.DeviceName.IndexOf("DISPLAY", StringComparison.OrdinalIgnoreCase), n;
                if (i >= 0 && int.TryParse(s.DeviceName.Substring(i + 7), out n) && n > 0) mons.Add(new KeyValuePair<int, Screen>(n, s));
            }
            mons.Sort((a, b) => a.Key.CompareTo(b.Key));
            foreach (var m in mons)
                l.Add(new Choice(m.Key.ToString(), m.Key + ":  " + m.Value.Bounds.Width + " x " + m.Value.Bounds.Height + (m.Value.Primary ? "  " + T.Get("monitor.main") : "")));
            return l.ToArray();
        }

        // The game's window sizes that fit on one of this PC's screens (a size larger than every screen can't be shown).
        static Choice[] WindowSizes()
        {
            int mw = 0, mh = 0;
            foreach (var s in Screen.AllScreens) { mw = Math.Max(mw, s.Bounds.Width); mh = Math.Max(mh, s.Bounds.Height); }
            var l = new List<Choice> { new Choice("", T.Get("size.default")) };
            foreach (var z in new[] { new[] { "1280", "720", "" }, new[] { "1600", "900", "" }, new[] { "1920", "1080", "" }, new[] { "2560", "1440", "" },
                                      new[] { "2560", "1080", " (21:9)" }, new[] { "3440", "1440", " (21:9)" }, new[] { "3840", "2160", "" } })
                if (mw == 0 || (int.Parse(z[0]) <= mw && int.Parse(z[1]) <= mh)) l.Add(new Choice(z[0] + "x" + z[1], z[0] + " x " + z[1] + z[2]));
            return l.ToArray();
        }

        // -- camera presets --
        // A preset is a set of the Camera settings under one name: the launcher's own ones below, and the player's,
        // kept one per line in GT5\camera_presets.txt as  name<TAB>KEY=value;KEY=value  (a key left out = as in the
        // game). Picking one writes its values to the settings; nothing else knows about presets.
        static readonly string[] CamKeys = { "PS3_COCKPIT_FOV", "PS3_OUTSIDE_FOV", "PS3_COCKPIT_SEAT", "PS3_COCKPIT_HEIGHT",
                                             "PS3_COCKPIT_HEAD", "PS3_COCKPIT_LEVEL", "PS3_COCKPIT_LOOK",
                                             "PS3_CHASE_DIST", "PS3_CHASE_HEIGHT" };
        class CamPreset
        {
            public string Name = ""; public bool Own, Custom;
            public readonly Dictionary<string, string> V = new Dictionary<string, string>();
            public string Get(string k) { string v; return V.TryGetValue(k, out v) ? v : ""; }
            public override string ToString() { return Name; }
        }
        string CamPresetFile() { return Path.Combine(P.Gt5, "camera_presets.txt"); }
        static CamPreset CamBuiltIn(string nameKey, params string[] kv)
        {
            var c = new CamPreset { Name = T.Get(nameKey) };
            for (int i = 0; i + 1 < kv.Length; i += 2) c.V[kv[i]] = kv[i + 1];
            return c;
        }
        // A value as the Camera settings hold them: a number, at most a sign and a point with it.
        static string CamClean(string v)
        {
            var sb = new StringBuilder();
            foreach (char ch in v.Trim())
                if (sb.Length < 8 && ((ch >= '0' && ch <= '9') || ch == '-' || ch == '.')) sb.Append(ch);
            return sb.ToString();
        }
        List<CamPreset> CamPresets()
        {
            var list = new List<CamPreset>
            {
                CamBuiltIn("cockpit.game"),
                CamBuiltIn("cpreset.sim", "PS3_COCKPIT_FOV", "-10", "PS3_COCKPIT_HEAD", "0", "PS3_COCKPIT_LEVEL", "1"),
                CamBuiltIn("cpreset.wide", "PS3_COCKPIT_FOV", "20", "PS3_OUTSIDE_FOV", "10"),
                CamBuiltIn("cpreset.steady", "PS3_COCKPIT_HEAD", "25", "PS3_COCKPIT_LEVEL", "1"),
                CamBuiltIn("cpreset.turns", "PS3_COCKPIT_LOOK", "20"),
            };
            try
            {
                string f = CamPresetFile();
                if (File.Exists(f))
                    foreach (string line in File.ReadAllLines(f, Encoding.UTF8))
                    {
                        int tab = line.IndexOf('\t');
                        if (tab <= 0) continue;
                        var c = new CamPreset { Name = line.Substring(0, tab).Trim(), Own = true };
                        foreach (string part in line.Substring(tab + 1).Split(';'))
                        {
                            int eq = part.IndexOf('=');
                            if (eq <= 0) continue;
                            string k = part.Substring(0, eq).Trim();
                            if (Array.IndexOf(CamKeys, k) >= 0) c.V[k] = CamClean(part.Substring(eq + 1));
                        }
                        if (c.Name != "") list.Add(c);
                    }
            }
            catch { }
            return list;
        }
        void CamPresetsWrite(List<CamPreset> list)
        {
            var sb = new StringBuilder();
            foreach (var c in list)
            {
                if (!c.Own) continue;
                var parts = new List<string>();
                foreach (string k in CamKeys) if (c.Get(k) != "") parts.Add(k + "=" + c.Get(k));
                sb.Append(c.Name).Append('\t').Append(string.Join(";", parts.ToArray())).Append("\r\n");
            }
            try { File.WriteAllText(CamPresetFile(), sb.ToString(), new UTF8Encoding(false)); } catch { }
        }
        bool CamMatches(CamPreset c)
        {
            foreach (string k in CamKeys) if (S.Get(k) != c.Get(k)) return false;
            return true;
        }
        // The preset row over the Camera settings: the list (the preset the settings match now, or "Your own
        // settings"), Remove for one of the player's, and a name with Save for the settings as they are.
        int AddCameraPresets(Panel p, int y)
        {
            p.Controls.Add(new Label { Text = T.Get("cpreset"), AutoSize = true, Location = new Point(0, y + 4), ForeColor = Look.Text });
            var cb = new ComboBox { DropDownStyle = ComboBoxStyle.DropDownList, FlatStyle = FlatStyle.Flat, BackColor = Look.Panel, ForeColor = Look.Text, Location = new Point(250, y), Width = 300,
                                    DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 22 };
            cb.DrawItem += DrawDarkItem;
            WheelScrollsPage(cb);
            var del = new FlatButton(T.Get("mods.remove"), Look.Panel, Look.NavHot) { Location = new Point(560, y - 1), Size = new Size(120, 28) };
            p.Controls.Add(new Label { Text = T.Get("cpreset.saveas"), AutoSize = true, Location = new Point(0, y + 38), ForeColor = Look.Text });
            var name = new TextBox { MaxLength = 32, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle, Location = new Point(250, y + 35), Width = 300 };
            var save = new FlatButton(T.Get("cs.save"), Look.Panel, Look.NavHot) { Location = new Point(560, y + 33), Size = new Size(120, 28) };
            var quiet = new[] { false };
            MethodInvoker fill = delegate
            {
                quiet[0] = true;
                try
                {
                    cb.Items.Clear();
                    var list = CamPresets();
                    int sel = -1;
                    foreach (var c in list) cb.Items.Add(c);
                    for (int i = 0; i < list.Count && sel < 0; i++) if (list[i].Own && CamMatches(list[i])) sel = i;   // the player's own first
                    for (int i = 0; i < list.Count && sel < 0; i++) if (CamMatches(list[i])) sel = i;
                    if (sel < 0) { cb.Items.Insert(0, new CamPreset { Name = T.Get("cpreset.custom"), Custom = true }); sel = 0; }
                    cb.SelectedIndex = sel;
                    var cur = cb.SelectedItem as CamPreset;
                    del.Enabled = cur != null && cur.Own;
                }
                finally { quiet[0] = false; }
            };
            cb.SelectedIndexChanged += delegate
            {
                if (quiet[0] || comboQuiet) return;
                var c = cb.SelectedItem as CamPreset;
                if (c == null || c.Custom) return;
                foreach (string k in CamKeys) S.Set(k, c.Get(k));
                SaveQuiet();
                BeginInvoke((MethodInvoker)RefreshControls);
            };
            save.Click += delegate
            {
                string n = name.Text.Replace('\t', ' ').Trim();
                if (n == "") { name.Focus(); return; }
                var list = CamPresets();
                list.RemoveAll(delegate(CamPreset c) { return c.Own && string.Equals(c.Name, n, StringComparison.OrdinalIgnoreCase); });
                var mine = new CamPreset { Name = n, Own = true };
                foreach (string k in CamKeys) mine.V[k] = S.Get(k);
                list.Add(mine);
                CamPresetsWrite(list);
                name.Text = "";
                fill();
            };
            del.Click += delegate
            {
                var c = cb.SelectedItem as CamPreset;
                if (c == null || !c.Own) return;
                var list = CamPresets();
                list.RemoveAll(delegate(CamPreset x) { return x.Own && x.Name == c.Name; });
                CamPresetsWrite(list);
                fill();
            };
            fill();
            refreshers.Add(delegate { fill(); });   // a Camera row changed: the preset the settings match now
            p.Controls.Add(cb); p.Controls.Add(del); p.Controls.Add(name); p.Controls.Add(save);
            return AddHelp(p, T.Get("cpreset.help"), y + 68, 250);
        }

        // "As in the game", then each step labelled with the text for its direction.
        Choice[] ChasePct()
        {
            var c = new List<Choice> { new Choice("", T.Get("cockpit.game")) };
            foreach (int v in new[] { 50, 60, 70, 80, 90, 110, 125, 150, 200 }) c.Add(new Choice(v.ToString(), v + " %"));
            return c.ToArray();
        }
        Choice[] CockpitChoices(int[] steps, string plusKey, string minusKey)
        {
            var c = new List<Choice> { new Choice("", T.Get("cockpit.game")) };
            foreach (int v in steps)
                c.Add(new Choice(v.ToString(), string.Format(T.Get(v > 0 ? plusKey : minusKey), Math.Abs(v))));
            return c.ToArray();
        }

        Panel BuildControlsPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.controls"), y);
            // A controller's triggers while driving (cellPad.c, PAD_TRIGGERS): as on a PS3 pad (the game's own layout,
            // the default), or throttle and brake.
            y = AddCombo(p, "triggers", null, "PAD_TRIGGERS", new[] { new Choice("", T.Get("triggers.ps3")), new Choice("drive", T.Get("triggers.drive")) }, y);
            // The game's button symbols (GT5\src\gt5_glyphs.cpp, GT5_BUTTON_SYMBOLS): the game's own (the default), an
            // Xbox pad's, the keys bound below, or by the device used last. The same row as in the game's menu.
            y = AddCombo(p, "symbols", null, "GT5_BUTTON_SYMBOLS", new[] { new Choice("", T.Get("symbols.game")), new Choice("xbox", T.Get("symbols.xbox")),
                new Choice("keys", T.Get("symbols.keys")), new Choice("auto", T.Get("symbols.auto")) }, y);
            y = AddCheck(p, "padbg", null, "PAD_BACKGROUND", "1", y);
            y = AddCheck(p, "clip", null, "PAD_CURSOR_CLIP", "1", y);
            y = AddCombo(p, "wheel", "wheel.help", "PS3_WHEEL", new[] { new Choice("", T.Get("wheel.on")), new Choice("off", T.Get("wheel.off")) }, y + 8);
            y = AddCombo(p, "range", "range.help", "PS3_WHEEL_RANGE", new[] { new Choice("", T.Get("size.default")), new Choice("270", "270°"), new Choice("540", "540°"), new Choice("720", "720°"), new Choice("900", "900°"), new Choice("1080", "1080°") }, y);
            var ffb = new List<Choice> { new Choice("", T.Get("size.default")) };
            for (int v = 100; v >= 0; v -= 10) ffb.Add(new Choice(v.ToString(), v + "%"));
            y = AddCombo(p, "ffb", null, "PS3_WHEEL_FFB", ffb.ToArray(), y);
            y = AddCheck(p, "ffbinv", null, "PS3_WHEEL_FFB_INVERT", "1", y);
            // [pedaldz] The first part of each pedal's travel reads as released (wheel_host_win.c pedal(); "" = 2 %).
            y = AddNumber(p, "pedaldz", null, "PS3_WHEEL_PEDAL_DEADZONE", 0m, 30m, 1m, 2m, 0, "%", y);
            y = AddCheck(p, "mouse", "mouse.help", "PS3_MOUSE_STEER", "1", y + 10);
            y = AddNumber(p, "msens", "msens.help", "PS3_MOUSE_STEER_SENS", 1m, 1000m, 0.5m, 100m, 1, "%", y);
            y = AddCombo(p, "mcenter", "mcenter.help", "PS3_MOUSE_STEER_CENTER", new[] { new Choice("", T.Get("off")), new Choice("50", T.Get("mcenter.slow")), new Choice("100", T.Get("mcenter.mid")), new Choice("200", T.Get("mcenter.fast")) }, y);
            // [padsteer] #86: the stick steers the emulated G27 in races, without the game's easing.
            y = AddCheck(p, "padsteer", "padsteer.help", "PS3_PAD_STEER", "1", y + 10);
            y = AddNumber(p, "padlock", null, "PS3_PAD_STEER_LOCK", 10m, 100m, 5m, 100m, 0, "%", y);
            y = AddKeyRows(p, y + 14);
            return p;
        }

        // -- keyboard keys: one row per PS3 button, labelled with what it does in GT5 --
        Dictionary<string, List<string>> keyMap;
        readonly Dictionary<string, FlatButton> keyButtons = new Dictionary<string, FlatButton>();
        string keyWait;        // the button waiting for a key, or null
        bool keyAdd;           // the key goes next to the ones there (right-click) instead of replacing them
        int keySwallowUp;      // the key just taken: its key-up isn't passed on (Alt's would open the menu)
        KeyCatcher catcher;

        // Takes the next key (or Mouse4/5) for the button waiting, before the controls see it: Tab, the
        // arrows and Alt never move the focus or open a menu while a row waits.
        class KeyCatcher : IMessageFilter
        {
            readonly LauncherForm f;
            public KeyCatcher(LauncherForm form) { f = form; }
            public bool PreFilterMessage(ref Message m)
            {
                const int KEYDOWN = 0x100, KEYUP = 0x101, CHAR = 0x102, SYSKEYDOWN = 0x104, SYSKEYUP = 0x105, SYSCHAR = 0x106,
                          XDOWN = 0x20B, XUP = 0x20C;
                int msg = m.Msg;
                if (f.keySwallowUp != 0 && (msg == KEYDOWN || msg == SYSKEYDOWN) && f.keyWait == null &&
                    (int)(m.WParam.ToInt64() & 0xFFFF) == f.keySwallowUp)
                    return true;   // the taken key repeating while it's held
                if (f.keySwallowUp != 0 && (msg == KEYUP || msg == SYSKEYUP || msg == CHAR || msg == SYSCHAR))
                {
                    if (msg == KEYUP || msg == SYSKEYUP) f.keySwallowUp = 0;
                    return true;
                }
                if (f.keyWait == null) return false;
                if (msg == KEYDOWN || msg == SYSKEYDOWN)
                {
                    int vk = (int)(m.WParam.ToInt64() & 0xFFFF);
                    f.keySwallowUp = vk;
                    if (vk == 0x1B) { f.KeyTaken(null); return true; }   // Esc: cancel (it's the game's quit key)
                    string k = KeyBinds.FromKey(vk, m.LParam.ToInt64());
                    if (k != null) f.KeyTaken(k);
                    return true;
                }
                if (msg == XDOWN) { f.KeyTaken(((m.WParam.ToInt64() >> 16) & 0xFFFF) == 1 ? "Mouse4" : "Mouse5"); return true; }
                if (msg == XUP || msg == KEYUP || msg == SYSKEYUP || msg == CHAR || msg == SYSCHAR) return true;
                return false;
            }
        }

        int AddKeyRows(Panel p, int y)
        {
            keyMap = KeyBinds.Parse(S.Get("PS3_KEYS"));
            keyButtons.Clear();
            keyWait = null;
            if (catcher == null) { catcher = new KeyCatcher(this); Application.AddMessageFilter(catcher); }
            y = AddHeading(p, T.Get("kb.title"), y);
            y = AddHelp(p, T.Get("kb.help"), y - 4, 0);
            var reset = new FlatButton(T.Get("kb.reset"), Look.Panel, Look.NavHot) { Size = new Size(240, 30), Location = new Point(0, y) };
            reset.Click += delegate { keyWait = null; keyMap = KeyBinds.Defaults(); SaveKeys(); };
            p.Controls.Add(reset);
            y += 42;
            foreach (var b in KeyBinds.Order)
            {
                if (b == "lstick_up") { y = AddHelp(p, T.Get("kb.stick"), y + 6, 0) - 4; }
                string btn = b;
                var action = new Label { Text = T.Get("kb.a." + b), AutoSize = false, Size = new Size(250, 26), Location = new Point(0, y + 2), ForeColor = Look.Text, TextAlign = ContentAlignment.MiddleLeft, Cursor = Cursors.Hand };
                var pad = new Label { Text = T.Get("kb.b." + b), AutoSize = false, Size = new Size(195, 26), Location = new Point(255, y + 2), ForeColor = Look.Dim, TextAlign = ContentAlignment.MiddleLeft, Cursor = Cursors.Hand };
                var key = new FlatButton("", Look.Panel, Look.NavHot) { Size = new Size(190, 28), Location = new Point(455, y + 1), TextAlign = ContentAlignment.MiddleLeft };
                var clear = new FlatButton("×", Look.Panel, Look.NavHot) { Size = new Size(30, 28), Location = new Point(649, y + 1) };
                MouseEventHandler start = delegate(object s, MouseEventArgs e)
                {
                    if (e.Button != MouseButtons.Left && e.Button != MouseButtons.Right) return;
                    keyWait = btn; keyAdd = e.Button == MouseButtons.Right; ShowKeys();
                };
                action.MouseUp += start; pad.MouseUp += start; key.MouseUp += start;
                clear.Click += delegate { keyWait = null; keyMap[btn].Clear(); SaveKeys(); };
                p.Controls.Add(action); p.Controls.Add(pad); p.Controls.Add(key); p.Controls.Add(clear);
                keyButtons[b] = key;
                y += 32;
            }
            y = AddHelp(p, T.Get("kb.views"), y + 8, 0);
            ShowKeys();
            return y;
        }

        void KeyTaken(string k)
        {
            string b = keyWait;
            keyWait = null;
            if (b != null && k != null)
            {
                foreach (var kv in keyMap) if (kv.Key != b) kv.Value.Remove(k);   // a key used elsewhere moves here
                if (!keyAdd) keyMap[b].Clear();
                if (!keyMap[b].Contains(k) && keyMap[b].Count < 4) keyMap[b].Add(k);
                SaveKeys();
                return;
            }
            ShowKeys();
        }

        void SaveKeys()
        {
            S.Set("PS3_KEYS", KeyBinds.Format(keyMap));
            SaveQuiet();
            ShowKeys();
        }

        void ShowKeys()
        {
            foreach (var kv in keyButtons)
            {
                var names = new List<string>();
                foreach (var k in keyMap[kv.Key]) names.Add(KeyBinds.Pretty(k));
                bool wait = kv.Key == keyWait;
                kv.Value.Text = wait ? T.Get("kb.press") : names.Count == 0 ? T.Get("kb.none") : string.Join("  /  ", names.ToArray());
                kv.Value.Normal = wait ? Look.Blue : Look.Panel;   // waiting for a key: blue, not a failure's red
                kv.Value.BackColor = kv.Value.Normal;
                kv.Value.ForeColor = names.Count == 0 && !wait ? Look.Dim : Look.Text;
            }
        }

        Panel BuildGamePage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.game"), y);
            // In the game's order (its Game page): the cockpit view, the language, the opening movie.
            // Camera: the cockpit view and the outside views (GT5\src\gt5_cockpit.cpp): "" = the game's own camera.
            p.Controls.Add(new Label { Text = T.Get("camera"), Font = Look.F(11f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y + 2) });
            y += 34;
            y = AddCameraPresets(p, y);
            y = AddCombo(p, "cfov", "cfov.help", "PS3_COCKPIT_FOV", CockpitChoices(new[] { -10, -5, 5, 10, 15, 20, 25, 30, 40 }, "cfov.wider", "cfov.narrower"), y);
            y = AddCombo(p, "ofov", "ofov.help", "PS3_OUTSIDE_FOV", CockpitChoices(new[] { -10, -5, 5, 10, 15, 20, 25, 30, 40 }, "cfov.wider", "cfov.narrower"), y);
            // [chasecam] #65: the chase view's distance and height, percent of each car's own (gt5_cockpit.cpp).
            y = AddCombo(p, "chdist", "chdist.help", "PS3_CHASE_DIST", ChasePct(), y);
            y = AddCombo(p, "chhigh", "chhigh.help", "PS3_CHASE_HEIGHT", ChasePct(), y);
            y = AddCheck(p, "orbit", "orbit.help", "GT5_ORBIT_CAM", "1", y + 4);   // [orbit] gt5_cockpit.cpp
            y = AddCombo(p, "cseat", "cseat.help", "PS3_COCKPIT_SEAT", CockpitChoices(new[] { -30, -20, -10, -5, 5, 10, 20, 30 }, "cseat.fwd", "cseat.back"), y + 4);
            y = AddCombo(p, "cheight", null, "PS3_COCKPIT_HEIGHT", CockpitChoices(new[] { -10, -5, 5, 10 }, "cheight.up", "cheight.down"), y);
            // The driver's head movement (percent kept, "" = all of the game's) and a level horizon (gt5_cockpit.cpp).
            y = AddCombo(p, "chead", "chead.help", "PS3_COCKPIT_HEAD", new[] { new Choice("", T.Get("cockpit.game")), new Choice("75", "75 %"),
                new Choice("50", "50 %"), new Choice("25", "25 %"), new Choice("0", T.Get("chead.none")) }, y);
            y = AddCheck(p, "clevel", "clevel.help", "PS3_COCKPIT_LEVEL", "1", y + 4);
            // Look into turns: degrees the cockpit view turns toward the steering at full lock ("" = off).
            y = AddCombo(p, "clook", "clook.help", "PS3_COCKPIT_LOOK", new[] { new Choice("", T.Get("clook.off")), new Choice("10", "10°"),
                new Choice("20", "20°"), new Choice("30", "30°"), new Choice("45", "45°"), new Choice("60", "60°") }, y + 4);
            // Head tracking (GT5\src\gt5_headtrack.cpp): OpenTrack's UDP output moves the cockpit view ("" = off).
            y = AddCombo(p, "htrack", "htrack.help", "PS3_HEADTRACK", new[] { new Choice("", T.Get("htrack.off")), new Choice("1", T.Get("htrack.pc")),
                new Choice("2", T.Get("htrack.net")) }, y + 4);
            y = AddNumber(p, "htport", null, "PS3_HEADTRACK_PORT", 1024m, 65535m, 1m, 4242m, 0, "", y);
            y = AddCombo(p, "lang", "lang.help", "PS3_LANG", LangChoices(), y + 8);
            y = AddCheck(p, "intro", "intro.help", "PS3_SKIP_INTRO", "1", y + 4);
            // The player's name (PS3_USER_NAME, ps3recomp libs\system\cellUserInfo.c): "" = the game's "User".
            y = AddText(p, "uname", "uname.help", "PS3_USER_NAME", 16, y + 4);
            // The game on the player's Discord profile (GT5\src\gt5_discord.cpp): the id of an application of their own.
            y = AddText(p, "discord", "discord.help", "GT5_DISCORD_APP", 22, y, null, true);
            // In a race (GT5\src\gt5_telemetry.cpp): the two displays the in-game menu draws from the car's data, and that
            // data for other programs over UDP ("" = off; the address "" = this PC and the format's usual port).
            y = AddHeading(p, T.Get("inrace"), y + 10);
            y = AddCheck(p, "hinputs", "hinputs.help", "GT5_HUD_INPUTS", "1", y);
            y = AddCheck(p, "hdelta", "hdelta.help", "GT5_HUD_DELTA", "1", y);
            // [radar] The cars around yours from above (gt5_telemetry.cpp reads where they are; gt5_menu_ui.cpp draws it).
            y = AddCombo(p, "hradar", "hradar.help", "GT5_HUD_RADAR", new[] { new Choice("", T.Get("hradar.off")), new Choice("1", T.Get("hradar.on")),
                new Choice("near", T.Get("hradar.near")) }, y + 4);
            y = AddCombo(p, "hradarl", "hradarl.help", "GT5_HUD_RADAR_STYLE", new[] { new Choice("", T.Get("hradarl.std")), new Choice("cross", T.Get("hradarl.cross")),
                new Choice("minimal", T.Get("hradarl.min")) }, y);
            y = AddCombo(p, "hradarr", "hradarr.help", "GT5_HUD_RADAR_RANGE", new[] { new Choice("20", "20 m"), new Choice("", "30 m"),
                new Choice("50", "50 m"), new Choice("80", "80 m") }, y);
            y = AddCombo(p, "hradarp", "hradarp.help", "GT5_HUD_RADAR_POS", new[] { new Choice("", T.Get("hradarp.left")), new Choice("right", T.Get("hradarp.right")),
                new Choice("bottom", T.Get("hradarp.bottom")), new Choice("top", T.Get("hradarp.top")), new Choice("custom", T.Get("hradarp.custom")) }, y);
            y = AddNumber(p, "hradarx", "hradarx.help", "GT5_HUD_RADAR_X", 0m, 100m, 1m, 50m, 0, "%", y);
            y = AddNumber(p, "hradary", "hradary.help", "GT5_HUD_RADAR_Y", 0m, 100m, 1m, 50m, 0, "%", y);
            y = AddCombo(p, "hradars", null, "GT5_HUD_RADAR_SIZE", new[] { new Choice("75", T.Get("hradars.small")), new Choice("", T.Get("hradars.normal")),
                new Choice("140", T.Get("hradars.large")) }, y);
            y = AddCombo(p, "tele", "tele.help", "GT5_TELEMETRY", new[] { new Choice("", T.Get("tele.off")), new Choice("dirt", T.Get("tele.dirt")),
                new Choice("outgauge", T.Get("tele.og")) }, y + 4);
            y = AddText(p, "teleaddr", "teleaddr.help", "GT5_TELEMETRY_ADDR", 40, y);
            // Sound, as on the game's Sound page (cellAudio.c): the volume of what reaches the speakers, 0-100 % in steps
            // of 5 (100 = nothing written), and quiet while another window is in front.
            y = AddHeading(p, T.Get("sound"), y + 10);
            y = AddNumber(p, "volume", null, "GT5_VOLUME", 0m, 100m, 5m, 100m, 0, "%", y);
            y = AddCheck(p, "bgmute", null, "GT5_MUTE_BACKGROUND", "1", y);
            // Your own music (ps3recomp libs/codec/music_host.c, libs/misc/cellMusicDecode2_hle.c): where the game asks
            // the PS3 for music from its library it gets a folder of files ("" = off; the folder "" = GT5/music).
            // Photo Mode's export (libs/misc/cellPhotoExport_hle.c) saves a file ("" = GT5/photos).
            y = AddCheck(p, "mymusic", "mymusic.help", "GT5_MUSIC", "1", y + 4);
            y = AddText(p, "musicdir", "musicdir.help", "GT5_MUSIC_DIR", 240, y);
            y = AddCheck(p, "mshuffle", null, "GT5_MUSIC_SHUFFLE", "1", y);
            var mo = PageButton(p, T.Get("musicopen"), 250, y, 240);
            mo.Click += delegate
            {
                string d = S.Get("GT5_MUSIC_DIR").Trim();
                if (d == "") d = "music";
                try { if (!Path.IsPathRooted(d)) d = Path.Combine(P.Gt5, d); Directory.CreateDirectory(d); OpenFolder(d); } catch { }
            };
            y += 46;
            // A folder per situation (GT5/src/gt5_music.cpp tells music_host.c which of the game's music starts; the race
            // finish reads the car's lap record). "" = the music folder (before/after a race: the menu one; finish: none).
            y = AddText(p, "musicmenu", "musicsit.help", "GT5_MUSIC_MENU_DIR", 240, y);
            y = AddText(p, "musicrace", "musicsit.help", "GT5_MUSIC_RACE_DIR", 240, y);
            y = AddText(p, "musicslide", "musicsit.help", "GT5_MUSIC_SLIDESHOW_DIR", 240, y);
            y = AddText(p, "musicpre", "musicquick.help", "GT5_MUSIC_PRERACE_DIR", 240, y);
            y = AddText(p, "musicpost", "musicquick.help", "GT5_MUSIC_POSTRACE_DIR", 240, y);
            y = AddText(p, "musicfinish", "musicfinish.help", "GT5_MUSIC_FINISH_DIR", 240, y);
            y = AddCheck(p, "musicfinishline", "musicfinishline.help", "GT5_MUSIC_FINISH_AT", "line", y);
            // [shops] GT Mode shops and the car reward screen (gt5_music.cpp kShops): a folder of your own music and a
            // switch that keeps the menu music playing there. "" = the game's own music, as before.
            y = AddText(p, "musicdealer", "musicshop.help", "GT5_MUSIC_DEALER_DIR", 240, y);
            y = AddCheck(p, "musicdealerkeep", "musickeep.help", "GT5_MUSIC_DEALER_KEEP", "1", y);
            y = AddText(p, "musicused", "musicshop.help", "GT5_MUSIC_USEDCAR_DIR", 240, y);
            y = AddCheck(p, "musicusedkeep", "musickeep.help", "GT5_MUSIC_USEDCAR_KEEP", "1", y);
            y = AddText(p, "musicgtauto", "musicshop.help", "GT5_MUSIC_GTAUTO_DIR", 240, y);
            y = AddCheck(p, "musicgtautokeep", "musickeep.help", "GT5_MUSIC_GTAUTO_KEEP", "1", y);
            y = AddText(p, "musictuning", "musicshop.help", "GT5_MUSIC_TUNING_DIR", 240, y);
            y = AddCheck(p, "musictuningkeep", "musickeep.help", "GT5_MUSIC_TUNING_KEEP", "1", y);
            y = AddText(p, "musicreward", "musicshop.help", "GT5_MUSIC_REWARD_DIR", 240, y);
            y = AddCheck(p, "musicrewardkeep", "musickeep.help", "GT5_MUSIC_REWARD_KEEP", "1", y);
            y = AddText(p, "photodir", "photodir.help", "GT5_PHOTO_DIR", 240, y);
            // Mods: the Mods page.
            y = AddHeading(p, T.Get("launcher"), y + 10);
            var uiLangs = new List<Choice> { new Choice("", T.Get("lang.system")), new Choice("en", "English"), new Choice("zh", "中文（简体）") };
            foreach (var l in T.More) if (T.Has(l[0])) uiLangs.Add(new Choice(l[0], l[1]));
            y = AddCombo(p, "ui", null, "GT5_LAUNCHER_LANG", uiLangs.ToArray(), y);
            y = AddCheck(p, "hide", null, "GT5_LAUNCHER_HIDE", "1", y);
            y = AddCheck(p, "autocheck", null, "GT5_LAUNCHER_AUTOCHECK", "1", y);
            return p;
        }

        // LAN play: this PC races others on one network, in the Master Mod's LAN Battle (Online Race on the game's top
        // menu). play.bat turns GT5_LAN, GT5_LAN_IP, GT5_LAN_PEERS and GT5_LAN_ID into the game's network settings
        // (PS3_NET_*, signed in as PS3_NP_ONLINE_ID: the name players see, the lanmode argument). The game tells players
        // apart by that id alone, so GT5_LAN_ID carries the address's last number. Only for the game at 2.11 with the Master
        // Mod needs 2.11 exactly, and the version can't change while a mod is installed, so the mod's list in the game's
        // update data (USRDIR\mod_installed.txt, the same list Help > GT5 Master Mod reads) says both.
        // GT5_LAN_PASSWORD (optional): play.bat hands it to the game as PS3_NET_PASSWORD, which encrypts what the game
        // sends and only hears PCs with the same one (the runtime's net_lan_crypt.h).
        static readonly string[] LanRows = { "GT5_LAN", "lan.name", "GT5_LAN_IP", "GT5_LAN_PEERS", "GT5_LAN_PASSWORD" };
        bool lanReady;
        Panel BuildLanPage()
        {
            var p = NewPage(); int y = 0;
            lanReady = MasterModInstalled();
            y = AddHeading(p, T.Get("nav.lan"), y);
            if (!lanReady) y = AddHelp(p, T.Get("lan.need"), y, 0) + 4;
            int c0 = p.Controls.Count;
            y = AddCheck(p, "lan.on", "lan.on.help", "GT5_LAN", "1", y);
            // Turned on: an address at once, so that play.bat started by itself has one too.
            for (int i = c0; i < p.Controls.Count; i++)
            {
                var box = p.Controls[i] as CheckBox;
                if (box != null) box.CheckedChanged += delegate { if (comboQuiet) return; PrepareLan(); SaveQuiet(); };
            }
            y = AddText(p, "uname", "lan.name.help", "PS3_USER_NAME", 16, y + 4, "lan.name");
            y = AddCombo(p, "lan.ip", "lan.ip.help", "GT5_LAN_IP", LanAddressChoices(), y);
            y = AddText(p, "lan.peers", "lan.peers.help", "GT5_LAN_PEERS", 160, y);
            y = AddText(p, "lan.pw", "lan.pw.help", "GT5_LAN_PASSWORD", 32, y, null, true);
            y = AddHelp(p, T.Get("lan.fw"), y + 6, 0);
            // Online parties, opt-in while it is new: ticked, the pages are made again with its page in the list.
            int c1 = p.Controls.Count;
            AddCheck(p, "party.show", "party.show.help", "GT5_PARTIES", "1", y + 8);
            for (int i = c1; i < p.Controls.Count; i++)
            {
                var box = p.Controls[i] as CheckBox;
                if (box != null) box.CheckedChanged += delegate { if (comboQuiet) return; BeginInvoke((MethodInvoker)delegate { Build(); ShowPage("nav.lan"); }); };
            }
            return p;
        }

        bool MasterModInstalled()
        {
            try
            {
                string games = Path.Combine(P.Gt5, "hdd0", "game");
                if (!Directory.Exists(games)) return false;
                foreach (string g in Directory.GetDirectories(games))
                {
                    string f = Path.Combine(g, "USRDIR", "mod_installed.txt");
                    if (!File.Exists(f)) continue;
                    foreach (string l in File.ReadAllLines(f))
                        if (l.StartsWith("mod:") && l.IndexOf("Master_Mod_", StringComparison.OrdinalIgnoreCase) >= 0) return true;
                }
            }
            catch { }
            return false;
        }

        // This PC's networks: every adapter that is up, with its IPv4 addresses (not loopback, not the 169.254 ones
        // Windows gives itself when nothing answered). The screenshot pages show an example address instead of this PC's.
        Choice[] LanAddressChoices()
        {
            var list = new List<Choice>();
            if (Program.Screenshot) { list.Add(new Choice("192.0.2.10", "Ethernet  192.0.2.10")); return list.ToArray(); }
            try
            {
                foreach (var ni in System.Net.NetworkInformation.NetworkInterface.GetAllNetworkInterfaces())
                {
                    if (ni.OperationalStatus != System.Net.NetworkInformation.OperationalStatus.Up) continue;
                    if (ni.NetworkInterfaceType == System.Net.NetworkInformation.NetworkInterfaceType.Loopback) continue;
                    foreach (var ua in ni.GetIPProperties().UnicastAddresses)
                    {
                        var a = ua.Address;
                        if (a.AddressFamily != System.Net.Sockets.AddressFamily.InterNetwork) continue;
                        byte[] b = a.GetAddressBytes();
                        if (b[0] == 127 || (b[0] == 169 && b[1] == 254)) continue;
                        list.Add(new Choice(a.ToString(), ni.Name + "  " + a));
                    }
                }
            }
            catch { }
            if (list.Count == 0) list.Add(new Choice("", T.Get("lan.ip.none")));
            return list.ToArray();
        }

        // Before Play with LAN play on: an address when none is chosen yet (the first network), and the player's id on the
        // network (GT5_LAN_ID, play.bat's PS3_NP_ONLINE_ID): the name in the letters an id may have, made different for
        // each PC by the address's last number. Changes are saved by Play.
        void PrepareLan()
        {
            if (S.Get("GT5_LAN") != "1") return;
            // The Master Mod removed (or the game at another version) since LAN play was turned on: off, as the page shows it.
            if (!MasterModInstalled()) { S.Set("GT5_LAN", ""); return; }
            // No address yet, or the one chosen is gone (the router gave this PC another): the only network there is.
            string ip = S.Get("GT5_LAN_IP");
            var nets = new List<string>();
            foreach (var c in LanAddressChoices()) if (c.Value != "") nets.Add(c.Value);
            if (!nets.Contains(ip) && (ip == "" || nets.Count == 1) && nets.Count > 0) { ip = nets[0]; S.Set("GT5_LAN_IP", ip); }
            if (ip == "") return;
            string last = ip.Substring(ip.LastIndexOf('.') + 1);
            int n;
            if (last.Length > 3 || !int.TryParse(last, out n)) last = "0";
            S.Set("GT5_LAN_ID", LanId(S.Get("PS3_USER_NAME"), last));
        }

        // The id on the network: the player name in the letters an id may have, then "-" and a number that differs per
        // PC (the address's last number on a LAN, the player number in an online party), 16 characters at most.
        static string LanId(string userName, string num)
        {
            var sb = new StringBuilder();
            foreach (char ch in userName ?? "")
                if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-' || ch == '_') sb.Append(ch);
            string name = sb.ToString();
            if (name.Length == 0 || !char.IsLetter(name[0])) name = "Player" + name;
            if (name.Length > 16 - 1 - num.Length) name = name.Substring(0, 16 - 1 - num.Length);
            return name + "-" + num;
        }

        // ---- Online parties (BuildPartyPage) -------------------------------------------------------------------------
        // Parties from the lobby (a free Cloudflare worker; lobby\PLAN.md in the dev tree): GT5Link.exe joins one and
        // carries the game's LAN play between the members' PCs, peer to peer. The game plays as 127.77.0.<player> through
        // .gt5\party\play-party.bat: play.bat with the party's LAN values after its settings.bat line (settings.bat sets the
        // launcher's own LAN values, so the environment can't carry them). GT5Link runs hidden on its own: the launcher can
        // close and open again, and finds it by link.run (process id and start time). Leave = its quit file.
        const string LobbyDefault = "https://gt5-lobby.lack-age-im.workers.dev";
        string LobbyUrl { get { string u = Environment.GetEnvironmentVariable("GT5_LOBBY_URL"); return string.IsNullOrEmpty(u) ? LobbyDefault : u.TrimEnd('/'); } }
        string PartyDir { get { return Path.Combine(P.Root ?? P.Gt5, ".gt5", "party"); } }
        string PartyFile(string name) { return Path.Combine(PartyDir, name); }
        // Next to the launcher: build-launcher.ps1 puts both in the install folder (a bare GT5 folder has them inside it).
        string LinkExe { get { return Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "GT5Link.exe"); } }

        Panel partyBrowse, partyIn;
        ListBox partyList, partyMembers;
        Label partyListNote, partyErr, partyTitle, partyInfo, partyAdvice;
        TextBox partyCode, partyJoinPw, partyNameBox, partyPwBox, partyNoteBox;
        NumericUpDown partySlots;
        ToolTip partyTips;
        System.Windows.Forms.Timer partyTimer;
        readonly List<Dictionary<string, object>> partyRows = new List<Dictionary<string, object>>();
        Dictionary<string, object> partyStatus;
        Process partyLink;
        string partyError = "", partyListText = "", partySel = "", partyShown = "", myGame = "", myRegion = "";
        DateTime partyListAt = DateTime.MinValue;
        bool partyFetching, partyLeaving, partyQuiet, partyHosting, partyCanKick;
        int partyResumes, partyKickSeen = -1;
        CheckBox partyShowName;
        RadioButton partyPublic, partyPrivate;
        Label partyTotals;
        // Since when each member has been "connecting": past 45 s it shows as can't be reached (an older link never says so).
        readonly Dictionary<int, DateTime> partyWaitSince = new Dictionary<int, DateTime>();

        static string PStr(Dictionary<string, object> d, string k) { object o; return d != null && d.TryGetValue(k, out o) && o != null ? Convert.ToString(o, CultureInfo.InvariantCulture) : ""; }
        static int PNum(Dictionary<string, object> d, string k, int dflt)
        {
            object o;
            if (d == null || !d.TryGetValue(k, out o) || o == null) return dflt;
            try { return Convert.ToInt32(o, CultureInfo.InvariantCulture); } catch { return dflt; }
        }
        static bool PBool(Dictionary<string, object> d, string k) { object o; return d != null && d.TryGetValue(k, out o) && o is bool && (bool)o; }

        Panel BuildPartyPage()
        {
            var p = NewPage(); int y = 0;
            partyTips = new ToolTip { AutoPopDelay = 15000, InitialDelay = 400, ReshowDelay = 100 };
            var help = new FlatButton("?  " + T.Get("party.help"), Look.Panel, Look.NavHot) { Size = new Size(110, 30), Location = new Point(590, 0) };
            help.Click += delegate { PartyHelp(); };
            p.Controls.Add(help);
            y = AddHeading(p, T.Get("nav.party"), y);
            y = AddHelp(p, T.Get("party.intro"), y, 0);
            if (!lanReady) y = AddHelp(p, T.Get("lan.need"), y, 0) + 4;
            myGame = PartyGame(out myRegion);
            // Two views in one place: the list (Join, Open a party), and the party this PC is in.
            partyBrowse = new Panel { Location = new Point(0, y), Size = new Size(720, 630), BackColor = Look.Bg, Enabled = lanReady };
            partyIn = new Panel { Location = new Point(0, y), Size = new Size(720, 560), BackColor = Look.Bg, Visible = false };
            p.Controls.Add(partyBrowse); p.Controls.Add(partyIn);
            BuildPartyBrowse(partyBrowse);
            BuildPartyIn(partyIn);
            partyShown = "";
            if (Program.Screenshot) partyListText = T.Get("party.none");
            else
            {
                if (partyTimer == null)
                {
                    partyTimer = new System.Windows.Forms.Timer { Interval = 1000 };
                    partyTimer.Tick += delegate { PartyTick(); };
                    partyTimer.Start();
                }
                PartyAttach();
            }
            PartyShowList();
            PartyShow();
            return p;
        }

        TextBox PartyBox(Panel b, int x, int y, int w, int max)
        {
            var t = new TextBox { MaxLength = max, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle, Location = new Point(x, y), Width = w };
            b.Controls.Add(t);
            return t;
        }
        void PartyLabel(Panel b, string key, int x, int y) { b.Controls.Add(new Label { Text = T.Get(key), ForeColor = Look.Text, AutoSize = true, Location = new Point(x, y + 4) }); }

        void BuildPartyBrowse(Panel b)
        {
            int y = 0;
            b.Controls.Add(new Label { Text = T.Get("party.list"), Font = Look.F(11f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y + 4) });
            var refresh = new FlatButton(T.Get("party.refresh"), Look.Panel, Look.NavHot) { Size = new Size(110, 30), Location = new Point(590, y) };
            refresh.Click += delegate { partyListAt = DateTime.MinValue; PartyFetch(); };
            b.Controls.Add(refresh);
            partyTotals = new Label { ForeColor = Look.Dim, AutoSize = false, Size = new Size(300, 22), Location = new Point(280, y + 5), TextAlign = ContentAlignment.MiddleRight };
            b.Controls.Add(partyTotals);
            y += 38;
            // Kept up to date while the page is in view (PartyTick, every 5 s): public parties only, private ones never show.
            partyList = new ListBox { Location = new Point(0, y), Size = new Size(700, 266), BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                      DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 66, IntegralHeight = false };
            partyList.DrawItem += DrawPartyRow;
            partyList.MouseClick += (s, ev) =>
            {   // the Join button drawn on a row
                int i = partyList.IndexFromPoint(ev.Location);
                if (i < 0 || i >= partyRows.Count || !PartyCanJoin(partyRows[i]) || !PartyJoinRect(partyList.GetItemRectangle(i)).Contains(ev.Location)) return;
                partySel = PStr(partyRows[i], "code"); partyCode.Text = partySel;
                if (PBool(partyRows[i], "locked") && partyJoinPw.Text.Trim() == "") { partyErr.Text = T.Get("party.needpw"); partyJoinPw.Focus(); return; }
                PartyJoin();
            };
            partyList.SelectedIndexChanged += delegate
            {
                if (partyQuiet) return;
                int i = partyList.SelectedIndex;
                if (i < 0 || i >= partyRows.Count) return;
                partySel = PStr(partyRows[i], "code");
                partyCode.Text = partySel;
            };
            partyList.DoubleClick += delegate { PartyJoin(); };
            // The note ("no open parties", "can't be reached") sits inside the list, over its empty space.
            partyListNote = new Label { ForeColor = Look.Dim, AutoSize = false, Size = new Size(660, 40), Location = new Point(12, 16), BackColor = Look.Panel, Text = T.Get("party.loading") };
            partyList.Controls.Add(partyListNote);
            b.Controls.Add(partyList);
            y += 278;
            PartyLabel(b, "party.code", 0, y);
            partyCode = PartyBox(b, 90, y, 100, 6);
            partyCode.CharacterCasing = CharacterCasing.Upper;
            PartyLabel(b, "party.pw", 210, y);
            partyJoinPw = PartyBox(b, 300, y, 170, 32);
            var join = new FlatButton(T.Get("party.join"), Look.Accent, Look.AccentHot) { Size = new Size(110, 30), Location = new Point(590, y - 3), Font = Look.F(10f, FontStyle.Bold) };
            join.Click += delegate { PartyJoin(); };
            b.Controls.Add(join);
            y += 38;
            // For joining and for opening a party; kept in settings.bat. Unticked: "Hidden driver" in public lists (--hide-name).
            partyShowName = new CheckBox { Text = T.Get("party.showname"), AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text, Checked = S.Get("GT5_PARTY_HIDE_NAME") != "1" };
            partyShowName.CheckedChanged += delegate { S.Set("GT5_PARTY_HIDE_NAME", partyShowName.Checked ? "" : "1"); SaveQuiet(); };
            b.Controls.Add(partyShowName);
            y += 40;
            b.Controls.Add(new Label { Text = T.Get("party.open"), Font = Look.F(11f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y) });
            y += 32;
            PartyLabel(b, "party.name", 0, y);
            partyNameBox = PartyBox(b, 90, y, 380, 40);
            PartyLabel(b, "party.slots", 490, y);
            partySlots = new NumericUpDown { Minimum = 2, Maximum = 16, Value = 8, Location = new Point(590, y), Width = 110, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.FixedSingle };
            b.Controls.Add(partySlots);
            y += 38;
            PartyLabel(b, "party.pw", 0, y);
            partyPwBox = PartyBox(b, 90, y, 170, 32);
            PartyLabel(b, "party.note", 280, y);
            partyNoteBox = PartyBox(b, 350, y, 350, 80);
            y += 38;
            PartyLabel(b, "party.vis", 0, y);
            partyPublic = new RadioButton { Text = T.Get("party.public"), AutoSize = true, Location = new Point(180, y + 2), ForeColor = Look.Text, Checked = true };
            partyPrivate = new RadioButton { Text = T.Get("party.private"), AutoSize = true, Location = new Point(410, y + 2), ForeColor = Look.Text };
            b.Controls.Add(partyPublic); b.Controls.Add(partyPrivate);
            y += 38;
            var open = new FlatButton(T.Get("party.openbtn"), Look.Accent, Look.AccentHot) { Size = new Size(160, 34), Location = new Point(0, y), Font = Look.F(10f, FontStyle.Bold) };
            open.Click += delegate { PartyOpen(); };
            b.Controls.Add(open);
            partyErr = new Label { ForeColor = Look.Text, AutoSize = false, Size = new Size(520, 40), Location = new Point(180, y - 3), TextAlign = ContentAlignment.MiddleLeft };
            b.Controls.Add(partyErr);
            y += 46;
            AddHelp(b, T.Get("party.fw"), y, 0);
            partyTips.SetToolTip(partyList, T.Get("party.tip.list"));
            partyTips.SetToolTip(partyCode, T.Get("party.tip.code"));
            partyTips.SetToolTip(partyJoinPw, T.Get("party.tip.pw"));
            partyTips.SetToolTip(partySlots, T.Get("party.tip.slots"));
            partyTips.SetToolTip(partyNoteBox, T.Get("party.tip.note"));
            partyTips.SetToolTip(open, T.Get("party.tip.open"));
            partyTips.SetToolTip(partyPublic, T.Get("party.tip.vis"));
            partyTips.SetToolTip(partyPrivate, T.Get("party.tip.vis"));
            partyTips.SetToolTip(partyShowName, T.Get("party.tip.showname"));
        }

        // Help on the Online parties page: how hosting, joining and ping work, what to do when stuck, and the way to ask.
        Form PartyHelpForm(Action<string> pick)
        {
            var f = new Form { Text = T.Get("party.tips.title"), ClientSize = new Size(660, 600), StartPosition = FormStartPosition.CenterParent,
                               FormBorderStyle = FormBorderStyle.FixedSingle, MaximizeBox = false, MinimizeBox = false, ShowInTaskbar = false,
                               BackColor = Look.Bg, ForeColor = Look.Text, Font = Look.F(10f, FontStyle.Regular) };
            try { f.Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }
            f.Controls.Add(new Label { Text = T.Get("party.tips.title"), Font = Look.F(14f, FontStyle.Bold), AutoSize = true, Location = new Point(24, 16) });
            f.Controls.Add(new Label { Text = T.Get("party.tips"), AutoSize = false, Location = new Point(24, 58), Size = new Size(612, 470), Font = Look.F(9.5f, FontStyle.Regular), UseMnemonic = false });
            var ask = new FlatButton(T.Get("party.ask"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(24, 544), Size = new Size(170, 36) };
            ask.Click += delegate { f.Close(); pick("https://discord.gg/xvhGcuD7Kk"); };
            var save = new FlatButton(T.Get("help.save"), Look.Panel, Look.NavHot) { Location = new Point(204, 544), Size = new Size(240, 36) };
            save.Click += delegate { f.Close(); pick("save"); };
            var close = new FlatButton(T.Get("party.close"), Look.Panel, Look.NavHot) { Location = new Point(536, 544), Size = new Size(100, 36) };
            close.Click += delegate { f.Close(); };
            f.Controls.Add(ask); f.Controls.Add(save); f.Controls.Add(close);
            return f;
        }
        void PartyHelp() { using (var f = PartyHelpForm(HelpAction)) f.ShowDialog(this); }

        void BuildPartyIn(Panel b)
        {
            int y = 0;
            partyTitle = new Label { Font = Look.F(12f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = false, AutoEllipsis = true, Size = new Size(460, 30), Location = new Point(0, y) };
            b.Controls.Add(partyTitle);
            var invite = new FlatButton(T.Get("party.invite"), Look.Blue, Color.FromArgb(90, 160, 240)) { Size = new Size(120, 30), Location = new Point(470, y - 2) };
            invite.Click += delegate { PartyInvite(); };
            var leave = new FlatButton(T.Get("party.leave"), Look.Panel, Look.NavHot) { Size = new Size(100, 30), Location = new Point(600, y - 2) };
            leave.Click += delegate { PartyLeave(); };
            b.Controls.Add(invite); b.Controls.Add(leave);
            partyTips.SetToolTip(invite, T.Get("party.tip.invite"));
            partyTips.SetToolTip(leave, T.Get("party.tip.leave"));
            y += 36;
            partyInfo = new Label { ForeColor = Look.Dim, AutoSize = false, AutoEllipsis = true, Size = new Size(700, 22), Location = new Point(0, y) };
            b.Controls.Add(partyInfo);
            y += 28;
            partyMembers = new ListBox { Location = new Point(0, y), Size = new Size(700, 206), BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None,
                                         DrawMode = DrawMode.OwnerDrawFixed, ItemHeight = 34, IntegralHeight = false, SelectionMode = SelectionMode.None };
            partyMembers.DrawItem += DrawMemberRow;
            b.Controls.Add(partyMembers);
            partyTips.SetToolTip(partyMembers, T.Get("party.tip.members"));
            // The host's Kick: the button drawn on each other player's row, or a right-click on the row.
            partyMembers.MouseClick += (s, ev) =>
            {
                int i = partyMembers.IndexFromPoint(ev.Location);
                if (ev.Button != MouseButtons.Left || i < 0 || i >= partyMembers.Items.Count) return;
                var m = partyMembers.Items[i] as Dictionary<string, object>;
                if (MemberKickable(m) && MemberKickRect(partyMembers.GetItemRectangle(i)).Contains(ev.Location)) PartyKick(PNum(m, "slot", 0), true);
            };
            var menu = new ContextMenuStrip();
            var kickItem = new ToolStripMenuItem();
            kickItem.Click += delegate { if (kickItem.Tag is int) PartyKick((int)kickItem.Tag, true); };
            menu.Items.Add(kickItem);
            menu.Opening += (s, ev) =>
            {
                int i = partyMembers.IndexFromPoint(partyMembers.PointToClient(Cursor.Position));
                var m = i >= 0 && i < partyMembers.Items.Count ? partyMembers.Items[i] as Dictionary<string, object> : null;
                if (!MemberKickable(m)) { ev.Cancel = true; return; }
                kickItem.Text = string.Format(T.Get("party.kick.menu"), PStr(m, "name"));
                kickItem.Tag = PNum(m, "slot", 0);
            };
            partyMembers.ContextMenuStrip = menu;
            y += 216;
            partyAdvice = new Label { ForeColor = Look.Text, AutoSize = false, Size = new Size(700, 160), Location = new Point(0, y) };
            b.Controls.Add(partyAdvice);
            y += 166;
            AddHelp(b, T.Get("party.inplay"), y, 0);
        }

        static void DrawLock(Graphics g, int x, int y, Color c)
        {
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var pen = new Pen(c, 1.6f)) g.DrawArc(pen, x + 2, y, 7, 9, 180, 180);
            using (var pen = new Pen(c, 1.6f)) { g.DrawLine(pen, x + 2, y + 4, x + 2, y + 6); g.DrawLine(pen, x + 9, y + 4, x + 9, y + 6); }
            using (var br = new SolidBrush(c)) g.FillRectangle(br, x, y + 6, 12, 8);
            g.SmoothingMode = SmoothingMode.Default;
        }

        void DrawPartyRow(object sender, DrawItemEventArgs e)
        {
            var g = e.Graphics; var r = e.Bounds;
            bool sel = (e.State & DrawItemState.Selected) != 0;
            using (var bg = new SolidBrush(sel ? Look.NavHot : Look.Panel)) g.FillRectangle(bg, r);
            using (var pen = new Pen(Look.Line)) g.DrawLine(pen, r.Left, r.Bottom - 1, r.Right, r.Bottom - 1);
            if (e.Index < 0 || e.Index >= partyRows.Count) return;
            var p = partyRows[e.Index];
            string game = PStr(p, "game");
            bool other = game != "" && myGame != "" && game != myGame;
            int players = PNum(p, "players", 0), slots = PNum(p, "slots", 0);
            bool full = slots > 0 && players >= slots;
            Color main = other || full ? Look.Dim : Look.Text;
            const TextFormatFlags flags = TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine;
            using (var f = Look.F(10.5f, FontStyle.Bold))
            {
                string name = PStr(p, "name");
                TextRenderer.DrawText(g, name, f, new Rectangle(r.X + 12, r.Y + 4, 460, 22), main, flags);
                if (PBool(p, "locked")) DrawLock(g, r.X + 16 + Math.Min(450, TextRenderer.MeasureText(g, name, f, new Size(460, 22), flags).Width), r.Y + 8, Look.Dim);
            }
            var bits = new List<string>();
            string host = PBool(p, "host_hidden") ? T.Get("party.hidden") : PStr(p, "host");
            if (host != "") bits.Add(host + " (" + T.Get("party.host") + ")");
            if (game != "") bits.Add(game + (other ? " (" + T.Get("party.other") + ")" : ""));
            if (PStr(p, "region") != "") bits.Add(PStr(p, "region"));
            if (PStr(p, "note") != "") bits.Add(PStr(p, "note"));
            // The drivers' shown names (lobby API v2; an older lobby has no list): a hidden one is "Hidden driver".
            var names = new List<string>();
            var ms = p.ContainsKey("members") ? p["members"] as object[] : null;
            if (ms != null) foreach (object o in ms) { var m = o as Dictionary<string, object>; if (m != null) names.Add(PBool(m, "hidden") ? T.Get("party.hidden") : PStr(m, "name")); }
            using (var f = Look.F(8.75f, FontStyle.Regular))
            {
                TextRenderer.DrawText(g, string.Join("  ·  ", bits.ToArray()), f, new Rectangle(r.X + 12, r.Y + 25, 500, 18), Look.Dim, flags);
                if (names.Count > 0) TextRenderer.DrawText(g, string.Format(T.Get("party.drivers"), string.Join(", ", names.ToArray())), f, new Rectangle(r.X + 12, r.Y + 44, 500, 18), Look.Dim, flags);
                TextRenderer.DrawText(g, players + " / " + slots + (full ? "  " + T.Get("party.full") : ""), f, new Rectangle(r.Right - 170, r.Y + 6, 158, 18), main, flags | TextFormatFlags.Right);
            }
            using (var f = new Font("Consolas", 10f, FontStyle.Bold))
                TextRenderer.DrawText(g, PStr(p, "code"), f, new Rectangle(r.Right - 170, r.Y + 23, 158, 18), other || full ? Look.Dim : Look.Blue, flags | TextFormatFlags.Right);
            if (!PartyCanJoin(p)) return;
            var jr = PartyJoinRect(r);
            using (var br = new SolidBrush(Look.Accent)) g.FillRectangle(br, jr);
            using (var f = Look.F(8.75f, FontStyle.Bold))
                TextRenderer.DrawText(g, T.Get("party.join"), f, jr, Color.White, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
        }
        static Rectangle PartyJoinRect(Rectangle row) { return new Rectangle(row.Right - 92, row.Y + 42, 80, 20); }
        // The same game version and a seat left: the row gets its own Join button (others stay greyed, as before).
        bool PartyCanJoin(Dictionary<string, object> p)
        {
            string game = PStr(p, "game");
            int players = PNum(p, "players", 0), slots = PNum(p, "slots", 0);
            return !(game != "" && myGame != "" && game != myGame) && !(slots > 0 && players >= slots) && !PBool(p, "full");
        }

        static Color PingColor(int ms)
        {
            if (ms < 0) return Look.Dim;
            if (ms < 80) return Color.FromArgb(61, 220, 151);
            if (ms < 150) return Color.FromArgb(255, 200, 90);
            return Color.FromArgb(255, 150, 90);
        }

        string MemberName(int slot)
        {
            var list = partyStatus != null && partyStatus.ContainsKey("members") ? partyStatus["members"] as object[] : null;
            if (list != null) foreach (object o in list) { var m = o as Dictionary<string, object>; if (PNum(m, "slot", 0) == slot) return PStr(m, "name"); }
            return "#" + slot;
        }

        // How a member is reached, from GT5Link's route (link_status.json, API v2): direct, through a member, through the
        // lobby relay, or can't be reached yet. An older link has no route: its lobby-relayed member shows as connected.
        string MemberRoute(Dictionary<string, object> m)
        {
            string state = PStr(m, "state");
            int via = PNum(m, "via", 0);
            if (state == "direct" || state == "relayed")
                return PStr(m, "route") == "lobby" ? T.Get("party.st.lobby") : via > 0 ? string.Format(T.Get("party.st.via"), MemberName(via)) : T.Get("party.st.direct");
            return T.Get(state == "unreachable" ? "party.st.unreach" : state == "reconnecting" ? "party.st.reconnecting" : "party.st.connecting");
        }

        void DrawMemberRow(object sender, DrawItemEventArgs e)
        {
            var g = e.Graphics; var r = e.Bounds;
            using (var bg = new SolidBrush(Look.Panel)) g.FillRectangle(bg, r);
            using (var pen = new Pen(Look.Line)) g.DrawLine(pen, r.Left, r.Bottom - 1, r.Right, r.Bottom - 1);
            if (e.Index < 0 || e.Index >= partyMembers.Items.Count) return;
            var m = partyMembers.Items[e.Index] as Dictionary<string, object>;
            if (m == null) return;
            string state = PStr(m, "state");
            int rtt = PNum(m, "rtt_ms", -1);
            bool up = state == "you" || state == "direct" || state == "relayed";
            Color dot = up ? Color.FromArgb(61, 220, 151) : state == "reconnecting" || state == "unreachable" ? Color.FromArgb(255, 200, 90) : Look.Dim;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            using (var br = new SolidBrush(dot)) g.FillEllipse(br, r.X + 12, r.Y + 12, 10, 10);
            g.SmoothingMode = SmoothingMode.Default;
            const TextFormatFlags flags = TextFormatFlags.EndEllipsis | TextFormatFlags.NoPrefix | TextFormatFlags.SingleLine | TextFormatFlags.VerticalCenter;
            string name = PStr(m, "name") + (state == "you" ? "  (" + T.Get("party.you") + ")" : "");
            int x = r.X + 32, nameW = MemberKickable(m) ? 210 : 300;
            using (var f = Look.F(10f, FontStyle.Bold))
            {
                TextRenderer.DrawText(g, name, f, new Rectangle(x, r.Y, nameW, r.Height), Look.Text, flags);
                x += Math.Min(nameW, TextRenderer.MeasureText(g, name, f, new Size(nameW, r.Height), flags).Width) + 8;
            }
            if (PBool(m, "host"))
                using (var f = Look.F(8f, FontStyle.Bold))
                {
                    string tag = T.Get("party.host").ToUpper(CultureInfo.InvariantCulture);
                    var sz = TextRenderer.MeasureText(g, tag, f);
                    var box = new Rectangle(x, r.Y + (r.Height - sz.Height - 2) / 2, sz.Width + 6, sz.Height + 2);
                    using (var br = new SolidBrush(Color.FromArgb(70, 255, 191, 60))) g.FillRectangle(br, box);
                    TextRenderer.DrawText(g, tag, f, box, Color.FromArgb(255, 205, 110), TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix);
                }
            if (state == "you") return;
            string what = MemberRoute(m);
            // The host sees a Kick button at the row's end; the route and the ping move left for it.
            bool kick = MemberKickable(m);
            int shift = kick ? 92 : 0;
            using (var f = Look.F(9.5f, FontStyle.Regular))
            {
                TextRenderer.DrawText(g, what, f, new Rectangle(r.X + 340 - shift, r.Y, 250, r.Height), Look.Dim, flags | TextFormatFlags.Right);
                TextRenderer.DrawText(g, rtt >= 0 && up ? rtt + " ms" : "–", f, new Rectangle(r.Right - 100 - shift, r.Y, 88, r.Height), PingColor(up ? rtt : -1), flags | TextFormatFlags.Right);
            }
            if (!kick) return;
            var kr = MemberKickRect(r);
            using (var br = new SolidBrush(Look.NavHot)) g.FillRectangle(br, kr);
            using (var pen = new Pen(Look.Line)) g.DrawRectangle(pen, kr.X, kr.Y, kr.Width - 1, kr.Height - 1);
            using (var f = Look.F(8.75f, FontStyle.Bold))
                TextRenderer.DrawText(g, T.Get("party.kick"), f, kr, Look.Text, TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.NoPrefix | TextFormatFlags.EndEllipsis);
        }
        static Rectangle MemberKickRect(Rectangle row) { return new Rectangle(row.Right - 88, row.Y + 6, 80, row.Height - 13); }
        // Another player, and this PC's link is the party's host and can kick (GT5Link since 4 Dec says so in its status).
        bool MemberKickable(Dictionary<string, object> m)
        {
            string st = PStr(m, "state");
            return m != null && partyCanKick && st != "you" && st != "" && !PBool(m, "host") && PNum(m, "slot", 0) > 0;
        }

        // The host's Kick: asks first (unless a test says not to), then GT5Link takes the player out through the lobby
        // (the kick file: GT5Link's own --kick-file default, the session file's name with .kick). Its answer comes
        // back in the status ("kick") and shows in the status line.
        void PartyKick(int slot, bool ask)
        {
            if (slot <= 0 || !partyCanKick || !PartyAlive()) return;
            string name = MemberName(slot);
            if (ask && MessageBox.Show(this, string.Format(T.Get("party.kick.ask"), name), T.Get("party.kick.title"),
                                       MessageBoxButtons.YesNo, MessageBoxIcon.None, MessageBoxDefaultButton.Button2) != DialogResult.Yes) return;
            try { File.WriteAllText(PartyFile("link_session.kick"), slot.ToString(CultureInfo.InvariantCulture)); }
            catch (Exception e) { status.Text = string.Format(T.Get("party.kick.fail"), name, e.Message); }
        }

        // Why the party ended for this player, from GT5Link's last status: kicked, closed, ... or why it couldn't start.
        string PartyEndText(Dictionary<string, object> st)
        {
            string state = PStr(st, "state");
            if (state == "gone")
            {
                switch (PStr(st, "reason"))
                {
                    case "kicked": return T.Get("party.err.kicked");
                    case "removed": return T.Get("party.err.removed");
                    case "closed": return T.Get("party.err.closed");
                    case "expired": return T.Get("party.err.expired");
                    default: return T.Get("party.err.gone");
                }
            }
            if (state == "unreachable") return T.Get("party.err.unreach");
            if (state == "refused" || state == "error") return string.Format(T.Get(partyHosting ? "party.err.host" : "party.err.refused"), PartyLobbyText(PStr(st, "error")));
            return "";
        }
        // The party list's English answers (lobby\src\worker.js) in the player's language; others as they are.
        static string PartyLobbyText(string err)
        {
            string key = null;
            switch (err)
            {
                case "This address can't open parties.": key = "party.no.hostban"; break;
                case "This address can't join parties.": key = "party.no.joinban"; break;
                case "too many parties from one address": key = "party.no.open3"; break;
                case "Too many new parties from this address in the last hour. Try again later.": key = "party.no.hour"; break;
                case "Too many tries to join from this address. Wait a few minutes and try again.": key = "party.no.joins"; break;
                case "The host took you out of this party.": key = "party.no.kicked"; break;
                case "Too many wrong passwords for this party. Wait a few minutes and try again.": key = "party.no.pwparty"; break;
                case "Too many wrong passwords from this address. Wait a few minutes and try again.": key = "party.no.pwaddr"; break;
                case "Too many players from this address are in parties already.": key = "party.no.seats"; break;
                case "wrong party password": key = "party.no.pw"; break;
                case "no open party with that code": key = "party.no.code"; break;
                case "the party is full": key = "party.no.full"; break;
                case "the lobby is full, try again later": key = "party.no.lobbyfull"; break;
            }
            return key == null ? err : T.Get(key);
        }
        // The lobby relay's refusal (GT5Link's relay "reason"), in plain words, or "" when it isn't refused.
        static string PartyRelayText(Dictionary<string, object> relay)
        {
            if (PStr(relay, "state") != "refused") return "";
            string why = PStr(relay, "reason");
            // Daily shares open again at 00:00 UTC: shown in this PC's time too.
            DateTime mid = DateTime.UtcNow.Date.AddDays(1);
            string at = mid.ToLocalTime().ToString("t", CultureInfo.CurrentCulture) + " (00:00 UTC)";
            switch (why)
            {
                case "flood": return T.Get("party.relay.flood");
                case "party": return string.Format(T.Get("party.relay.party"), at);
                case "address": return string.Format(T.Get("party.relay.address"), at);
                case "day": return string.Format(T.Get("party.relay.day"), at);
                case "busy": return T.Get("party.relay.busy");
                default: return "";
            }
        }

        // "EU 2.11 + Master Mod 2.0.0" from the Master Mod's mod_installed.txt (mod: GT5_2.11_Master_Mod_2.0.0_(EU-BCES00569)),
        // and a region from the title ID: shown in the list, where another version is greyed (LAN play needs the same one).
        string PartyGame(out string region)
        {
            region = "";
            try
            {
                string games = Path.Combine(P.Gt5, "hdd0", "game");
                if (!Directory.Exists(games)) return "";
                foreach (string g in Directory.GetDirectories(games))
                {
                    string f = Path.Combine(g, "USRDIR", "mod_installed.txt");
                    if (!File.Exists(f)) continue;
                    foreach (string l in File.ReadAllLines(f))
                    {
                        var m = Regex.Match(l, @"^mod:\s*GT5_([0-9.]+)_Master_Mod_([0-9.]+)_\((\w+)-(\w+)\)");
                        if (!m.Success) continue;
                        string id = m.Groups[4].Value;
                        region = id.StartsWith("BCES") ? "Europe" : id.StartsWith("BCUS") ? "Americas" : id.StartsWith("BCAS") ? "Asia" : id.StartsWith("BCJS") ? "Japan" : "";
                        return m.Groups[3].Value + " " + m.Groups[1].Value + " + Master Mod " + m.Groups[2].Value;
                    }
                }
            }
            catch { }
            return "";
        }

        string PartyPlayer() { string n = S.Get("PS3_USER_NAME").Trim(); return CarTag(n == "" ? "Player" : n); }

        // A mod that changes car stats or replaces files of the game is on: in LAN play and online parties the name
        // ends in "-mod", the same name the game shows (src/gt5_carstats.cpp), at most 16 characters.
        bool CarStatsOn()
        {
            foreach (var m in LoadMods())
            {
                if (!m.Cars && !m.Files) continue;
                string cur = S.Get(m.Switch);
                if (cur == "" ? m.Default : cur == "1") return true;
            }
            return false;
        }
        string CarTag(string n)
        {
            if (!CarStatsOn() || n.EndsWith("-mod")) return n;
            if (n.Length > 12) n = n.Substring(0, char.IsHighSurrogate(n[11]) ? 11 : 12);
            return n.TrimEnd() + "-mod";
        }
        bool PartyAlive() { try { return partyLink != null && !partyLink.HasExited; } catch { return false; } }
        bool PartyIn()
        {
            string st = PStr(partyStatus, "state");
            return PartyAlive() && (st == "running" || st == "starting");
        }

        void PartyFetch()
        {
            if (partyFetching || Program.Screenshot) return;
            partyFetching = true; partyListAt = DateTime.Now;
            string url = LobbyUrl + "/api/parties";
            ThreadPool.QueueUserWorkItem(delegate
            {
                string text = null;
                try
                {
                    ServicePointManager.SecurityProtocol |= (SecurityProtocolType)3072;   // TLS 1.2
                    var req = (HttpWebRequest)WebRequest.Create(url);
                    req.Timeout = 8000; req.ReadWriteTimeout = 8000; req.UserAgent = "GT5Launcher";   // a stalled answer ends too
                    using (var resp = req.GetResponse())
                    using (var sr = new StreamReader(resp.GetResponseStream(), Encoding.UTF8)) text = sr.ReadToEnd();
                }
                catch { }
                try { BeginInvoke((MethodInvoker)delegate { partyFetching = false; PartyListArrived(text); }); }
                catch { partyFetching = false; partyListAt = DateTime.MinValue; }
            });
        }

        void PartyListArrived(string text)
        {
            if (text == null) { if (partyRows.Count == 0) partyListText = T.Get("party.offline"); PartyShowList(); return; }
            partyRows.Clear();
            try
            {
                var d = new JavaScriptSerializer().DeserializeObject(text) as Dictionary<string, object>;
                var list = d != null && d.ContainsKey("parties") ? d["parties"] as object[] : null;
                if (list != null) foreach (object o in list) { var p = o as Dictionary<string, object>; if (p != null) partyRows.Add(p); }
            }
            catch { }
            // This game version first, then the ones with seats left, then the newest.
            partyRows.Sort(delegate (Dictionary<string, object> a, Dictionary<string, object> b)
            {
                int c = (PStr(b, "game") == myGame).CompareTo(PStr(a, "game") == myGame);
                if (c != 0) return c;
                c = (PNum(a, "players", 0) >= PNum(a, "slots", 0)).CompareTo(PNum(b, "players", 0) >= PNum(b, "slots", 0));
                if (c != 0) return c;
                return PNum(b, "since", 0).CompareTo(PNum(a, "since", 0));
            });
            partyListText = partyRows.Count == 0 ? T.Get("party.none") : "";
            int players = 0;
            foreach (var p in partyRows) players += PNum(p, "players", 0);
            if (partyTotals != null) partyTotals.Text = partyRows.Count == 0 ? "" : string.Format(T.Get("party.totals"), partyRows.Count, players);
            PartyShowList();
        }

        void PartyShowList()
        {
            if (partyList == null || partyList.IsDisposed) return;
            partyQuiet = true;
            try
            {
                int top = partyList.TopIndex;   // refreshed every 5 s: keep the place the player scrolled to
                partyList.BeginUpdate();
                partyList.Items.Clear();
                foreach (var p in partyRows) partyList.Items.Add(PStr(p, "code"));
                int i = partyRows.FindIndex(p => PStr(p, "code") == partySel && partySel != "");
                if (i >= 0) partyList.SelectedIndex = i;
                if (top > 0 && top < partyList.Items.Count) partyList.TopIndex = top;
                partyList.EndUpdate();
            }
            finally { partyQuiet = false; }
            partyListNote.Text = partyListText;
            partyListNote.Visible = partyListText != "";
            if (partyListNote.Visible) partyListNote.BringToFront();
        }

        void PartyJoin()
        {
            string code = partyCode.Text.Trim().ToUpperInvariant();
            if (code.Length != 6) { partyErr.Text = T.Get("party.err.code"); return; }
            var args = new List<string> { "--join", code, "--name", PartyPlayer(), "--game", myGame };
            if (partyJoinPw.Text.Trim() != "") { args.Add("--password"); args.Add(partyJoinPw.Text.Trim()); }
            if (!partyShowName.Checked) args.Add("--hide-name");
            PartyStart(args);
        }

        void PartyOpen()
        {
            string name = partyNameBox.Text.Trim();
            if (name == "") name = partyShowName.Checked ? string.Format(T.Get("party.defname"), PartyPlayer()) : T.Get("party.defname.hidden");
            var args = new List<string> { "--host", name, "--name", PartyPlayer(), "--game", myGame, "--region", myRegion,
                                          "--slots", ((int)partySlots.Value).ToString(CultureInfo.InvariantCulture) };
            if (partyPwBox.Text.Trim() != "") { args.Add("--password"); args.Add(partyPwBox.Text.Trim()); }
            if (partyNoteBox.Text.Trim() != "") { args.Add("--note"); args.Add(partyNoteBox.Text.Trim()); }
            if (partyPrivate.Checked) args.Add("--private");
            if (!partyShowName.Checked) args.Add("--hide-name");
            PartyStart(args);
        }

        static string Quote(string s) { return "\"" + (s ?? "").Replace("\"", "").TrimEnd('\\') + "\""; }

        void PartyStart(List<string> args)
        {
            if (!File.Exists(LinkExe)) { partyErr.Text = T.Get("party.err.nolink"); return; }
            if (PartyAlive() || partyLeaving) return;
            try
            {
                Directory.CreateDirectory(PartyDir);
                try { File.Delete(PartyFile("link_status.json")); } catch { }
                var q = new List<string>();
                foreach (string a in args) q.Add(Quote(a));
                partyResumes = 0;
                partyHosting = args.Contains("--host");
                partyError = ""; partyErr.Text = "";
                partyStatus = new Dictionary<string, object> { { "state", "starting" } };
                partyLink = PartyLaunch(string.Join(" ", q.ToArray()));
                PartyShow();
            }
            catch (Exception e) { partyLink = null; partyStatus = null; partyErr.Text = e.Message; PartyShow(); }
        }

        Process PartyLaunch(string args)
        {
            try { File.Delete(PartyFile("link.quit")); } catch { }
            string extra = Environment.GetEnvironmentVariable("GT5_LINK_ARGS");   // tests: a local lobby, --bind 127.0.0.1 --no-stun
            string common = " --lobby " + Quote(LobbyUrl) + " --session " + Quote(PartyFile("link_session.json")) + " --status " + Quote(PartyFile("link_status.json")) +
                            " --log " + Quote(PartyFile("link.log")) + " --quit-file " + Quote(PartyFile("link.quit")) + (string.IsNullOrEmpty(extra) ? "" : " " + extra);
            var psi = new ProcessStartInfo(LinkExe, args + common) { UseShellExecute = false, CreateNoWindow = true, WorkingDirectory = PartyDir };
            var pr = Process.Start(psi);
            try { File.WriteAllText(PartyFile("link.run"), pr.Id + " " + pr.StartTime.ToUniversalTime().Ticks.ToString(CultureInfo.InvariantCulture)); } catch { }
            return pr;
        }

        // The launcher opened (or its pages were made again): the link that is already running, or, when it isn't but the
        // party's session is still there (the PC restarted or slept), the link again with --resume: the same player number.
        void PartyAttach()
        {
            if (partyLink != null) return;
            try
            {
                string[] f = File.ReadAllText(PartyFile("link.run")).Split(new[] { ' ', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries);
                var pr = Process.GetProcessById(int.Parse(f[0], CultureInfo.InvariantCulture));
                if (!pr.HasExited && pr.StartTime.ToUniversalTime().Ticks.ToString(CultureInfo.InvariantCulture) == f[1]) { partyLink = pr; PartyTick(); return; }
            }
            catch { }
            if (File.Exists(PartyFile("link_session.json"))) PartyResume();
        }

        void PartyResume()
        {
            if (partyResumes >= 3 || partyLeaving || !File.Exists(LinkExe)) return;
            partyResumes++;
            try { partyStatus = new Dictionary<string, object> { { "state", "starting" } }; partyLink = PartyLaunch("--resume"); }
            catch { partyLink = null; partyStatus = null; }
        }

        void PartyTick()
        {
            // The list, live: every 5 s while the page is in view (not minimized, not another page, not in a party).
            if (partyLink == null)
            {
                if (page == "nav.party" && Visible && WindowState != FormWindowState.Minimized && !partyFetching && (DateTime.Now - partyListAt).TotalSeconds >= 5) PartyFetch();
                return;
            }
            Dictionary<string, object> st = null;
            try { st = new JavaScriptSerializer().DeserializeObject(File.ReadAllText(PartyFile("link_status.json"))) as Dictionary<string, object>; } catch { }
            if (st != null) partyStatus = st;
            partyCanKick = PBool(partyStatus, "can_kick") && PStr(partyStatus, "state") == "running";
            // The answer to the host's Kick: a line in the status bar (the member list changes by itself).
            var kick = partyStatus != null && partyStatus.ContainsKey("kick") ? partyStatus["kick"] as Dictionary<string, object> : null;
            int kn = PNum(kick, "n", -1);
            if (kick != null && kn != partyKickSeen)
            {
                if (partyKickSeen >= 0 || kn > 0)
                    status.Text = PBool(kick, "ok") ? string.Format(T.Get("party.kick.done"), PStr(kick, "name"))
                                                    : string.Format(T.Get("party.kick.fail"), PStr(kick, "name"), PartyLobbyText(PStr(kick, "error")));
                partyKickSeen = kn;
            }
            if (!PartyAlive())
            {
                // It ended. Turned away or the party closed: why, in the list view. Stopped while in the party: back in.
                string state = PStr(partyStatus, "state");
                partyLink = null;
                if ((state == "running" || state == "starting") && !partyLeaving && File.Exists(PartyFile("link_session.json"))) PartyResume();
                else
                {
                    partyError = PartyEndText(partyStatus);
                    partyStatus = null; partyCanKick = false; partyKickSeen = -1;
                    try { File.Delete(PartyFile("link_status.json")); } catch { }
                    partyListAt = DateTime.MinValue;
                }
            }
            PartyShow();
        }

        void PartyShow()
        {
            if (partyBrowse == null || partyBrowse.IsDisposed) return;
            bool inParty = PartyIn();
            partyBrowse.Visible = !inParty; partyIn.Visible = inParty;
            if (!inParty) { partyErr.Text = partyError; partyShown = ""; partyWaitSince.Clear(); return; }
            var st = partyStatus;
            bool starting = PStr(st, "state") == "starting";
            var members = st.ContainsKey("members") ? st["members"] as object[] : null;
            var adv = st.ContainsKey("advice") ? st["advice"] as Dictionary<string, object> : null;
            var relay = st.ContainsKey("relay") ? st["relay"] as Dictionary<string, object> : null;
            // Never "connecting" for ever: GT5Link says unreachable by itself after about 30 s; past 45 s it shows so here too.
            var waiting = new HashSet<int>();
            if (members != null) foreach (object o in members)
            {
                var m = o as Dictionary<string, object>;
                string ms = PStr(m, "state");
                if (m == null || (ms != "connecting" && ms != "reconnecting")) continue;
                int slot = PNum(m, "slot", 0);
                DateTime since;
                waiting.Add(slot);
                if (!partyWaitSince.TryGetValue(slot, out since)) partyWaitSince[slot] = since = DateTime.Now;
                if ((DateTime.Now - since).TotalSeconds > 45) m["state"] = "unreachable";
            }
            foreach (int k in new List<int>(partyWaitSince.Keys)) if (!waiting.Contains(k)) partyWaitSince.Remove(k);
            var js = new JavaScriptSerializer();
            string sig = PStr(st, "state") + PStr(st, "party") + PStr(st, "code") + PStr(st, "visibility") + PStr(st, "show_name") + partyCanKick +
                         js.Serialize(members) + js.Serialize(adv) + js.Serialize(relay);
            if (sig == partyShown) return;   // the file is written every second; draw only what changed
            partyShown = sig;
            partyTitle.Text = starting ? T.Get("party.starting") : PStr(st, "party");
            string info = string.Format(T.Get("party.info"), PStr(st, "code"), PNum(st, "slot", 0));
            if (PStr(st, "visibility") != "") info += "  ·  " + T.Get(PStr(st, "visibility") == "private" ? "party.private" : "party.public");
            if (st.ContainsKey("show_name") && st["show_name"] is bool && !(bool)st["show_name"]) info += "  ·  " + T.Get("party.info.hidden");
            partyInfo.Text = starting ? "" : info;
            partyMembers.BeginUpdate();
            partyMembers.Items.Clear();
            if (members != null) foreach (object o in members) partyMembers.Items.Add(o);
            partyMembers.EndUpdate();
            partyTips.SetToolTip(partyMembers, T.Get(partyCanKick ? "party.tip.members.host" : "party.tip.members"));
            var sb = new StringBuilder();
            // The lobby relay said no: why, and when it works again.
            string relayText = PartyRelayText(relay);
            if (relayText != "") { sb.AppendLine(relayText); sb.AppendLine(); }
            // Who can't be reached, and why, in one plain sentence each (GT5Link's own in English, else the launcher's).
            if (members != null) foreach (object o in members)
            {
                var m = o as Dictionary<string, object>;
                if (PStr(m, "state") != "unreachable") continue;
                string err = PStr(m, "error");
                sb.AppendLine(T.Lang == "en" && err != "" ? err
                              : string.Format(T.Get(PStr(relay, "state") == "refused" ? "party.unreach.relay" : "party.unreach"), PStr(m, "name")));
            }
            if (sb.Length > 0) sb.AppendLine();
            if (adv != null)
            {
                int me = PNum(st, "slot", 0), host = PNum(adv, "host", 0), ping = PNum(adv, "your_ping_to_host_ms", -1), best = PNum(adv, "best", 0);
                if (me == host) sb.AppendLine(T.Get("party.ishost"));
                else if (ping >= 0) sb.AppendLine(string.Format(T.Get("party.ping"), ping));
                var opts = adv.ContainsKey("options") ? adv["options"] as object[] : null;
                if (PStr(adv, "suggestion") != "" && opts != null)
                {
                    // The link's rule (15 ms and 15 % better); the sentence made here, in the launcher's language.
                    int bestWorst = -1, curWorst = -1;
                    foreach (object o in opts)
                    {
                        var d = o as Dictionary<string, object>;
                        if (PNum(d, "slot", 0) == best) bestWorst = PNum(d, "worst_ms", -1);
                        if (PBool(d, "current")) curWorst = PNum(d, "worst_ms", -1);
                    }
                    if (bestWorst >= 0 && curWorst >= 0) sb.AppendLine(string.Format(T.Get("party.better"), MemberName(best), bestWorst, curWorst));
                }
                if (opts != null && opts.Length > 1)
                {
                    sb.AppendLine();
                    sb.AppendLine(T.Get("party.options"));
                    foreach (object o in opts)
                    {
                        var d = o as Dictionary<string, object>;
                        sb.AppendLine("     " + PStr(d, "name") + (PBool(d, "current") ? " (" + T.Get("party.host") + ")" : "") + ":   " +
                                      PNum(d, "worst_ms", 0) + " ms  /  " + PNum(d, "avg_ms", 0) + " ms");
                    }
                }
            }
            partyAdvice.Text = sb.ToString();
        }

        void PartyInvite()
        {
            string text = string.Format("Join my GT5 Recomp party \"{0}\": code {1} (launcher > Online parties, or {2})", PStr(partyStatus, "party"), PStr(partyStatus, "code"), LobbyUrl);
            try { Clipboard.SetText(text); status.Text = T.Get("party.copied"); } catch { }
        }

        void PartyLeave()
        {
            if (partyLeaving) return;
            partyLeaving = true;
            try { File.WriteAllText(PartyFile("link.quit"), "quit"); } catch { }
            var pr = partyLink;
            ThreadPool.QueueUserWorkItem(delegate
            {
                bool ended = true;
                try { ended = pr == null || pr.WaitForExit(8000); } catch { }
                if (!ended) try { pr.Kill(); } catch { }   // only the link this launcher started or found, by its process
                try { File.Delete(PartyFile("link_session.json")); } catch { }
                try { File.Delete(PartyFile("link_status.json")); } catch { }
                try
                {
                    BeginInvoke((MethodInvoker)delegate
                    {
                        partyLeaving = false; partyLink = null; partyStatus = null; partyError = "";
                        partyListAt = DateTime.MinValue;
                        PartyShow();
                    });
                }
                catch { partyLeaving = false; partyLink = null; partyStatus = null; }
            });
        }

        // play.bat for this party: the same file with HERE set to the GT5 folder (it runs from .gt5\party) and the party's
        // LAN values after the settings.bat line. Null when play.bat doesn't have those lines.
        string PartyBat()
        {
            try
            {
                string addr = PStr(partyStatus, "address");
                int slot = PNum(partyStatus, "slot", 0), dot = addr.LastIndexOf('.');
                if (slot <= 0 || dot <= 0) return null;
                var peers = new List<string>();
                for (int i = 1; i <= 16; i++) peers.Add(addr.Substring(0, dot) + "." + i);
                var enc = Encoding.GetEncoding(CultureInfo.CurrentCulture.TextInfo.OEMCodePage);   // as cmd reads a .bat
                var lines = new List<string>(File.ReadAllLines(P.PlayBat, enc));
                int here = lines.FindIndex(l => l.TrimStart().StartsWith("set \"HERE=", StringComparison.OrdinalIgnoreCase));
                int call = lines.FindIndex(l => !l.TrimStart().StartsWith("REM", StringComparison.OrdinalIgnoreCase) &&
                                                l.IndexOf("call ", StringComparison.OrdinalIgnoreCase) >= 0 && l.IndexOf("settings.bat\"", StringComparison.OrdinalIgnoreCase) >= 0);
                if (here < 0 || call < 0) return null;
                lines[here] = "set \"HERE=" + (P.Gt5.TrimEnd('\\') + "\\").Replace("%", "%%") + "\"";
                lines.InsertRange(call + 1, new[] {
                    "REM Online party (the launcher's Online parties page): this PC is player " + slot + ", and GT5Link.exe carries the LAN play.",
                    "set \"GT5_LAN=1\"",
                    "set \"GT5_LAN_IP=" + addr + "\"",
                    "set \"GT5_LAN_PEERS=" + string.Join(",", peers.ToArray()) + "\"",
                    "set \"GT5_LAN_ID=" + LanId(PartyPlayer(), slot.ToString(CultureInfo.InvariantCulture)) + "\"",
                    "set \"GT5_LAN_PASSWORD=\"" });
                Directory.CreateDirectory(PartyDir);
                string path = PartyFile("play-party.bat");
                File.WriteAllLines(path, lines.ToArray(), enc);
                return path;
            }
            catch { return null; }
        }

        // ---- Mods: everything that changes the game, in one place ------------------------------------------------
        // Game mods: GT5\mods\<name>\mod.json, a tick each (GT5_MOD_<NAME>, 1 / 0, read at the next start). One that changes
        // the game's code is built into it, so adding or removing one asks to build the game again (update.ps1 -Mods: a
        // re-lift, then the build); one that only changes data is written into memory at start-up (src\gt5_moddata.cpp).
        // RPCS3's community patches become such mods through rpcs3_mods.py (Rpcs3Form), with their settings here. The GT5
        // Master Mod and other mods for the game's files: install_mod.ps1, as on the Help page. Texture packs: the folders
        // in textures\replace (the game reads them with DirectX 12), switched off by moving them to textures\off.
        string modsSig = "";

        Panel BuildModsPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.mods"), y);
            y = AddHelp(p, T.Get("mods.intro"), y - 6, 0);

            y = AddSubHeading(p, T.Get("mods.game"), y + 2);
            var mods = LoadMods();
            if (mods.Count == 0) y = AddHelp(p, T.Get("mods.none"), y - 6, 0);
            else NeedModStates();
            foreach (var m in mods) y = AddModRow(p, m, y);
            var rp = PageButton(p, T.Get("mods.rpcs3"), 0, y + 2, 260);
            rp.Click += delegate { OpenRpcs3(); };
            var rb = PageButton(p, T.Get("mods.rebuild"), 270, y + 2, 220);
            rb.Click += delegate { AskModRebuild(); };
            var cs = PageButton(p, T.Get("mods.carstats"), 500, y + 2, 200);
            cs.Click += delegate { OpenCarStats(); };
            y = AddHelp(p, T.Get("mods.rpcs3.help"), y + 44, 0);
            var am = PageButton(p, T.Get("mods.add"), 0, y, 260);
            am.Click += delegate { InstallModZip(); };
            var mf = PageButton(p, T.Get("mods.folder"), 270, y, 220);
            mf.Click += delegate { OpenFolder(P.Mods); };
            var evb = PageButton(p, T.Get("mods.events"), 500, y, 200);
            evb.Click += delegate { OpenEvents(); };
            y = AddHelp(p, T.Get("mods.add.help"), y + 42, 0);

            // Course Maker tracks high on the page, so both buttons show without scrolling.
            y = AddSubHeading(p, T.Get("mods.tracks"), y + 8);
            var tk = PageButton(p, T.Get("mods.tracks.open"), 0, y, 260);
            tk.Click += delegate { OpenTracks(); };
            var cmb = PageButton(p, T.Get("mods.coursemaker"), 270, y, 220);
            cmb.Click += delegate { OpenCourseMaker(); };
            y = AddHelp(p, T.Get("mods.tracks.help"), y + 42, 0);

            y = AddSubHeading(p, T.Get("help.mm"), y + 8);
            string inst = GameFileModName();
            y = AddHelp(p, inst != "" ? string.Format(T.Get("mods.mm.on"), inst) : T.Get("mods.mm.off"), y - 6, 0);
            var mm = PageButton(p, T.Get("mods.mm.open"), 0, y, 260);
            mm.Click += delegate { OpenMasterMod(); };
            var gz = PageButton(p, T.Get(inst != "" ? "mods.file.remove" : "mods.file.add"), 270, y, 300);
            gz.Click += delegate { OpenGameFileMod(); };
            y = AddHelp(p, T.Get("mods.file.help"), y + 42, 0);
            // The Master Mod's Debug Cam add-on: only when the Master Mod is installed and the add-on's files are here.
            string dcZip, dc = DebugCamState(out dcZip);
            if (dc != "")
            {
                var dcBox = new CheckBox { Text = T.Get("mods.dcam"), AutoSize = true, Location = new Point(0, y + 2), ForeColor = Look.Text, Checked = dc == "on" };
                dcBox.CheckedChanged += delegate { if (comboQuiet) return; SetDebugCam(dcBox.Checked, dcZip, dcBox); };
                p.Controls.Add(dcBox);
                y = AddHelp(p, T.Get("mods.dcam.help"), y + 26, 22);
            }

            // Save backups: the whole save as a zip (save_backup.py). install_mod.ps1 makes one by itself before a mod
            // for the game's files goes on or comes off, which is why this sits under those.
            y = AddSubHeading(p, T.Get("mods.saves"), y + 8);
            string newest = NewestSaveBackup();
            y = AddHelp(p, (newest != "" ? string.Format(T.Get("mods.saves.last"), newest) : T.Get("mods.saves.none")) + " " + T.Get("mods.saves.help"), y - 6, 0);
            var sb1 = PageButton(p, T.Get("mods.saves.now"), 0, y, 260);
            sb1.Click += delegate { BackupSave(); };
            var sb2 = PageButton(p, T.Get("mods.saves.restore"), 270, y, 220);
            sb2.Click += delegate { RestoreSave(); };
            var sb3 = PageButton(p, T.Get("mods.saves.folder"), 500, y, 200);
            sb3.Click += delegate { OpenFolder(SaveBackupDir()); };
            y += 40;
            var sb4 = PageButton(p, T.Get("mods.saves.edit"), 0, y, 260);
            sb4.Click += delegate { OpenSaveEdit(); };
            var sb5 = PageButton(p, T.Get("mods.saves.pics"), 270, y, 220);
            sb5.Click += delegate { OpenProfilePics(); };
            y += 46;

            // Ghost laps: off unless ticked (GT5_GHOSTS); ticked, the Ghosts window's button shows.
            y = AddSubHeading(p, T.Get("mods.ghosts"), y + 8);
            bool ghostsOn = S.Get("GT5_GHOSTS") == "1";
            var ghBox = new CheckBox { Text = T.Get("ghost.share"), AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text, Checked = ghostsOn };
            ghBox.CheckedChanged += delegate
            {
                if (comboQuiet) return;
                S.Set("GT5_GHOSTS", ghBox.Checked ? "1" : ""); SaveQuiet();
                BeginInvoke((MethodInvoker)RebuildModsPage);
            };
            p.Controls.Add(ghBox);
            y = AddHelp(p, T.Get("ghost.share.help"), y + 26, 22);
            if (ghostsOn)
            {
                var gh = PageButton(p, T.Get("ghost.open"), 22, y, 220);
                gh.Click += delegate { OpenGhosts(); };
                y += 42;
            }

            y = AddSubHeading(p, T.Get("mods.tex"), y + 8);
            var packs = TexturePacks();
            if (packs.Count == 0) y = AddHelp(p, T.Get("mods.tex.none"), y - 6, 0);
            foreach (var pk in packs)
            {
                var c = new CheckBox { Text = pk[0], AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text, Checked = pk[1] == "1" };
                string name = pk[0];
                c.CheckedChanged += delegate { if (comboQuiet) return; SetTexturePack(name, c.Checked, c); };
                p.Controls.Add(c);
                y += 30;
            }
            y = AddCheck(p, "texdump", null, "PS3_TEX_DUMP", "1", y + 2);
            var ti = PageButton(p, T.Get("mods.tex.add"), 0, y + 2, 260);
            ti.Click += delegate { AddTexturePack(); };
            var tf = PageButton(p, T.Get("mods.tex.folder"), 270, y + 2, 220);
            tf.Click += delegate { OpenTextureFolder(); };
            y = AddHelp(p, T.Get("mods.tex.help"), y + 44, 0);
            modsSig = ModsSignature();
            return p;
        }

        int AddSubHeading(Panel p, string text, int y)
        {
            p.Controls.Add(new Label { Text = text, Font = Look.F(11f, FontStyle.Bold), ForeColor = Look.Text, AutoSize = true, Location = new Point(0, y + 2) });
            return y + 34;
        }

        FlatButton PageButton(Panel p, string text, int x, int y, int w)
        {
            var b = new FlatButton(text, Look.Panel, Look.NavHot) { Location = new Point(x, y), Size = new Size(w, 34), Font = Look.F(9.5f, FontStyle.Regular) };
            p.Controls.Add(b);
            return b;
        }

        // One game mod: its tick, Remove, a line on what it is, and an RPCS3 patch's settings (each change made into the mod
        // again by rpcs3_mods.py, a moment after the last click).
        int AddModRow(Panel p, ModInfo m, int y)
        {
            var mod = m;
            var c = new CheckBox { Text = m.Name, AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text };
            Func<bool> stored = delegate { string cur = S.Get(mod.Switch); return cur == "" ? mod.Default : cur == "1"; };
            c.Checked = stored();
            c.CheckedChanged += delegate { if (comboQuiet) return; S.Set(mod.Switch, c.Checked ? "1" : "0"); SaveQuiet(); };
            p.Controls.Add(c);
            var rm = new FlatButton(T.Get("mods.remove"), Look.Bg, Look.NavHot) { Size = new Size(100, 28), Location = new Point(600, y - 2),
                                                                                  Font = Look.F(9f, FontStyle.Regular), ForeColor = Look.Dim };
            rm.Click += delegate { RemoveMod(mod); };
            p.Controls.Add(rm);
            // Share: the mod as a zip another player installs with Install a mod. Not an RPCS3 patch (its authors' work,
            // and anyone can add the same patch here), and not a mod with a files folder (a zip doesn't carry it).
            if (mod.Source != "rpcs3" && !mod.Files)
            {
                var sh = new FlatButton(T.Get("mods.share"), Look.Bg, Look.NavHot) { Size = new Size(100, 28), Location = new Point(494, y - 2),
                                                                                    Font = Look.F(9f, FontStyle.Regular), ForeColor = Look.Dim };
                sh.Click += delegate { ShareMod(mod); };
                p.Controls.Add(sh);
            }
            y += 30;
            string what = mod.Source == "rpcs3" ? string.Format(T.Get("mods.by"), mod.Author != "" ? mod.Author : "RPCS3") + " " : "";
            // A mod someone else made says what it is in its own words (as its maker wrote them).
            if (mod.Source != "rpcs3")
            {
                if (mod.Description != "") what += mod.Description.Trim() + " ";
                if (mod.Author != "") what += string.Format(T.Get("mods.author"), mod.Author) + " ";
                if (mod.Version != "") what += string.Format(T.Get("mods.version"), mod.Version) + " ";
            }
            y = AddHelp(p, what + T.Get(mod.Files ? "mods.files" : mod.Cars ? "mods.cars" : mod.Events ? "mods.evpart" : mod.Code ? "mods.code" : "mods.data"), y - 6, 22);
            // What mod_tool.py found about it on this copy of the game, when there is something to say.
            ModState st;
            if (modState.TryGetValue(mod.Folder, out st))
            {
                string note = st.Mistake != "" ? string.Format(T.Get("mods.s.bad"), st.Mistake)
                            : st.Fits == false ? T.Get("mods.s.other")
                            : st.Built == false ? T.Get("mods.s.notbuilt")
                            : st.Clashes.Count > 0 ? string.Format(T.Get("mods.s.clash"), string.Join(", ", st.Clashes.ToArray())) : "";
                if (note != "")
                {
                    var nl = new Label { Text = note, ForeColor = Look.Text, Font = Look.F(8.75f, FontStyle.Regular), Location = new Point(22, y - 8),
                                         MaximumSize = new Size(678, 0), AutoSize = true };
                    p.Controls.Add(nl);
                    y += nl.PreferredHeight + 6;
                }
            }
            if (mod.Source != "rpcs3") return y;
            foreach (var v in mod.Values)
            {
                var vv = v;
                p.Controls.Add(new Label { Text = v.Name, AutoSize = true, ForeColor = Look.Text, Location = new Point(22, y + 4) });
                var wait = new System.Windows.Forms.Timer { Interval = 700 };
                string pending = null;
                wait.Tick += delegate { wait.Stop(); if (pending != null) SetModValue(mod, vv, pending); pending = null; };
                var ctl = v.Make(250, y, v.Value, delegate (string nv) { pending = nv; wait.Stop(); wait.Start(); });
                WheelScrollsPage(ctl);
                p.Controls.Add(ctl);
                y += 36;
            }
            return y + 4;
        }

        void SetModValue(ModInfo mod, ModValue v, string value)
        {
            if (value == v.Value) return;
            if (!File.Exists(ModTools.PatchFile(P))) { strip.Note("nav.mods", "mods.nolist"); return; }
            var vals = new Dictionary<string, string>();
            foreach (var o in mod.Values) vals[o.Name] = o == v ? value : o.Value;
            status.Text = T.Get("mods.val.wait");
            ModTools.Run(this, P, ModTools.AddArgs(P, mod.Title, vals), delegate (int code, string o, string e)
            {
                if (code != 0) { status.Text = string.Format(T.Get("mods.val.fail"), ModTools.LastLine(o, e)); return; }
                v.Value = value;
                modsSig = ModsSignature();
                status.Text = T.Get("mods.val.done");
                if (mod.Code) AskModRebuild();
            });
        }

        void RemoveMod(ModInfo mod)
        {
            if (GameRunning()) { strip.Note("nav.mods", "fail.game"); return; }
            strip.Ask("mods.rm.title", "mods.rm.text", "addon.remove", "ask.keep", delegate
            {
                try { Directory.Delete(mod.Dir, true); }
                catch (Exception e) { status.Text = string.Format(T.Get("mods.rm.fail"), e.Message); return; }
                S.V.Remove(mod.Switch); SaveQuiet();
                RebuildModsPage();
                status.Text = T.Get("mods.rm.done");
                if (mod.Code) AskModRebuild();
            }, null);
        }

        void AskModRebuild()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            strip.Ask("mods.rb.title", "mods.rb.text", "mods.rb.yes", "mods.rb.later", delegate { RunUpdate("-Mods"); }, null);
        }

        void OpenRpcs3()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (!File.Exists(ModTools.Script(P))) { strip.Note("nav.mods", "fail.update"); return; }
            int changed; bool code;
            using (var f = new Rpcs3Form(P)) { f.ShowDialog(this); changed = f.Changed; code = f.CodeChanged; }
            if (changed == 0) return;
            RebuildModsPage();
            status.Text = T.Get("mods.val.done");
            if (code) AskModRebuild();
        }

        void OpenCarStats()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            bool saved;
            using (var f = new CarStatsForm(P)) { f.ShowDialog(this); saved = f.Saved; }
            if (!saved) return;
            RebuildModsPage();
            status.Text = T.Get("mods.val.done");
        }

        void OpenEvents()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            bool saved;
            using (var f = new EventChangesForm(P)) { f.ShowDialog(this); saved = f.Saved; }
            if (!saved) return;
            RebuildModsPage();
            status.Text = T.Get("mods.val.done");
        }

        // ---- mods as zip files, and what each mod does on this copy of the game (scripts\mod_tool.py) ----

        // What mod_tool.py's "status" says about a mod: null = it can't tell.
        class ModState
        {
            public bool? Fits, Built;
            public string Mistake = "";
            public List<string> Clashes = new List<string>();
        }
        readonly Dictionary<string, ModState> modState = new Dictionary<string, ModState>(StringComparer.OrdinalIgnoreCase);
        string modStateFor;      // the mod files (ModFilesSig) the states were asked for
        bool modStateHooked;

        // The mods in GT5\mods and when each mod.json last changed.
        string ModFilesSig()
        {
            var sb = new StringBuilder();
            try
            {
                if (Directory.Exists(P.Mods))
                    foreach (var d in Directory.GetDirectories(P.Mods))
                    {
                        string f = Path.Combine(d, "mod.json");
                        sb.Append('|').Append(Path.GetFileName(d)).Append(File.Exists(f) ? File.GetLastWriteTimeUtc(f).Ticks : 0);
                    }
            }
            catch { }
            return sb.ToString();
        }

        // Asks mod_tool.py once per set of mod files; when its answer has something to say, the page is made again
        // with it. It reads the game's EBOOT and looks into gt5.exe (about half a second), so never on the window's
        // thread, except for the screenshot run, which can't wait for a later answer.
        void NeedModStates()
        {
            if (!ModTools.Ready(P, ModTools.Tool(P))) return;
            var args = new List<string> { ModTools.Tool(P), "status", "--json" };
            if (Program.Screenshot)
            {
                if (modStateFor != null) return;
                modStateFor = ModFilesSig();
                int code; string o, e;
                ModTools.Exec(P, args, out code, out o, out e);
                TakeModStates(o);
                return;
            }
            if (!IsHandleCreated)
            {
                if (modStateHooked) return;
                modStateHooked = true;
                HandleCreated += delegate { BeginInvoke((MethodInvoker)NeedModStates); };
                return;
            }
            string sig = ModFilesSig();
            if (sig == modStateFor) return;
            modStateFor = sig;
            ModTools.Run(this, P, args, delegate (int code, string o, string e)
            {
                if (IsDisposed || sig != ModFilesSig()) return;
                if (TakeModStates(o)) RebuildModsPage();
            });
        }

        // True when a mod's row has something new to show.
        bool TakeModStates(string output)
        {
            var r = ModTools.Json(output);
            object o;
            if (r == null || !r.TryGetValue("mods", out o) || !(o is System.Collections.IEnumerable) || o is string) return false;
            bool had = false, any = false;
            foreach (var st in modState.Values) if (st.Mistake != "" || st.Fits == false || st.Built == false || st.Clashes.Count > 0) had = true;
            modState.Clear();
            foreach (object x in (System.Collections.IEnumerable)o)
            {
                var d = x as Dictionary<string, object>;
                if (d == null) continue;
                var st = new ModState { Mistake = ModTools.Str(d, "mistake") };
                object v;
                if (d.TryGetValue("fits", out v) && v is bool) st.Fits = (bool)v;
                if (d.TryGetValue("built", out v) && v is bool) st.Built = (bool)v;
                if (d.TryGetValue("clashes", out v) && v is System.Collections.IEnumerable && !(v is string))
                    foreach (object c in (System.Collections.IEnumerable)v) st.Clashes.Add(Convert.ToString(c, CultureInfo.InvariantCulture));
                string folder = ModTools.Str(d, "folder");
                if (folder == "") continue;
                modState[folder] = st;
                if (st.Mistake != "" || st.Fits == false || st.Built == false || st.Clashes.Count > 0) any = true;
            }
            return any || had;
        }

        void OpenFolder(string dir)
        {
            try
            {
                Directory.CreateDirectory(dir);
                Process.Start("explorer.exe", "\"" + dir.TrimEnd('\\') + "\"");
            }
            catch (Exception e) { status.Text = e.Message; }
        }

        // Install a mod (.zip): mod_tool.py checks it against this copy of the game and puts it in GT5\mods.
        void InstallModZip()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (!ModTools.Ready(P, ModTools.Tool(P))) { strip.Note("nav.mods", "fail.update"); return; }
            var dlg = new OpenFileDialog { Filter = "Mod (*.zip)|*.zip", Title = T.Get("mods.add") };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            InstallModZip(dlg.FileName, false);
        }

        void InstallModZip(string zip, bool replace)
        {
            var args = new List<string> { ModTools.Tool(P), "install", zip, "--json" };
            if (replace) args.Add("--replace");
            status.Text = T.Get("mods.in.wait");
            ModTools.Run(this, P, args, delegate (int code, string o, string e)
            {
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok"))
                {
                    if (!replace && ModTools.Str(r, "why") == "there")
                    {
                        status.Text = "";
                        strip.Ask("mods.in.rep.title", "mods.in.rep.text", "mods.in.rep.yes", "ask.keep", delegate { InstallModZip(zip, true); }, null);
                        return;
                    }
                    status.Text = ModTools.Why(r, "mods.in.f.", "mods.in.f.other", o, e);
                    return;
                }
                bool code2 = ModTools.True(r, "code");
                object fits;
                bool other = r.TryGetValue("fits", out fits) && fits is bool && !(bool)fits;
                modStateFor = null;
                RebuildModsPage();
                status.Text = T.Get(other ? "mods.in.other" : code2 ? "mods.in.code" : "mods.in.done");
                if (code2 && !other) AskModRebuild();
            });
        }

        // Share: the mod as <name>.zip. The Car stats window's mod is the port's own name (car-stats), so the zip's
        // name becomes the shared mod's.
        void ShareMod(ModInfo mod)
        {
            if (!ModTools.Ready(P, ModTools.Tool(P))) { strip.Note("nav.mods", "fail.update"); return; }
            bool own = mod.Folder.Equals("car-stats", StringComparison.OrdinalIgnoreCase) || mod.Folder.Equals("event-changes", StringComparison.OrdinalIgnoreCase);
            string ownName = "my-" + mod.Folder.ToLowerInvariant();   // the port's own names can't be a shared mod's
            var dlg = new SaveFileDialog { Filter = "Mod (*.zip)|*.zip", Title = T.Get("mods.share"), FileName = (own ? ownName : mod.Folder) + ".zip", OverwritePrompt = true };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            var args = new List<string> { ModTools.Tool(P), "export", mod.Folder, dlg.FileName, "--json" };
            if (own)
            {
                var nm = new StringBuilder();
                foreach (char ch in Path.GetFileNameWithoutExtension(dlg.FileName).ToLowerInvariant())
                    nm.Append(ch >= 'a' && ch <= 'z' || ch >= '0' && ch <= '9' ? ch : '-');
                string name = nm.ToString().Trim('-');
                if (name.Length > 40) name = name.Substring(0, 40).Trim('-');
                if (name == "" || name == "car-stats" || name == "event-changes" || name == "half-rate" || name == "unlock-fps") name = ownName;
                args.Add("--as"); args.Add(name);
            }
            string file = dlg.FileName;
            ModTools.Run(this, P, args, delegate (int code, string o, string e)
            {
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok")) { status.Text = ModTools.Why(r, "mods.share.f.", "mods.share.fail", o, e); return; }
                status.Text = string.Format(T.Get("mods.share.done"), Path.GetFileName(file));
                try { Process.Start("explorer.exe", "/select,\"" + file + "\""); } catch { }
            });
        }

        // ---- save backups (scripts\save_backup.py) ----

        string SaveBackupDir() { return Path.Combine(P.Gt5, "save_backups"); }

        // The newest backup's date and time as its name has them ("2026-12-04 07:43"), "" when there is none.
        string NewestSaveBackup()
        {
            try
            {
                if (!Directory.Exists(SaveBackupDir())) return "";
                string best = "";
                foreach (string f in Directory.GetFiles(SaveBackupDir(), "save-????????-??????*.zip"))
                {
                    string n = Path.GetFileName(f);
                    if (string.CompareOrdinal(n.Substring(0, 20), best == "" ? "" : best.Substring(0, 20)) > 0) best = n;
                }
                if (best == "") return "";
                string s = best.Substring(5, 15);
                return s.Substring(0, 4) + "-" + s.Substring(4, 2) + "-" + s.Substring(6, 2) + " " + s.Substring(9, 2) + ":" + s.Substring(11, 2);
            }
            catch { return ""; }
        }

        // Safe while the game runs: it only reads the save.
        void BackupSave()
        {
            if (!ModTools.Ready(P, ModTools.SaveTool(P))) { strip.Note("mods.saves", "fail.update"); return; }
            status.Text = T.Get("save.wait");
            ModTools.Run(this, P, new List<string> { ModTools.SaveTool(P), "backup", "--json" }, delegate (int code, string o, string e)
            {
                var r = ModTools.Json(o);
                if (code != 0 || r == null || !ModTools.True(r, "ok"))
                {
                    status.Text = ModTools.Str(r, "why") == "nosave" ? T.Get("save.nosave") : string.Format(T.Get("save.fail"), r != null ? ModTools.Str(r, "text") : ModTools.LastLine(o, e));
                    return;
                }
                RebuildModsPage();
                status.Text = string.Format(T.Get("save.done"), ModTools.Str(r, "name"));
            });
        }

        void RestoreSave()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("mods.saves", "fail.game"); return; }
            if (!ModTools.Ready(P, ModTools.SaveTool(P))) { strip.Note("mods.saves", "fail.update"); return; }
            var dlg = new OpenFileDialog { Filter = "Save backup (save-*.zip)|save-*.zip", Title = T.Get("mods.saves.restore") };
            try { if (Directory.Exists(SaveBackupDir())) dlg.InitialDirectory = SaveBackupDir(); } catch { }
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            string zip = dlg.FileName;
            strip.Ask("save.ask.title", "save.ask.text", "save.ask.yes", "ask.keep", delegate
            {
                if (GameRunning() || running) { strip.Note("mods.saves", "fail.game"); return; }
                status.Text = T.Get("save.r.wait");
                ModTools.Run(this, P, new List<string> { ModTools.SaveTool(P), "restore", zip, "--json" }, delegate (int code, string o, string e)
                {
                    var r = ModTools.Json(o);
                    if (code != 0 || r == null || !ModTools.True(r, "ok"))
                    {
                        string why = ModTools.Str(r, "why");
                        status.Text = why == "notbackup" ? T.Get("save.r.notbackup") : why == "othergame" ? T.Get("save.r.other") : why == "game" ? T.Get("fail.game")
                                    : string.Format(T.Get("save.r.fail"), r != null ? ModTools.Str(r, "text") : ModTools.LastLine(o, e));
                        return;
                    }
                    RebuildModsPage();
                    status.Text = string.Format(T.Get("save.r.done"), ModTools.Str(r, "kept"));
                });
            }, null);
        }

        // Credits and levels (scripts\save_edit.py). The window backs the save up before it changes it, so the
        // page is drawn again afterwards: its line names the newest backup.
        void OpenSaveEdit()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("mods.saves", "fail.game"); return; }
            if (!ModTools.Ready(P, ModTools.SaveEditTool(P))) { strip.Note("mods.saves", "fail.update"); return; }
            using (var f = new SaveEditForm(P, GameRunning)) f.ShowDialog(this);
            RebuildModsPage();
        }

        // Profile pictures of the player's own (the game may be running: it reads them again in GT Mode).
        void OpenProfilePics()
        {
            using (var f = new ProfilePicsForm(P)) f.ShowDialog(this);
        }

        void OpenTracks()
        {
            using (var f = new TracksForm(P, GameRunning)) f.ShowDialog(this);
        }

        void OpenGhosts()
        {
            using (var f = new GhostsForm(P, GameRunning)) f.ShowDialog(this);
        }

        // GT5 Course Maker, with this install's GT5 folder (where the game's save and track helper are).
        void OpenCourseMaker()
        {
            string exe = Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "GT5CourseMaker.exe");
            if (!File.Exists(exe)) { MessageBox.Show(this, T.Get("mods.coursemaker.none"), "GT5"); return; }
            try
            {
                var psi = new ProcessStartInfo(exe, "--game \"" + P.Gt5.TrimEnd('\\') + "\"") { UseShellExecute = false, WorkingDirectory = P.Root };
                Process.Start(psi);
            }
            catch (Exception e) { MessageBox.Show(this, e.Message, "GT5"); }
        }

        // The Master Mod's Debug Cam add-on (its zip has it beside the mod, as Debug_Cam_Addon; the mod's own guide puts it
        // on after the mod). install_mod.ps1 -Addon puts it on and keeps the mod's files it replaces; -Off puts them back.
        // "" when it isn't offered (no Master Mod, or its files aren't here), else "on" / "off". zip: the Master Mod's own
        // zip in downloads\mods (master_mod.ps1 keeps it there), for a mod installed before install_mod.ps1 kept add-ons.
        const string DebugCam = "Debug_Cam_Addon";
        string dcamZipChecked; bool dcamZipHas;
        string DebugCamState(out string zip)
        {
            zip = null;
            try
            {
                string games = Path.Combine(P.Gt5, "hdd0", "game");
                if (!Directory.Exists(games)) return "";
                foreach (string g in Directory.GetDirectories(games))
                {
                    string usr = Path.Combine(g, "USRDIR"), f = Path.Combine(usr, "mod_installed.txt");
                    if (!File.Exists(f)) continue;
                    string mod = "";
                    foreach (string l in File.ReadAllLines(f)) if (l.StartsWith("mod: ")) { mod = l.Substring(5).Trim(); break; }
                    if (mod.IndexOf("Master_Mod", StringComparison.OrdinalIgnoreCase) < 0) return "";
                    string on = Path.Combine(usr, "addon_installed.txt");
                    if (File.Exists(on) && Array.IndexOf(File.ReadAllLines(on), "addon: " + DebugCam) >= 0) return "on";
                    string kept = Path.Combine(usr, "mod_addons", DebugCam);
                    if (File.Exists(Path.Combine(kept, "from.txt")) && Directory.Exists(Path.Combine(kept, "PDIPFS")) &&
                        Directory.GetFiles(Path.Combine(kept, "PDIPFS"), "*", SearchOption.AllDirectories).Length > 0) return "off";
                    string z = Path.Combine(P.Root ?? P.Gt5, "downloads", "mods", mod + ".zip");
                    if (mod.IndexOfAny(Path.GetInvalidFileNameChars()) >= 0 || !File.Exists(z)) return "";
                    // The zip's list of files, read once per zip (it is about 400 MB; only its directory is read).
                    string sig = z + "|" + File.GetLastWriteTimeUtc(z).Ticks;
                    if (sig != dcamZipChecked)
                    {
                        dcamZipChecked = sig; dcamZipHas = false;
                        var names = MiniZip.Names(z);
                        if (names != null) foreach (string n in names) if (n.StartsWith(DebugCam + "/PDIPFS/") && !n.EndsWith("/")) { dcamZipHas = true; break; }
                    }
                    if (!dcamZipHas) return "";
                    zip = z;
                    return "off";
                }
            }
            catch { }
            return "";
        }

        void SetDebugCam(bool on, string zip, CheckBox c)
        {
            Action undo = delegate { comboQuiet = true; c.Checked = !on; comboQuiet = false; };
            if (strip.Busy) { status.Text = T.Get("busy"); undo(); return; }
            if (GameRunning() || running) { strip.Note("help.mm", "fail.game"); undo(); return; }
            if (!File.Exists(ModScript())) { strip.Note("help.mm", "fail.update"); undo(); return; }
            var j = new HelperJob { TitleKey = on ? "dcam.title" : "dcam.rtitle", StartKey = on ? "st.install" : "st.remove", Script = ModScript(),
                                    Log = "install_mod-addon", DoneKey = on ? "dcam.on" : "dcam.off" };
            j.Args.Add("-Addon"); j.Args.Add(DebugCam);
            if (!on) j.Args.Add("-Off");
            else if (zip != null) { j.Args.Add("-Zip"); j.Args.Add(zip); }
            j.Ended = delegate (bool ok)
            {
                status.Text = T.Get(ok ? (on ? "dcam.on" : "dcam.off") : "dcam.fail");
                RebuildModsPage();
            };
            StartJob(j);
        }

        // The Mods page made again in its place (after a mod came or went), the others left as they are.
        void RebuildModsPage()
        {
            Panel old;
            if (!pages.TryGetValue("nav.mods", out old)) return;
            int sy = old.AutoScrollPosition.Y;
            rows.Remove("PS3_TEX_DUMP");   // the page's one settings row (greyed with Vulkan): made again with the page
            var np = BuildModsPage();
            foreach (Control c in np.Controls) builtTop[c] = c.Top;
            np.Dock = DockStyle.Fill; np.Visible = old.Visible;
            np.HorizontalScroll.Maximum = 0; np.HorizontalScroll.Visible = false;
            np.AutoScroll = true;
            DarkScroll(np);
            int i = content.Controls.GetChildIndex(old);
            content.Controls.Add(np);
            content.Controls.SetChildIndex(np, i);
            pages["nav.mods"] = np;
            content.Controls.Remove(old);
            old.Dispose();
            ApplyRows();
            np.AutoScrollPosition = new Point(0, -sy);
        }

        // What the Mods page shows, in a few words: when it differs from the page's, the page is made again.
        string ModsSignature()
        {
            var sb = new StringBuilder(GameFileModName());
            string dcZip;
            sb.Append("|dcam ").Append(DebugCamState(out dcZip));
            try
            {
                if (Directory.Exists(P.Mods))
                    foreach (var d in Directory.GetDirectories(P.Mods))
                    {
                        string f = Path.Combine(d, "mod.json");
                        sb.Append('|').Append(Path.GetFileName(d)).Append(File.Exists(f) ? File.GetLastWriteTimeUtc(f).Ticks : 0);
                    }
            }
            catch { }
            foreach (var pk in TexturePacks()) sb.Append('|').Append(pk[0]).Append(pk[1]);
            sb.Append("|save ").Append(NewestSaveBackup());
            return sb.ToString();
        }

        // The mod for the game's files that is installed (install_mod.ps1's list in the update data), "" when none.
        string GameFileModName()
        {
            try
            {
                string games = Path.Combine(P.Gt5, "hdd0", "game");
                if (Directory.Exists(games))
                    foreach (string g in Directory.GetDirectories(games))
                    {
                        string f = Path.Combine(g, "USRDIR", "mod_installed.txt");
                        if (!File.Exists(f)) continue;
                        foreach (string l in File.ReadAllLines(f))
                            if (l.StartsWith("mod:")) return l.Substring(4).Trim().Replace('_', ' ');
                        return "?";
                    }
            }
            catch { }
            return "";
        }

        string TexDir(string sub) { return Path.Combine(P.Gt5, "textures", sub); }

        // [name, "1" used / "0" kept but not used]
        List<string[]> TexturePacks()
        {
            var l = new List<string[]>();
            foreach (var sub in new[] { "replace", "off" })
            {
                try
                {
                    if (Directory.Exists(TexDir(sub)))
                        foreach (var d in Directory.GetDirectories(TexDir(sub))) l.Add(new[] { Path.GetFileName(d), sub == "replace" ? "1" : "0" });
                }
                catch { }
            }
            l.Sort(delegate (string[] a, string[] b) { return string.Compare(a[0], b[0], StringComparison.OrdinalIgnoreCase); });
            return l;
        }

        void SetTexturePack(string name, bool on, CheckBox c)
        {
            string from = Path.Combine(TexDir(on ? "off" : "replace"), name), to = Path.Combine(TexDir(on ? "replace" : "off"), name);
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(to));
                Directory.Move(from, to);
                status.Text = T.Get(on ? "tex.on" : "tex.off");
            }
            catch (Exception e)
            {
                status.Text = string.Format(T.Get("tex.fail"), e.Message);
                comboQuiet = true; c.Checked = !on; comboQuiet = false;
            }
            modsSig = ModsSignature();
        }

        void AddTexturePack()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            string script = Path.Combine(P.Gt5, "scripts", "add_texpack.ps1");
            if (!File.Exists(script)) { strip.Note("nav.mods", "fail.update"); return; }
            var dlg = new OpenFileDialog { Filter = "Texture pack (*.zip)|*.zip", Title = T.Get("mods.tex.add") };
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            var j = new HelperJob { TitleKey = "tex.title", Script = script, Log = "add_texpack", DoneKey = "tex.done", AutoHide = false };
            j.Args.Add(dlg.FileName);
            j.Explain = delegate (string l, bool worked)
            {
                if (worked) return null;
                if (l.StartsWith("This zip has no texture files")) return "tex.f.none";
                if (l.StartsWith("A pack named")) return "tex.f.there";
                return null;
            };
            j.Ended = delegate (bool ok) { RebuildModsPage(); status.Text = T.Get(ok ? "tex.done" : "tex.notdone"); };
            StartJob(j);
        }

        void OpenTextureFolder()
        {
            try
            {
                Directory.CreateDirectory(TexDir("replace"));
                Process.Start("explorer.exe", "\"" + TexDir("replace") + "\"");
            }
            catch (Exception e) { status.Text = e.Message; }
        }

        List<ModInfo> LoadMods()
        {
            var list = new List<ModInfo>();
            try
            {
                if (!Directory.Exists(P.Mods)) return list;
                var js = new JavaScriptSerializer();
                foreach (var dir in Directory.GetDirectories(P.Mods))
                {
                    string f = Path.Combine(dir, "mod.json");
                    if (!File.Exists(f)) continue;
                    try
                    {
                        var d = js.Deserialize<Dictionary<string, object>>(File.ReadAllText(f));
                        object o;
                        string name = d.TryGetValue("name", out o) && o != null ? o.ToString() : Path.GetFileName(dir);
                        if (name.Equals("unlock-fps", StringComparison.OrdinalIgnoreCase)) continue;
                        // half-rate is the Frame rate setting's 30 (Display page; the game switches it while it runs).
                        if (name.Equals("half-rate", StringComparison.OrdinalIgnoreCase)) continue;
                        // The ones the port ships have a few words of their own; another shows its name (its own
                        // description is for MODDING.md readers, not a row's caption).
                        string label = T.Get("mod." + name.ToLowerInvariant());
                        var m = new ModInfo { Name = label != "mod." + name.ToLowerInvariant() ? label : name, Description = "" };
                        m.Default = d.TryGetValue("default", out o) && o is bool && (bool)o;
                        m.Switch = "GT5_MOD_" + name.Replace("-", "_").ToUpperInvariant();
                        m.Dir = dir; m.Folder = Path.GetFileName(dir);
                        m.Source = ModTools.Str(d, "source"); m.Title = ModTools.Str(d, "title"); m.Author = ModTools.Str(d, "author");
                        m.Version = ModTools.Str(d, "version");
                        // Its maker's own words, for a mod that isn't the port's or an RPCS3 patch (those have theirs).
                        if (label == "mod." + name.ToLowerInvariant() && m.Source != "rpcs3")
                        {
                            m.Description = ModTools.Str(d, "description");
                            if (m.Description.Length > 300) m.Description = m.Description.Substring(0, 300).TrimEnd() + "...";
                            if (m.Author.Length > 60) m.Author = m.Author.Substring(0, 60);
                            if (m.Version.Length > 20) m.Version = m.Version.Substring(0, 20);
                        }
                        else if (m.Source != "rpcs3") { m.Author = ""; m.Version = ""; }
                        m.Code = ModTools.Has(d, "patches"); m.Data = ModTools.Has(d, "data"); m.Cars = d.ContainsKey("cars"); m.Events = d.ContainsKey("events");
                        try { m.Files = Directory.Exists(Path.Combine(dir, "files")) && Directory.GetFiles(Path.Combine(dir, "files"), "*", SearchOption.AllDirectories).Length > 0; }
                        catch { m.Files = false; }
                        if (m.Source == "rpcs3" && m.Title != "") m.Name = m.Title;
                        m.Values = ModValue.ListFrom(d);
                        list.Add(m);
                    }
                    catch { }
                }
            }
            catch { }
            return list;
        }

        Panel BuildUpdatesPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.updates"), y);
            installedLabel = new Label { AutoSize = true, Location = new Point(0, y), ForeColor = Look.Text, Font = Look.F(10.5f, FontStyle.Regular) };
            latestLabel = new Label { AutoSize = true, Location = new Point(0, y + 28), ForeColor = Look.Text, Font = Look.F(10.5f, FontStyle.Regular) };
            p.Controls.Add(installedLabel); p.Controls.Add(latestLabel);
            y += 66;
            var check = new FlatButton(T.Get("upd.check"), Look.Panel, Look.NavHot) { Location = new Point(0, y), Size = new Size(150, 38) };
            check.Click += delegate { CheckForUpdates(true); };
            updateButton = new FlatButton(T.Get("upd.now"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(162, y), Size = new Size(170, 38), Font = Look.F(10.5f, FontStyle.Bold) };
            updateButton.Click += delegate { RunUpdate(null); };
            p.Controls.Add(check); p.Controls.Add(updateButton);
            // The test build, right beside Update now: greyed while there is none newer than the release.
            testButton = new FlatButton(T.Get("upd.test.none"), Look.Panel, Look.NavHot) { Location = new Point(344, y), Size = new Size(240, 38), Font = Look.F(10.5f, FontStyle.Bold) };
            testButton.Click += delegate { AskTestBuild(); };
            p.Controls.Add(testButton);
            y += 46;
            testLabel = new Label { AutoSize = false, Location = new Point(0, y), Size = new Size(700, 40), ForeColor = Look.Dim, Font = Look.F(9.5f, FontStyle.Regular), Text = T.Get("upd.test.line.none") };
            p.Controls.Add(testLabel);
            y += 44;
            p.Controls.Add(new Label { Text = T.Get("upd.notes"), AutoSize = true, Location = new Point(0, y + 4), Font = Look.F(10.5f, FontStyle.Bold), ForeColor = Look.Text });
            // Which notes the box shows: the release's or the test build's (only while there is a test build to show).
            notesRelBtn = new FlatButton("", Look.NavHot, Look.NavHot) { Location = new Point(130, y), Size = new Size(170, 28), Font = Look.F(9f, FontStyle.Regular), Visible = false };
            notesTestBtn = new FlatButton("", Look.Panel, Look.NavHot) { Location = new Point(306, y), Size = new Size(170, 28), Font = Look.F(9f, FontStyle.Regular), Visible = false };
            notesRelBtn.Click += delegate { ShowNotes(false); };
            notesTestBtn.Click += delegate { ShowNotes(true); };
            p.Controls.Add(notesRelBtn); p.Controls.Add(notesTestBtn);
            notes = new TextBox { Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, BackColor = Look.Panel, ForeColor = Look.Text, BorderStyle = BorderStyle.None, Location = new Point(0, y + 32), Size = new Size(700, 170), Font = Look.F(9f, FontStyle.Regular) };
            p.Controls.Add(notes);
            SetUpdateButton(latestTag != "" && Newer(latestTag, P.InstalledVersion()));
            SetTestButton();
            // The release notes take the room the window gives them (at least as before).
            var nb = notes;
            p.Resize += delegate
            {
                if (nb.IsDisposed) return;
                nb.Width = Math.Min(1100, Math.Max(700, p.ClientSize.Width - 4));   // wider than that is hard to read
                if (testLabel != null && !testLabel.IsDisposed) testLabel.Width = nb.Width;
                nb.Height = Math.Max(170, p.ClientSize.Height - (nb.Top - p.AutoScrollPosition.Y) - 8);
            };
            return p;
        }

        // The game stopped at its start because it was built for a processor with more than this PC's has (the install
        // folder moved here from another PC; src/gt5_cpuguard.c, exit code 22): Update now builds it again for this one,
        // and stays on until it has (update.ps1 sees the same line in play.err). Asked once, right after that start.
        bool cpuBuild;
        void CpuNeedsBuild(int what, bool ask)
        {
            if (what == 2) { status.Text = T.Get("cpu.old"); return; }
            cpuBuild = true;
            status.Text = T.Get("cpu.status");
            SetUpdateButton(latestTag != "" && Newer(latestTag, P.InstalledVersion()));
            if (ask) strip.Ask("cpu.ask", "cpu.text", "upd.now", "ask.notnow", delegate { if (!GameRunning() && !running) RunUpdate(null); }, null);
        }

        // The last update was stopped while it converted or built the game (the window closed, the PC went off, a build
        // error): the folder already carries the new version's name, with the old game in it. update.ps1 leaves a note
        // (.gt5\build-pending.txt) from the start of that work until the build is done; while it is there, Update now
        // stays on and finishes the job.
        static bool BuildPending(Paths p) { try { return File.Exists(Path.Combine(p.Root, ".gt5", "build-pending.txt")); } catch { return false; } }
        void UpdateUnfinished()
        {
            cpuBuild = true;
            status.Text = T.Get("upd.unfinished");
            SetUpdateButton(latestTag != "" && Newer(latestTag, P.InstalledVersion()));
        }

        // Update now is the blue button to press only when a newer release is there (or the game has to be built for
        // this PC's processor, CpuNeedsBuild, or the last update didn't finish, UpdateUnfinished); otherwise it is greyed. On a test build it always takes the copy back to
        // the release: "Back to the release" while no newer release is out.
        void SetUpdateButton(bool newer)
        {
            if (updateButton == null || updateButton.IsDisposed) return;
            bool test = OnTestBuild();
            bool on = newer || test || cpuBuild;
            updateButton.Text = test && !newer ? T.Get("upd.back") : T.Get("upd.now");
            updateButton.Enabled = on;
            updateButton.Normal = on ? Look.Blue : Look.Panel;
            updateButton.BackColor = updateButton.Normal;
            updateButton.ForeColor = on ? Look.Text : Look.Dim;
        }

        // update.ps1 names a test build by its pre-release's tag (test-build-<n>, which ship-test.ps1 puts on it).
        bool OnTestBuild() { return P.InstalledVersion().StartsWith("test-build-", StringComparison.OrdinalIgnoreCase); }
        static string TestNumber(string tag) { return Regex.Replace(tag ?? "", "^test-build-", "", RegexOptions.IgnoreCase); }

        // The test build's button and line: amber while a test build newer than the release is there to try (or, on a
        // test build, a newer one); otherwise greyed, and the line says so.
        void SetTestButton()
        {
            if (testButton == null || testButton.IsDisposed) return;
            bool test = OnTestBuild();
            string inst = P.InstalledVersion(), n = TestNumber(testTag);
            bool offer = testNewer && !(test && string.Equals(inst, testTag, StringComparison.OrdinalIgnoreCase));
            testButton.Text = offer ? string.Format(T.Get(test ? "upd.test.update" : "upd.test.try"), n) : T.Get(test ? "upd.test.on" : "upd.test.none");
            testButton.Enabled = offer;
            testButton.Normal = offer ? Amber : Look.Panel;
            testButton.FlatAppearance.MouseOverBackColor = testButton.FlatAppearance.MouseDownBackColor = offer ? AmberHot : Look.NavHot;
            testButton.BackColor = testButton.Normal;
            testButton.ForeColor = offer ? Look.Text : Look.Dim;
            if (testLabel != null)
            {
                testLabel.Text = test ? string.Format(T.Get("upd.test.line.on"), TestNumber(inst))
                               : testNewer ? string.Format(T.Get("upd.test.line"), n, testDate) : T.Get("upd.test.line.none");
                testLabel.ForeColor = test || testNewer ? Look.Text : Look.Dim;
            }
            bool both = testBody != "" && (testNewer || test);
            if (notesRelBtn != null)
            {
                notesRelBtn.Visible = notesTestBtn.Visible = both;
                if (both)
                {
                    notesRelBtn.Text = string.Format(T.Get("upd.notes.release"), latestTag);
                    notesTestBtn.Text = string.Format(T.Get("upd.notes.test"), n);
                }
            }
        }

        // The notes box shows the release's notes, or the test build's.
        void ShowNotes(bool test)
        {
            if (notes == null || notes.IsDisposed) return;
            notes.Text = PlainText(test ? testBody : relBody);
            if (notesRelBtn != null)
            {
                // The notes shown: its tab lit, the other one dim.
                notesRelBtn.Normal = notesRelBtn.BackColor = test ? Look.Bg : Look.NavHot;
                notesTestBtn.Normal = notesTestBtn.BackColor = test ? Look.NavHot : Look.Bg;
                notesRelBtn.ForeColor = test ? Look.Dim : Look.Text;
                notesTestBtn.ForeColor = test ? Look.Text : Look.Dim;
            }
        }

        // Try the test build: one question first (it may be rougher than the release), then update.ps1 -Test.
        void AskTestBuild()
        {
            if (testTag == "" || !testNewer) return;
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("upd.now", "upd.running"); return; }
            string n = TestNumber(testTag);
            if (OnTestBuild()) { RunUpdate("-Test"); return; }   // already trying test builds: straight to the newer one
            strip.Ask(string.Format(T.Get("upd.test.ask"), n), "upd.test.ask.text", "upd.test.ask.yes", "ask.notnow",
                      delegate { if (!GameRunning() && !running) RunUpdate("-Test"); }, null);
        }

        Panel BuildHelpPage()
        {
            var p = NewPage(); int y = 0;
            y = AddHeading(p, T.Get("nav.help"), y);
            string[][] links = {
                new[] { "help.save", "save" }, new[] { "help.logs", "logs" }, new[] { "help.report", "https://github.com/MormonFTP-hub/gt5-recomp/issues/new/choose" },
                new[] { "help.readme", "https://github.com/MormonFTP-hub/gt5-recomp#faq" },
                new[] { "help.changes", "https://github.com/MormonFTP-hub/gt5-recomp/blob/main/CHANGELOG.md" },
                new[] { "help.discord", "https://discord.gg/xvhGcuD7Kk" },
                new[] { "help.shaders", "shaders" }, new[] { "help.version", "version" }, new[] { "help.pkg", "pkg" }, new[] { "help.mm", "mm" },
            };
            // Two columns (the list no longer fits in one without scrolling): the first half down the left.
            int rows = (links.Length + 1) / 2, y0 = y;
            for (int i = 0; i < links.Length; i++)
            {
                var l = links[i];
                var b = new FlatButton(T.Get(l[0]), Look.Panel, Look.NavHot) { Location = new Point(i < rows ? 0 : 316, y0 + (i % rows) * 48), Size = new Size(300, 40), TextAlign = ContentAlignment.MiddleLeft, Padding = new Padding(10, 0, 0, 0) };
                string target = l[1];
                b.Click += delegate { HelpAction(target); };
                p.Controls.Add(b);
            }
            y = y0 + rows * 48;
            y = AddHelp(p, T.Get("help.about"), y + 6, 0);
            return p;
        }

        void HelpAction(string what)
        {
            try
            {
                if (what == "logs") { Directory.CreateDirectory(P.Logs); Process.Start("explorer.exe", "\"" + P.Logs + "\""); return; }
                if (what == "shaders") { ClearShaderCache(); return; }
                if (what == "version")
                {
                    if (strip.Busy) { status.Text = T.Get("busy"); return; }
                    if (GameRunning() || running) { strip.Note("help.version", "fail.game"); return; }
                    if (!File.Exists(VersionScript())) { strip.Note("help.version", "fail.update"); return; }
                    string choice = null, ver = null;
                    Cursor = Cursors.WaitCursor;
                    using (var f = new VersionForm(VersionScript(), P.Gt5))
                    {
                        Cursor = Cursors.Default;
                        f.ShowDialog(this);
                        choice = f.Choice; ver = f.Version;
                    }
                    if (choice == "dlc") { HelpAction("pkg"); return; }
                    if (choice == "version" && ver != null)
                    {
                        if (GameRunning() || running) { strip.Note("help.version", "fail.game"); return; }
                        RunVersion(ver);
                    }
                    return;
                }
                if (what == "pkg")
                {
                    if (strip.Busy) { status.Text = T.Get("busy"); return; }
                    if (GameRunning() || running) { strip.Note("help.pkg", "fail.game"); return; }
                    if (!File.Exists(PkgScript())) { strip.Note("help.pkg", "fail.update"); return; }
                    var dlg = new OpenFileDialog();
                    dlg.Filter = "PS3 packages (*.pkg)|*.pkg"; dlg.Multiselect = true; dlg.Title = T.Get("help.pkg");
                    if (dlg.ShowDialog(this) != DialogResult.OK || dlg.FileNames.Length == 0) return;
                    InstallPkg(dlg.FileNames);
                    return;
                }
                if (what == "mm") { OpenMasterMod(); return; }
                if (what == "mod") { OpenGameFileMod(); return; }
                if (what == "save")
                {
                    string desk = Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory);
                    var saved = new List<string>();
                    // The logs as one report file with this PC's names and folders taken out (ProblemReport), no longer
                    // as copies of the logs themselves (those named the Windows user in every path).
                    string lastErr = Path.Combine(P.Logs, "play.err");
                    if (File.Exists(lastErr) || File.Exists(Path.Combine(P.Logs, "play.out")) || File.Exists(Path.Combine(P.Logs, "update.log")))
                    {
                        Cursor = Cursors.WaitCursor;
                        try { saved.Add(Path.GetFileName(ProblemReport.Save(P, ProblemReport.Classify(lastErr, null, -1), desk, null))); }
                        finally { Cursor = Cursors.Default; }
                    }
                    // The list of what this PC's game has drawn (keys only, no game data): with it, the port's own list
                    // gets other players' tracks and cars. As text, one record a line, so a report form takes it.
                    try
                    {
                        string keys = Path.Combine(P.Gt5, "scratch", "shader_keys", "shader_keys.lst");
                        if (File.Exists(keys))
                        {
                            byte[] all = File.ReadAllBytes(keys);
                            const int rec = 496;
                            var sb = new StringBuilder();
                            for (int o = 0; o + rec <= all.Length; o += rec) sb.AppendLine(Convert.ToBase64String(all, o, rec));
                            string dst = Path.Combine(desk, "gt5-shader-keys.txt");
                            File.WriteAllText(dst, sb.ToString(), new UTF8Encoding(false));
                            saved.Add(Path.GetFileName(dst));
                        }
                    }
                    catch { }
                    MessageBox.Show(this, saved.Count == 0 ? T.Get("help.nologs") : string.Format(T.Get("help.saved"), string.Join(", ", saved.ToArray())), "GT5");
                    return;
                }
                Process.Start(what);
            }
            catch (Exception e) { MessageBox.Show(this, e.Message, "GT5"); }
        }

        // The compiled-shader cache (ClearShaders.bat does the same): GT5\scratch\rsx_shader_cache_v*, and the Linux
        // build's GT5\shadercache. It only saves compile time (a shader is reused only for the exact same source), so
        // clearing it is safe; the game compiles what it needs again.
        void ClearShaderCache()
        {
            if (GameRunning() || running) { MessageBox.Show(this, T.Get("shaders.running"), "GT5"); return; }
            var dirs = new List<string>();
            string scratch = Path.Combine(P.Gt5, "scratch");
            if (Directory.Exists(scratch)) dirs.AddRange(Directory.GetDirectories(scratch, "rsx_shader_cache_v*"));
            string vk = Path.Combine(P.Gt5, "shadercache");
            if (Directory.Exists(vk)) dirs.Add(vk);
            long bytes = 0; int files = 0;
            foreach (var d in dirs)
                foreach (var f in Directory.GetFiles(d, "*", SearchOption.AllDirectories))
                {
                    files++;
                    try { bytes += new FileInfo(f).Length; } catch { }
                }
            if (files == 0) { MessageBox.Show(this, T.Get("shaders.empty"), "GT5"); return; }
            if (MessageBox.Show(this, string.Format(T.Get("shaders.ask"), files, bytes / 1048576.0), "GT5",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) return;
            int left = 0;
            foreach (var d in dirs) { try { Directory.Delete(d, true); } catch { left++; } }
            MessageBox.Show(this, T.Get(left == 0 ? "shaders.done" : "shaders.partly"), "GT5");
        }

        // -- version and updates --
        void RefreshVersion()
        {
            string v = P.InstalledVersion();
            if (v.StartsWith("development build")) v = T.Get("devbuild") + " " + v.Substring("development build".Length).Trim();
            if (v.StartsWith("test-build-")) v = T.Get("devtest") + " " + TestNumber(v);
            // No version recorded (a copy not made by the installer): nothing, rather than a question mark.
            versionLabel.Text = v == "" ? "" : T.Get("version") + ": " + v;
            if (installedLabel != null) installedLabel.Text = v == "" ? "" : T.Get("upd.installed") + ":  " + v;
        }

        static int[] ParseVersion(string s)
        {
            var m = Regex.Match(s ?? "", "v?(\\d+)\\.(\\d+)\\.(\\d+)");
            if (!m.Success) return null;
            return new[] { int.Parse(m.Groups[1].Value), int.Parse(m.Groups[2].Value), int.Parse(m.Groups[3].Value) };
        }
        static bool Newer(string a, string b)   // a newer than b
        {
            var x = ParseVersion(a); var y = ParseVersion(b);
            if (x == null) return false; if (y == null) return true;
            for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
            return false;
        }

        // Release notes are Markdown: show them as plain text.
        static string PlainText(string md)
        {
            string s = (md ?? "").Replace("\r\n", "\n");
            // The release's footer (how to update by hand, from ship.ps1) is for the GitHub page: the launcher has its button.
            int foot = s.IndexOf("\n---\n**Updating:**", StringComparison.Ordinal);
            if (foot >= 0) s = s.Substring(0, foot);
            s = Regex.Replace(s, "\\[([^\\]]+)\\]\\([^)]+\\)", "$1");          // [text](link) -> text
            s = Regex.Replace(s, "(?m)^#{1,6}\\s*", "");                        // headings
            s = s.Replace("**", "").Replace("`", "");
            s = Regex.Replace(s, "(?m)^- ", "• ");
            s = Regex.Replace(s, "\n{3,}", "\n\n");
            return s.Trim().Replace("\n", "\r\n");
        }

        void CheckForUpdates(bool showPage)
        {
            if (latestLabel != null) latestLabel.Text = T.Get("upd.latest") + ":  " + T.Get("upd.checking");
            var th = new Thread(delegate ()
            {
                string tag = "", body = "", date = "", err = "";
                string ttag = "", tbody = "", tdate = "";   // the newest test build (a pre-release), if any
                try
                {
                    ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;   // TLS 1.2
                    using (var wc = new WebClient())
                    {
                        wc.Headers[HttpRequestHeader.UserAgent] = "GT5-Launcher";
                        wc.Encoding = Encoding.UTF8;
                        // Newest first: the first release that isn't a pre-release, and the first pre-release (a test build).
                        // GT5_LAUNCHER_RELEASES_FILE (tests): the list from a file instead of GitHub.
                        string fake = Environment.GetEnvironmentVariable("GT5_LAUNCHER_RELEASES_FILE");
                        string json = !string.IsNullOrEmpty(fake) && File.Exists(fake) ? File.ReadAllText(fake, Encoding.UTF8)
                                    : wc.DownloadString("https://api.github.com/repos/MormonFTP-hub/gt5-recomp/releases?per_page=12");
                        var list = new JavaScriptSerializer().Deserialize<List<Dictionary<string, object>>>(json);
                        foreach (var d in list)
                        {
                            object o;
                            if (d.TryGetValue("draft", out o) && o is bool && (bool)o) continue;
                            bool pre = d.TryGetValue("prerelease", out o) && o is bool && (bool)o;
                            string tg = d.TryGetValue("tag_name", out o) && o != null ? o.ToString() : "";
                            string bd = d.TryGetValue("body", out o) && o != null ? o.ToString() : "";
                            string dt = d.TryGetValue("published_at", out o) && o != null ? o.ToString() : "";
                            if (pre) { if (ttag == "" && tg.StartsWith("test-build-")) { ttag = tg; tbody = bd; tdate = dt; } }
                            else if (tag == "") { tag = tg; body = bd; date = dt; }
                        }
                    }
                }
                catch (Exception e) { err = e.Message; }
                try
                {
                    BeginInvoke((MethodInvoker)delegate
                    {
                        latestTag = tag;
                        string inst = P.InstalledVersion();
                        if (err != "")
                        {
                            // The reason (a .NET message, English) goes nowhere a player reads: a few plain words.
                            latestLabel.Text = T.Get("upd.latest") + ":  " + T.Get("upd.failed");
                            return;
                        }
                        DateTime when, twhen;
                        bool hasWhen = DateTime.TryParse(date, CultureInfo.InvariantCulture, DateTimeStyles.AdjustToUniversal, out when);
                        bool hasT = DateTime.TryParse(tdate, CultureInfo.InvariantCulture, DateTimeStyles.AdjustToUniversal, out twhen) && ttag != "";
                        string d2 = hasWhen ? when.ToString("d MMM yyyy", CultureInfo.InvariantCulture) : "";
                        // A test build counts while it came out after the newest release (each one is made from that release).
                        testTag = ttag; testBody = tbody; relBody = body;
                        testNewer = hasT && (!hasWhen || twhen > when);
                        testDate = hasT ? twhen.ToString("d MMM", CultureInfo.InvariantCulture) : "";
                        bool test = OnTestBuild();
                        // On a test build, a release is newer when it came out after the newest test build.
                        bool newer = test ? hasWhen && (!hasT || when > twhen) : Newer(tag, inst);
                        latestLabel.Text = T.Get("upd.latest") + ":  " + tag + (d2 != "" ? "  (" + d2 + ")" : "") + "   " + (newer || test ? "" : T.Get("upd.uptodate"));
                        updateBadge.Text = string.Format(T.Get("upd.available"), tag);
                        updateBadge.Visible = newer;
                        SetUpdateButton(newer);
                        SetTestButton();
                        // The notes of what the next press of the lit button gets: a test build on offer (or the one
                        // installed) shows its notes first; the other notes are one click away.
                        ShowNotes(testBody != "" && !newer && (testNewer || test));
                        PlaceHeaderRight((Panel)updateBadge.Parent);
                        if (showPage) ShowPage("nav.updates");
                    });
                }
                catch { }
            });
            th.IsBackground = true; th.Start();
        }

        bool GameRunning()
        {
            try
            {
                foreach (var pr in Process.GetProcessesByName("gt5"))
                {
                    try { if (string.Equals(pr.MainModule.FileName, P.Exe, StringComparison.OrdinalIgnoreCase)) return true; } catch { }
                }
            }
            catch { }
            return false;
        }

        // build\SDL2.dll next to gt5.exe: the exe has the Vulkan renderer (GT5's CMakeLists copies it in when it
        // does and removes it when it doesn't).
        bool VulkanBuilt() { return File.Exists(Path.Combine(Path.GetDirectoryName(P.Exe), "SDL2.dll")); }

        // -- helpers: scripts run hidden, shown in the task strip --

        // One helper at a time; no Play while it runs (it may be rebuilding gt5.exe or putting files next to it).
        void StartJob(HelperJob j)
        {
            var inner = j.Ended;
            j.Ended = delegate (bool ok)
            {
                running = false;
                RefreshPlayButton();
                if (inner != null) inner(ok);
                if (playRefresh != null) playRefresh();   // joining the game's data may have made Play possible
                if (page == "nav.mods" && ModsSignature() != modsSig) RebuildModsPage();
            };
            running = true;
            playButton.Enabled = false;
            status.Text = T.Get(j.TitleKey) + "...";
            strip.Run(j);
            RefreshAddons();
        }

        // The window closes while a helper runs: ask in the strip first (it would go on with no window at all);
        // when Windows closes it, the helper is ended with it.
        protected override void OnFormClosing(FormClosingEventArgs e)
        {
            if (strip.Busy && !closeNow)
            {
                if (e.CloseReason == CloseReason.UserClosing)
                {
                    e.Cancel = true;
                    strip.AskClose(delegate { closeNow = true; BeginInvoke((MethodInvoker)delegate { Close(); }); });
                    return;
                }
                strip.Kill();
            }
            SavePlacement();
            base.OnFormClosing(e);
        }

        // The add-ons on the Display page. A new one (AMD FSR 3 frame generation with add_fsr.ps1; DLSS Frame
        // Generation: add_dlss.ps1 again plus its one more file) is one more entry here, a Choice's Needs if a list
        // has choices that need it, and its texts in T.
        List<Addon> Addons()
        {
            string scripts = Path.Combine(P.Gt5, "scripts"), build = Path.GetDirectoryName(P.Exe);
            var list = new List<Addon>();
            // NVIDIA DLSS: add_dlss.ps1 fetches NVIDIA's SDK at a fixed release and builds the small plug-in. The row's
            // own line says that adding it accepts NVIDIA's licence, with the link, so Add is the acceptance: the
            // script runs with -Accept and asks nothing. GT5_DLSS_SDK=<folder> passes -SdkDir: a copy of the same SDK
            // release already on this PC, used instead of fetching.
            string dlssScript = Path.Combine(scripts, "add_dlss.ps1");
            var dlssArgs = new List<string> { "-Accept", "-NoPause" };
            string sdk = Environment.GetEnvironmentVariable("GT5_DLSS_SDK");
            if (!string.IsNullOrEmpty(sdk) && Directory.Exists(sdk)) { dlssArgs.Add("-SdkDir"); dlssArgs.Add(sdk); }
            // Only on a PC with an NVIDIA RTX card: DLSS runs on no other, so elsewhere it isn't offered at all.
            if (Gpu.Rtx) list.Add(new Addon
            {
                Id = "dlss", ForKey = "LD_AA", NameKey = "dlss.name", NoteKey = "dlss.note", NoteAddedKey = "dlss.note.added", Link = DlssLicence(dlssScript),
                Script = dlssScript, AddArgs = dlssArgs.ToArray(), RemoveArgs = new[] { "-Remove", "-NoPause" },
                Files = new[] { Path.Combine(build, "gt5_upscale_dlss.dll"), Path.Combine(build, "nvngx_dlss.dll") },
                AddTitleKey = "dlss.title.add", RemoveTitleKey = "dlss.title.remove", RemoveAskKey = "dlss.ask.remove", RemoveTextKey = "dlss.ask.remove.text",
                AddedKey = "dlss.added", NotAddedKey = "dlss.notadded", RemovedKey = "dlss.removed", NotRemovedKey = "dlss.notremoved",
                FirstKey = "dlss.first", Log = "add_dlss",
                WatchPath = Path.Combine(P.Gt5, "deps", "dlss", "DLSS", ".git"), CleanOnStop = Path.Combine(P.Gt5, "deps", "dlss"),
            });
            // AMD FSR (frame generation, and anti-aliasing with DirectX 12): add_fsr.ps1 fetches AMD's FidelityFX SDK at
            // a fixed release, checks its DLLs and builds the small plug-in. No licence to accept.
            list.Add(new Addon
            {
                Id = "fsr", ForKey = "LD_FG_METHOD", NameKey = "fsr.name", NoteKey = "fsr.note", NoteAddedKey = "fsr.note.added", Link = null,
                Script = Path.Combine(scripts, "add_fsr.ps1"), AddArgs = new[] { "-NoPause" }, RemoveArgs = new[] { "-Remove", "-NoPause" },
                Files = new[] { Path.Combine(build, "gt5_upscale_fsr.dll"), Path.Combine(build, "amd_fidelityfx_loader_dx12.dll"), Path.Combine(build, "amd_fidelityfx_framegeneration_dx12.dll"),
                                 Path.Combine(build, "amd_fidelityfx_upscaler_dx12.dll") },
                AddTitleKey = "fsr.title.add", RemoveTitleKey = "fsr.title.remove", RemoveAskKey = "fsr.ask.remove", RemoveTextKey = "fsr.ask.remove.text",
                AddedKey = "fsr.added", NotAddedKey = "fsr.notadded", RemovedKey = "fsr.removed", NotRemovedKey = "fsr.notremoved",
                FirstKey = "fsr.first", Log = "add_fsr",
                WatchPath = Path.Combine(P.Gt5, "deps", "fsr", "FidelityFX-SDK", ".git"), CleanOnStop = Path.Combine(P.Gt5, "deps", "fsr"),
            });
            return list;
        }

        // NVIDIA's licence for the DLSS release add_dlss.ps1 fetches. The tag is read from the script's own pin
        // ($Pin = @{ ... Tag = 'v310.9.16' ... }), so the link always names the release the script fetches; this
        // constant, the same tag, is only for a script that can't be read.
        const string DlssTag = "v310.9.16";
        static string DlssLicence(string script)
        {
            string tag = DlssTag;
            try
            {
                var m = Regex.Match(File.ReadAllText(script), @"\$Pin\s*=\s*@\{[^}]*?\bTag\s*=\s*'([^']+)'");
                if (m.Success) tag = m.Groups[1].Value;
            }
            catch { }
            return "https://github.com/NVIDIA/DLSS/blob/" + tag + "/LICENSE.txt";
        }

        // One add-on row: the name, Add (or a tick, "Added" and Remove), and the small line under it with its link.
        class AddonRow
        {
            public Addon A;
            public Label Name, Tick, Added;
            public FlatButton Add, Remove;
            public LinkLabel Note;
        }

        int AddAddonRow(Panel p, Addon a, int y)
        {
            int c0 = p.Controls.Count, y0 = y;
            y = AddAddonRowControls(p, a, y);
            if (a.ForKey != null) RowControls(a.ForKey, p, c0, y0, y);
            return y;
        }
        int AddAddonRowControls(Panel p, Addon a, int y)
        {
            var r = new AddonRow { A = a };
            r.Name = new Label { Text = T.Get(a.NameKey), AutoSize = true, Location = new Point(0, y + 6), ForeColor = Look.Text };
            p.Controls.Add(r.Name);
            r.Add = new FlatButton(T.Get("addon.add"), Look.Blue, Color.FromArgb(90, 160, 240)) { Location = new Point(250, y), Size = new Size(120, 30), Font = Look.F(10f, FontStyle.Bold) };
            r.Add.Click += delegate { AddonAdd(a); };
            r.Tick = new Label { Text = "✓", AutoSize = true, Location = new Point(250, y + 4), ForeColor = Look.Blue, Font = Look.F(11f, FontStyle.Bold) };
            r.Added = new Label { Text = T.Get("addon.added"), AutoSize = true, Location = new Point(250 + 20, y + 6), ForeColor = Look.Text, Font = Look.F(10f, FontStyle.Regular) };
            r.Remove = new FlatButton(T.Get("addon.remove"), Look.Panel, Look.NavHot) { Size = new Size(110, 28), Font = Look.F(9.5f, FontStyle.Regular) };
            r.Remove.Location = new Point(r.Added.Left + r.Added.PreferredWidth + 18, y + 1);
            r.Remove.Click += delegate { AddonRemove(a); };
            // Sized by hand: a LinkLabel's own AutoSize cut the Chinese line short of its last characters.
            r.Note = new LinkLabel
            {
                AutoSize = false, Size = new Size(450, 20), Location = new Point(250, y + 38), ForeColor = Look.Dim, Font = Look.F(8.75f, FontStyle.Regular),
                LinkColor = Look.Blue, ActiveLinkColor = Color.FromArgb(120, 190, 255), VisitedLinkColor = Look.Blue, LinkBehavior = LinkBehavior.HoverUnderline
            };
            r.Note.LinkClicked += delegate { OpenLink(a.Link); };
            p.Controls.Add(r.Add); p.Controls.Add(r.Tick); p.Controls.Add(r.Added); p.Controls.Add(r.Remove); p.Controls.Add(r.Note);
            addonRows[a.Id] = r;
            ShowAddonRow(r);
            // The same height before and after adding, so nothing below moves.
            int h = Math.Max(NoteHeight(a.NoteKey, r.Note.Font), NoteHeight(a.NoteAddedKey, r.Note.Font));
            return y + 38 + h + 20;
        }

        static string NoLink(string s) { return s.Replace("[[", "").Replace("]]", ""); }
        static int NoteHeight(string key, Font f)
        {
            return TextRenderer.MeasureText(NoLink(T.Get(key)), f, new Size(450, 2000), TextFormatFlags.WordBreak | TextFormatFlags.TextBoxControl).Height;
        }

        void SetNote(AddonRow r, string key)
        {
            string s = T.Get(key);
            int a0 = s.IndexOf("[["), a1 = s.IndexOf("]]");
            if (a0 >= 0 && a1 > a0 && r.A.Link != null)
            {
                r.Note.Text = NoLink(s);
                r.Note.LinkArea = new LinkArea(a0, a1 - a0 - 2);
            }
            else { r.Note.Text = NoLink(s); r.Note.LinkArea = new LinkArea(0, 0); }
            r.Note.Height = NoteHeight(key, r.Note.Font) + 16;   // a line to spare: its wrapping can differ from the measure
        }

        void OpenLink(string url)
        {
            if (string.IsNullOrEmpty(url)) return;
            try { Process.Start(new ProcessStartInfo(url) { UseShellExecute = true }); } catch (Exception e) { status.Text = e.Message; }
        }

        // The row as the files are now: Add; Adding...; a tick, Added and Remove; Removing...
        void ShowAddonRow(AddonRow r)
        {
            // Inside a row that is hidden now (Generator while frame generation is off): nothing of it shows.
            Row row;
            if (r.A.ForKey != null && rows.TryGetValue(r.A.ForKey, out row) && RowIdle(row.Key))
            {
                r.Add.Visible = r.Tick.Visible = r.Added.Visible = r.Remove.Visible = false;
                return;
            }
            bool have = r.A.Present(), mine = busyAddon == r.A.Id && strip.Busy, any = strip.Busy;
            bool adding = mine && !busyRemove, removing = mine && busyRemove;
            bool showAdd = adding || (!have && !removing);
            // Placed from the name on the left, which is shown with its row: a hidden control isn't moved when the
            // page scrolls, and Remove came back far below its row.
            int top = r.Name.Top - 6;
            r.Add.Location = new Point(250, top);
            r.Tick.Location = new Point(250, top + 4);
            r.Added.Location = new Point(270, top + 6);
            r.Remove.Location = new Point(270 + r.Added.PreferredWidth + 18, top + 1);
            r.Note.Location = new Point(250, top + 38);
            bool off = RowOff(r.A.ForKey);   // the renderer chosen does nothing with it yet
            r.Add.Visible = showAdd;
            r.Add.Text = T.Get(adding ? "addon.adding" : "addon.add");
            r.Add.Enabled = !any && !off;
            r.Add.BackColor = off ? Look.NavHot : Look.Blue;   // greyed with its row: not the blue of a button to press
            r.Tick.Visible = r.Added.Visible = r.Remove.Visible = !showAdd;
            r.Remove.Text = T.Get(removing ? "addon.removing" : "addon.remove");
            r.Remove.Enabled = !any && !off;
            SetNote(r, have && !adding ? r.A.NoteAddedKey : r.A.NoteKey);
        }

        // Every time the Display page is shown and after every helper: the rows from the files as they are, and a
        // choice whose add-on is gone (a DLSS mode after Remove) back to the list's first choice.
        void RefreshAddons()
        {
            // Vulkan saved as the renderer but not in gt5.exe (an older launcher's choice, or a build that left it
            // out): DirectX 12, which is what play.bat starts then anyway.
            if (S.Get("GT5_RENDERER") == "vulkan" && !VulkanBuilt()) { S.Set("GT5_RENDERER", ""); SaveQuiet(); }
            foreach (var cb in new List<ComboBox>(combos.Values))
            {
                var ch = cb.SelectedItem as Choice;
                if (ch != null && ch.Off && cb.Items.Count > 0) cb.SelectedIndex = 0;
                cb.Invalidate();
            }
            // The rows again: which add-on is there decides what Auto generates (and so the Multiplier row).
            RefreshControls();
        }

        // A greyed choice was picked: the status line says what to do, and the add-on's button is pointed at.
        void PointAt(Addon a)
        {
            status.Text = T.Get(a.FirstKey);
            AddonRow r;
            if (!addonRows.TryGetValue(a.Id, out r)) return;
            var b = r.Add.Visible ? r.Add : r.Remove;
            BeginInvoke((MethodInvoker)delegate
            {
                if (b.IsDisposed) return;
                Panel pg;
                if (pages.TryGetValue("nav.display", out pg)) pg.ScrollControlIntoView(b);
                if (Form.ActiveForm == this) b.Focus();   // never takes the focus from another program
                b.FlatAppearance.BorderSize = 2; b.FlatAppearance.BorderColor = Color.White;
                var t = new System.Windows.Forms.Timer { Interval = 1500 };
                t.Tick += delegate { t.Stop(); t.Dispose(); if (!b.IsDisposed) b.FlatAppearance.BorderSize = 0; };
                t.Start();
            });
        }

        // Add: the click is the go-ahead (and for DLSS the acceptance of NVIDIA's licence, as the row's line says).
        void AddonAdd(Addon a)
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (running || GameRunning()) { strip.Note(a.NameKey, "fail.game"); return; }
            if (!File.Exists(P.Exe)) { strip.Note(a.NameKey, "fail.notbuilt"); return; }
            if (!File.Exists(a.Script)) { strip.Note(a.NameKey, "fail.update"); return; }
            var j = new HelperJob { TitleKey = a.AddTitleKey, Script = a.Script, DoneFiles = a.Files, Log = a.Log, DoneKey = a.AddedKey,
                                    WatchPath = a.WatchPath, CleanOnStop = a.CleanOnStop };
            j.Args.AddRange(a.AddArgs);
            j.Ended = delegate (bool ok) { busyAddon = null; RefreshAddons(); status.Text = T.Get(ok ? a.AddedKey : a.NotAddedKey); };
            busyAddon = a.Id; busyRemove = false;
            StartJob(j);
        }

        // Remove: one question, then its script with RemoveArgs; it worked when its files are gone.
        void AddonRemove(Addon a)
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            strip.Ask(a.RemoveAskKey, a.RemoveTextKey, "addon.remove", "ask.keep", delegate
            {
                if (running || GameRunning()) { strip.Note(a.NameKey, "fail.game"); return; }
                if (!File.Exists(a.Script)) { strip.Note(a.NameKey, "fail.update"); return; }
                var j = new HelperJob { TitleKey = a.RemoveTitleKey, StartKey = "st.remove", Script = a.Script, DoneFiles = a.Files, DoneWhenGone = true,
                                        Log = a.Log + "-remove", DoneKey = a.RemovedKey };
                j.Args.AddRange(a.RemoveArgs);
                j.Ended = delegate (bool ok) { busyAddon = null; RefreshAddons(); status.Text = T.Get(ok ? a.RemovedKey : a.NotRemovedKey); };
                busyAddon = a.Id; busyRemove = true;
                StartJob(j);
            }, null);
        }

        string PkgScript() { return Path.Combine(P.Gt5, "scripts", "install_pkg.ps1"); }

        // install_pkg.ps1 does the work (the port's own unpacker: no other program, no window) and
        // update_exe.ps1; before, it ran in a console window of its own and waited for Enter at the end.
        void InstallPkg(string[] files)
        {
            var j = new HelperJob { TitleKey = "pkg.title", Script = PkgScript(), Log = "install_pkg", DoneKey = "pkg.done", AutoHide = false };
            j.Args.AddRange(files);
            j.Env["GT5_PKG_NOPAUSE"] = "1";
            // A game update brings a new executable: the game has to be converted and built for it. That used to be
            // a line telling the player to run setup.bat; the launcher now does it itself, right after.
            bool needsBuild = false;
            j.Explain = delegate (string l, bool worked)
            {
                if (worked)
                {
                    if (l.StartsWith("Next: run setup"))
                    {
                        needsBuild = SetupScript() != null;
                        return needsBuild ? "pkg.next" : "pkg.next.manual";
                    }
                    if (l.StartsWith("DLC: the vouchers")) return "pkg.dlc";
                    return null;
                }
                if (l.Contains("This install is missing a part")) return "pkg.nounpack";
                if (l.StartsWith("Updates install only in order")) return "pkg.order";
                if (l.Contains("None of those is a PS3 package") || l.Contains("No .pkg files")) return "pkg.notpkg";
                if (l.StartsWith("Not installed:")) return "pkg.some";
                return null;
            };
            j.Ended = delegate (bool ok)
            {
                status.Text = T.Get(ok ? "pkg.done" : "pkg.notdone");
                if (ok && needsBuild) BuildForUpdate(0);
            };
            StartJob(j);
        }

        // game_version.ps1 -To <version>: downloads Sony's updates (checked against gt5_updates.txt), installs them
        // through install_pkg.ps1, or puts the disc's version back; the game is then built for it, as after an update.
        string VersionScript() { return Path.Combine(P.Gt5, "scripts", "game_version.ps1"); }
        void RunVersion(string ver) { RunVersion(ver, null); }
        // then: run after the change instead of the build, with (it worked, the game still needs building).
        void RunVersion(string ver, Action<bool, bool> then)
        {
            var j = new HelperJob { TitleKey = "ver.title", Script = VersionScript(), Log = "game_version", DoneKey = "ver.done", AutoHide = false };
            j.Args.Add("-To"); j.Args.Add(ver);
            j.Env["GT5_PKG_NOPAUSE"] = "1";
            bool needsBuild = false;
            j.Explain = delegate (string l, bool worked)
            {
                if (worked)
                {
                    if (l.StartsWith("Next: run setup"))
                    {
                        needsBuild = SetupScript() != null;
                        return needsBuild ? "pkg.next" : "pkg.next.manual";
                    }
                    return null;
                }
                if (l.StartsWith("A game mod is installed")) return "ver.modon";
                if (l.StartsWith("Not enough free space")) return "ver.space";
                if (l.StartsWith("Downloading update") || l.Contains("didn't come down as Sony lists it")) return "ver.net";
                if (l.Contains("This install is missing a part")) return "pkg.nounpack";
                if (l.StartsWith("The game isn't at") || l.StartsWith("The update's executable")) return "ver.notdone";
                return null;
            };
            j.Ended = delegate (bool ok)
            {
                status.Text = T.Get(ok ? "ver.done" : "ver.notdone");
                if (then != null) { then(ok, ok && needsBuild); return; }
                if (ok && needsBuild) BuildForUpdate(0);
            };
            StartJob(j);
        }

        // Runs a once the strip is free (it is still showing the last job's end for a moment).
        void WhenFree(int tries, Action a)
        {
            if (strip.Busy || running)
            {
                if (tries >= 40) return;
                var t = new System.Windows.Forms.Timer { Interval = 300 };
                t.Tick += delegate { t.Stop(); t.Dispose(); if (!IsDisposed) WhenFree(tries + 1, a); };
                t.Start();
                return;
            }
            a();
        }

        // The GT5 Master Mod in one go: the game to 2.11 when it isn't there (game_version.ps1), then master_mod.ps1 -Get
        // (the newest zip for the game's ID from the mod's own site, installed by install_mod.ps1), then the build for 2.11.
        // Help > GT5 Master Mod and the Mods page: the Master Mod's window, then what was picked in it.
        void OpenMasterMod()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("help.mm", "fail.game"); return; }
            if (!File.Exists(MasterScript()) || !File.Exists(ModScript())) { strip.Note("help.mm", "fail.update"); return; }
            string choice; bool toVer;
            Cursor = Cursors.WaitCursor;
            using (var f = new MasterModForm(MasterScript(), P.Gt5))
            {
                Cursor = Cursors.Default;
                f.ShowDialog(this);
                choice = f.Choice; toVer = f.NeedsVersion;
            }
            if (choice == null) return;
            if (GameRunning() || running) { strip.Note("help.mm", "fail.game"); return; }
            if (choice == "get") { RunMasterMod(toVer); return; }
            if (choice == "remove")
            {
                strip.Ask("mod.ask.remove", "mod.ask.remove.text", "addon.remove", "ask.keep", delegate
                {
                    if (GameRunning() || running) { strip.Note("help.mm", "fail.game"); return; }
                    RunMod(null);
                }, null);
                return;
            }
            var zd = new OpenFileDialog();
            zd.Filter = "Game mod (*.zip)|*.zip"; zd.Title = T.Get("help.mod");
            if (zd.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(zd.FileName)) return;
            RunMod(zd.FileName);
        }

        // Help > Install a game mod and the Mods page: a mod for the game's files from a zip, or the installed one removed.
        void OpenGameFileMod()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("help.mod", "fail.game"); return; }
            if (!File.Exists(ModScript())) { strip.Note("help.mod", "fail.update"); return; }
            if (ModInstalled())
            {
                strip.Ask("mod.ask.remove", "mod.ask.remove.text", "addon.remove", "ask.keep", delegate
                {
                    if (GameRunning() || running) { strip.Note("help.mod", "fail.game"); return; }
                    RunMod(null);
                }, null);
                return;
            }
            var dlg = new OpenFileDialog();
            dlg.Filter = "Game mod (*.zip)|*.zip"; dlg.Title = T.Get("help.mod");
            if (dlg.ShowDialog(this) != DialogResult.OK || string.IsNullOrEmpty(dlg.FileName)) return;
            RunMod(dlg.FileName);
        }

        string MasterScript() { return Path.Combine(P.Gt5, "scripts", "master_mod.ps1"); }
        void RunMasterMod(bool toVersion)
        {
            if (toVersion)
            {
                RunVersion("02.11", delegate (bool ok, bool build)
                {
                    if (ok) WhenFree(0, delegate { RunMasterGet(build); });
                    else if (build) BuildForUpdate(0);
                });
                return;
            }
            RunMasterGet(false);
        }
        void RunMasterGet(bool buildAfter)
        {
            var j = new HelperJob { TitleKey = "mm.title", Script = MasterScript(), Log = "master_mod", DoneKey = "mm.done", AutoHide = false };
            j.Args.Add("-Get");
            j.Explain = delegate (string l, bool worked)
            {
                if (worked) return null;
                if (l.StartsWith("The game isn't at update 2.11")) return "mm.not211";
                if (l.Contains("couldn't be reached") || l.StartsWith("Downloading the Master Mod didn't work") || l.StartsWith("The download isn't a zip")) return "mm.net";
                if (l.StartsWith("Not enough free space")) return "ver.space";
                if (l.StartsWith("This mod doesn't fit")) return "mod.nofit";
                return null;
            };
            j.Ended = delegate (bool ok)
            {
                status.Text = T.Get(ok ? "mm.done" : "mm.notdone");
                // The version changed for the mod: the game is built for it either way.
                if (buildAfter) WhenFree(0, delegate { BuildForUpdate(0); });
            };
            StartJob(j);
        }

        // setup.ps1 does whatever is still to do: for a new game executable, convert it and build the game.
        string SetupScript()
        {
            try
            {
                string s = P.Root == null ? null : Path.Combine(P.Root, "setup.ps1");
                return s != null && File.Exists(s) ? s : null;
            }
            catch { return null; }
        }
        void BuildForUpdate(int tries)
        {
            string s = SetupScript();
            if (s == null) return;
            if (strip.Busy || running)
            {
                // the strip is still showing the package job's end: try again shortly (a few seconds at most)
                if (tries >= 20) { status.Text = T.Get("pkg.build.notdone"); return; }
                var t = new System.Windows.Forms.Timer { Interval = 300 };
                t.Tick += delegate { t.Stop(); t.Dispose(); if (!IsDisposed) BuildForUpdate(tries + 1); };
                t.Start();
                return;
            }
            if (GameRunning()) { status.Text = T.Get("pkg.build.notdone"); return; }
            var j = new HelperJob { TitleKey = "pkg.build.title", Script = s, Log = "setup", DoneKey = "pkg.build.done", AutoHide = false };
            j.Ended = delegate (bool ok) { status.Text = T.Get(ok ? "pkg.build.done" : "pkg.build.notdone"); };
            StartJob(j);
        }

        // A game mod that is a zip of PDIPFS files (the GT5 Master Mod): install_mod.ps1 copies them over the game's
        // update data in GT5\hdd0 after checking that the zip fits the game, keeps what it replaces, and lists what
        // it did in USRDIR\mod_installed.txt; that list is how the launcher knows a mod is installed. Help > GT5 Master Mod
        // (MasterModForm) has the buttons: the Master Mod itself, a zip of one's own, and removing it.
        string ModScript() { return Path.Combine(P.Gt5, "scripts", "install_mod.ps1"); }
        bool ModInstalled()
        {
            try
            {
                string games = Path.Combine(P.Gt5, "hdd0", "game");
                if (!Directory.Exists(games)) return false;
                foreach (string g in Directory.GetDirectories(games))
                    if (File.Exists(Path.Combine(g, "USRDIR", "mod_installed.txt"))) return true;
            }
            catch { }
            return false;
        }
        // zip == null: remove the installed mod.
        void RunMod(string zip)
        {
            bool remove = zip == null;
            var j = new HelperJob { TitleKey = remove ? "mod.rtitle" : "mod.title", StartKey = remove ? "st.remove" : "st.start", Script = ModScript(),
                                    Log = remove ? "install_mod-remove" : "install_mod", DoneKey = remove ? "mod.removed" : "mod.done", AutoHide = false };
            if (remove) j.Args.Add("-Remove"); else j.Args.Add(zip);
            j.Explain = delegate (string l, bool worked)
            {
                if (worked) return null;
                if (l.StartsWith("This mod doesn't fit")) return "mod.nofit";
                if (l.StartsWith("This install has no game update data")) return "mod.noupdate";
                if (l.Contains("isn't a mod this can install") || l.Contains("isn't a zip that can be read")) return "mod.notmod";
                return null;
            };
            j.Ended = delegate (bool ok)
            {
                status.Text = T.Get(remove ? (ok ? "mod.removed" : "mod.notremoved") : (ok ? "mod.done" : "mod.notdone"));
            };
            StartJob(j);
        }

        void RunUpdate() { RunUpdate(null); }
        // extra: an update.ps1 option for the update window ("-Test" for the test build), or null for the release.
        void RunUpdate(string extra)
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (GameRunning() || running) { strip.Note("upd.now", "upd.running"); return; }
            if (!File.Exists(P.Update) || !Directory.Exists(Path.Combine(P.Root, ".git"))) { strip.Note("upd.now", "upd.nogit"); return; }
            // The update window: a copy of this exe, since the launcher closes so the build can replace it. A copy
            // still open from an earlier update can't be written over: then a copy under another name (this used to
            // fall back to update.ps1 in a console window). The copy goes in the install's own .gt5\updater folder:
            // a program that copies itself into the Temp folder and starts the copy is what Microsoft Defender's
            // automatic checks take for a trojan (#103, the copy used to be %TEMP%\GT5Updater.exe).
            Exception err = null;
            string udir = Path.Combine(P.Root, ".gt5", "updater");
            try { Directory.CreateDirectory(udir); } catch (Exception e) { err = e; }
            for (int i = 0; i < 6 && Directory.Exists(udir); i++)
            {
                string copy = Path.Combine(udir, i == 0 ? "GT5Updater.exe" : "GT5Updater-" + i + ".exe");
                try
                {
                    File.Copy(Application.ExecutablePath, copy, true);
                    var w = new ProcessStartInfo(copy, string.Format("--update-window \"{0}\" \"{1}\"{2}", P.Root, Application.ExecutablePath,
                                                                     string.IsNullOrEmpty(extra) ? "" : " " + extra));
                    w.WorkingDirectory = P.Root; w.UseShellExecute = false;
                    Process.Start(w);
                    Close();
                    return;
                }
                catch (Exception e) { err = e; }
            }
            MessageBox.Show(this, err != null ? err.Message : "GT5Updater.exe", "GT5");
        }

        // -- play --
        public void PlayNow() { Play(); }
        // gt5.exe --prepare-shaders before the game (rsx_shader_prep.inc). DirectX 12 only: the Vulkan renderer has its
        // own made-ahead pipeline list. Only when its stamp says something changed (PrepareWanted); its words go to
        // GT5\logs\prepare.log.
        Process prep;
        bool prepDone;
        // PLAY NOW while it works: stopped (cmd and gt5.exe), which is safe: each shader is saved when it is made, and
        // the next run carries on.
        void StopPrepare()
        {
            var pr = prep;
            prep = null; prepDone = true;
            playButton.Text = T.Get("play");
            if (pr == null) return;
            try
            {
                if (!pr.HasExited)
                {
                    var k = new ProcessStartInfo("taskkill.exe", "/T /F /PID " + pr.Id) { CreateNoWindow = true, UseShellExecute = false };
                    Process.Start(k).WaitForExit(5000);
                    pr.WaitForExit(5000);
                }
            }
            catch { }
        }
        // Only when something changed since the step last ran: its stamp (GT5\scratch\rsx_shader_cache_v2\prepared.txt,
        // second line, written by gt5.exe --prepare-shaders) names gt5.exe, settings.bat and the shipped shader list by
        // size and time. The same now: nothing to start. No file (a cleared cache, or the game found a new graphics
        // driver and removed it): the step runs.
        bool PrepareWanted()
        {
            try
            {
                string stamp = Path.Combine(P.Gt5, "scratch", "rsx_shader_cache_v2", "prepared.txt");
                if (!File.Exists(stamp)) return true;
                string[] lines = File.ReadAllLines(stamp);
                if (lines.Length < 2) return true;
                var exe = new FileInfo(P.Exe);
                var set = new FileInfo(P.Settings);
                var ship = new FileInfo(Path.Combine(P.Gt5, "shaders", "known_d3d12.lst"));
                string now = string.Format(CultureInfo.InvariantCulture, "launcher {0} {1} {2} {3} {4}",
                    exe.Exists ? (uint)(exe.Length & 0xFFFFFFFF) : 0u, exe.Exists ? exe.LastWriteTimeUtc.ToFileTimeUtc() : 0L,
                    set.Exists ? set.LastWriteTimeUtc.ToFileTimeUtc() : 0L,
                    ship.Exists ? (uint)(ship.Length & 0xFFFFFFFF) : 0u, ship.Exists ? ship.LastWriteTimeUtc.ToFileTimeUtc() : 0L);
                return lines[1].Trim() != now;
            }
            catch { return true; }
        }
        bool PrepareFirst()
        {
            if (prepDone || VulkanChosen() || !File.Exists(P.Exe)) return false;
            if (!PrepareWanted()) return false;
            Process me = Process.GetCurrentProcess();
            IntPtr wasAff = IntPtr.Zero;
            long good = GoodProcessors();
            if (good != 0) { try { wasAff = me.ProcessorAffinity; me.ProcessorAffinity = new IntPtr(good); } catch { wasAff = IntPtr.Zero; } }
            try
            {
                Directory.CreateDirectory(P.Logs);
                var psi = new ProcessStartInfo("cmd.exe", "/c \"\"" + P.Exe + "\" --prepare-shaders 2>\"" + Path.Combine(P.Logs, "prepare.log") + "\"\"");
                psi.WorkingDirectory = P.Gt5; psi.UseShellExecute = false; psi.CreateNoWindow = true;
                psi.WindowStyle = ProcessWindowStyle.Hidden;
                psi.RedirectStandardOutput = true; psi.StandardOutputEncoding = Encoding.UTF8;
                var pr = new Process { StartInfo = psi, EnableRaisingEvents = true };
                pr.OutputDataReceived += delegate (object s, DataReceivedEventArgs e)
                {
                    if (e.Data == null) return;
                    Match m = UpdateForm.ShaderLine.Match(e.Data.Trim());
                    if (!m.Success) return;
                    long n = long.Parse(m.Groups[1].Value, CultureInfo.InvariantCulture);
                    long of = long.Parse(m.Groups[2].Value, CultureInfo.InvariantCulture);
                    if (of <= 0) return;   // nothing to make: no words at all
                    try
                    {
                        BeginInvoke((MethodInvoker)delegate
                        {
                            if (prep != pr) return;
                            status.Text = string.Format(T.Get("prep.status"), n, of);
                            playButton.Text = T.Get("prep.now");
                        });
                    }
                    catch { }
                };
                pr.Exited += delegate
                {
                    try
                    {
                        BeginInvoke((MethodInvoker)delegate
                        {
                            if (prep != pr) return;   // stopped by PLAY NOW: the game is already on its way
                            prep = null; prepDone = true;
                            playButton.Text = T.Get("play");
                            status.Text = "";
                            Play();
                        });
                    }
                    catch { }
                };
                pr.Start();
                prep = pr;
                try { pr.PriorityClass = ProcessPriorityClass.BelowNormal; } catch { }
                pr.BeginOutputReadLine();
            }
            catch { prep = null; prepDone = true; return false; }   // it couldn't start: the game starts as before
            finally { if (wasAff != IntPtr.Zero) { try { me.ProcessorAffinity = wasAff; } catch { } } }
            return true;
        }

        void Play()
        {
            if (strip.Busy) { status.Text = T.Get("busy"); return; }
            if (prep != null) StopPrepare();   // PLAY NOW while the shaders are being prepared
            if (running || GameRunning()) { status.Text = T.Get("already"); return; }
            // Play is greyed while the game can't start, and the Play page says why (--play gets here anyway).
            if (!CanStart()) { status.Text = Warning(); ShowPage("nav.play"); return; }
            if (!File.Exists(P.Vol) && P.VolInPieces() && File.Exists(P.FixFiles))
            {
                // GT.VOL in pieces: asked in the strip, joined by fix_game_files.ps1 with no window (the bar follows the
                // joined file's size), then Play goes on by itself.
                long total = 0;
                try { foreach (var f in Directory.GetFiles(Path.GetDirectoryName(P.Vol), Path.GetFileName(P.Vol) + ".666*")) total += new FileInfo(f).Length; } catch { }
                strip.Ask("vol.ask", "vol.text", "vol.join", "ask.notnow", delegate
                {
                    var j = new HelperJob { TitleKey = "vol.title", StartKey = "st.join", Script = P.FixFiles, Log = "fix_game_files", DoneKey = "vol.done",
                                            DoneFiles = new[] { P.Vol }, WatchPath = P.Vol + ".joining", WatchTotal = total };
                    j.Ended = delegate (bool ok)
                    {
                        if (!ok) { status.Text = T.Get("vol.failed"); return; }
                        BeginInvoke((MethodInvoker)delegate { strip.HideIfDone(); Play(); });
                    };
                    StartJob(j);
                }, null);
                return;
            }
            // LAN play's address and id (PrepareLan), saved with the rest just below.
            PrepareLan();
            // Every change was written when it was made; this only catches one the file couldn't take then (it was open).
            SaveQuiet();
            // The shaders first (gt5.exe --prepare-shaders): after an update, everything this PC has drawn is made again
            // with the new version before the game starts. It ends at once when nothing changed; while it works, PLAY NOW
            // starts the game straight away (what isn't made yet is made when first drawn, as before).
            if (PrepareFirst()) return;
            // In an online party: the party's copy of play.bat (PartyBat), with this PC's party address.
            string bat = P.PlayBat;
            if (PartyIn())
            {
                if (PStr(partyStatus, "state") != "running") { status.Text = T.Get("party.starting"); return; }
                bat = PartyBat();
                if (bat == null) { status.Text = T.Get("party.nobat"); return; }
            }
            Process cmd;
            // Processors the install's check found calculating wrongly (pc-check.ps1, .gt5\pc-check.json) are left out
            // of the game as they were out of the build: the launcher's own processor set, inherited by play.bat and
            // gt5.exe, for the moment it starts them.
            Process me = Process.GetCurrentProcess();
            IntPtr wasAff = IntPtr.Zero;
            long good = GoodProcessors();
            if (good != 0) { try { wasAff = me.ProcessorAffinity; me.ProcessorAffinity = new IntPtr(good); } catch { wasAff = IntPtr.Zero; } }
            try
            {
                var psi = new ProcessStartInfo("cmd.exe", "/c \"\"" + bat + "\"\"");
                psi.WorkingDirectory = P.Gt5; psi.UseShellExecute = false; psi.CreateNoWindow = true;
                psi.WindowStyle = ProcessWindowStyle.Hidden;
                cmd = Process.Start(psi);
            }
            catch { status.Text = T.Get("nostart"); return; }
            finally { if (wasAff != IntPtr.Zero) { try { me.ProcessorAffinity = wasAff; } catch { } } }
            running = true;
            playButton.Text = T.Get("running"); playButton.Enabled = false;
            HideReportLine();   // a new run: the line was about the one before
            ProblemReport.Log(P, "play: the game is starting" + (VulkanChosen() ? " (Vulkan)" : ""));
            status.Text = T.Get("started");
            string mode = S.Get("GT5_LAUNCH_WINDOW");
            // The game places its own window (borderless at the desktop's size, a maximized window, or its last place)
            // when it makes it, on DirectX 12. The Vulkan window doesn't yet: there the launcher still sets the mode.
            bool place = VulkanChosen();
            // Ticked = "1"; unticked writes nothing (before, unticking did nothing: the test was for "0").
            bool hide = S.Get("GT5_LAUNCHER_HIDE") == "1";
            DateTime start = DateTime.Now;
            var th = new Thread(delegate ()
            {
                Process game = null;
                for (int i = 0; i < 300 && game == null && !cmd.HasExited; i++)
                {
                    Thread.Sleep(200);
                    foreach (var pr in Process.GetProcessesByName("gt5"))
                    {
                        try { if (string.Equals(pr.MainModule.FileName, P.Exe, StringComparison.OrdinalIgnoreCase)) { game = pr; break; } } catch { }
                    }
                }
                if (game != null)
                {
                    IntPtr hwnd = IntPtr.Zero;
                    for (int i = 0; i < 300 && !game.HasExited; i++)
                    {
                        game.Refresh(); hwnd = game.MainWindowHandle;
                        if (hwnd != IntPtr.Zero) break;
                        Thread.Sleep(200);
                    }
                    if (hwnd != IntPtr.Zero)
                    {
                        if (hide) try { BeginInvoke((MethodInvoker)delegate { WindowState = FormWindowState.Minimized; }); } catch { }
                        if (place) { Thread.Sleep(600); ApplyWindowMode(hwnd, mode); }
                    }
                    // While it runs, its log every 3 s: a freeze report ([HANG]: no picture for 8 s) puts the report line up
                    // at once, the launcher staying where it is (nothing comes over the game); the game drawing again takes
                    // the line away unless the player used it.
                    var hang = new HangWatch(Path.Combine(P.Logs, "play.err"));
                    try
                    {
                        while (!game.WaitForExit(3000))
                        {
                            int change = hang.Poll();
                            if (change != 0) try { BeginInvoke((MethodInvoker)delegate { FreezeChanged(change > 0); }); } catch { }
                        }
                    }
                    catch { }
                }
                // gt5.exe is play.bat's last command, so cmd's exit code is the game's.
                int code = int.MinValue;
                try { cmd.WaitForExit(); code = cmd.ExitCode; } catch { }
                // The game's own ends: 0 (the player quit), 20 (its graphics couldn't start), 21 (they stopped while it
                // ran) and 22 (it was built for a processor this PC's doesn't match, src/gt5_cpuguard.c): for 20, 21 and
                // 22 the game has already said so in a message of its own, so nothing more is said here.
                bool own = code == 0 || code == 20 || code == 21 || code == 22 || code == int.MinValue;
                // Any other end (a crash its own handler couldn't report, or a virus scanner stopping it) is usually in
                // Windows' own records: that goes where a report will carry it, not on the screen.
                string why = own ? null : WindowsSaysWhy(start);
                try
                {
                    var tail = "\r\n[launcher] the game ended with exit code " + (code == int.MinValue ? "?" : code.ToString(CultureInfo.InvariantCulture)) +
                               (why != null ? "; Windows says: " + why : "") + "\r\n";
                    if (!own) File.AppendAllText(Path.Combine(P.Logs, "play.err"), tail);
                }
                catch { }
                // How the run ended, from its exit code and its log (ProblemReport.Classify): a crash, a freeze or a start
                // that never showed a picture gets the report line.
                RunVerdict verdict = null;
                double secs = (DateTime.Now - start).TotalSeconds;
                try { verdict = ProblemReport.Classify(Path.Combine(P.Logs, "play.err"), code == int.MinValue ? (int?)null : code, secs); } catch { }
                ProblemReport.Log(P, "play: the game ended, exit code " + (code == int.MinValue ? "?" : ProblemReport.CodeText(code)) +
                                     string.Format(CultureInfo.InvariantCulture, " after {0:0} s", secs) +
                                     (verdict == null ? "" : ": " + ProblemReport.KindText(verdict) + (verdict.Picture ? "" : ", no picture shown")));
                try
                {
                    BeginInvoke((MethodInvoker)delegate
                    {
                        running = false;
                        prepDone = false;   /* the next Play looks at the shaders' stamp again (settings may change) */
                        playButton.Text = T.Get("play");
                        if (WindowState == FormWindowState.Minimized) WindowState = FormWindowState.Normal;
                        Activate();
                        status.Text = T.Get(own ? "stopped" : "crashed");
                        if (code == 22 && verdict != null && verdict.Cpu != 0) CpuNeedsBuild(verdict.Cpu, true);
                        if (verdict != null && verdict.Kind != RunEnd.Fine && !ProblemReport.Seen(P, verdict.Key)) ShowReportLine(verdict);
                        // The game's own menu (F1) may have changed settings: every list shows the file as it is now.
                        ReloadSettings();
                        RefreshPlayButton();
                    });
                }
                catch { }
            });
            th.IsBackground = true; th.Start();
        }

        // The processor set the install's check left (pc-check.ps1 writes .gt5\pc-check.json: this processor's name,
        // the count, and the ones that failed), as an affinity mask; 0 = all of them (no record, a record for another
        // processor, nothing failed, more than 64, or too few left).
        long GoodProcessors()
        {
            try
            {
                string f = Path.Combine(P.Root ?? P.Gt5, ".gt5", "pc-check.json");
                if (!File.Exists(f)) return 0;
                var d = new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(f));
                object o;
                int n = Environment.ProcessorCount;
                if (n > 64 || !d.TryGetValue("logical", out o) || Convert.ToInt32(o, CultureInfo.InvariantCulture) != n) return 0;
                string cpu = "";
                try
                {
                    using (var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0"))
                        if (k != null) cpu = Convert.ToString(k.GetValue("ProcessorNameString")).Trim();
                }
                catch { }
                if (d.TryGetValue("processor", out o) && o != null && cpu != "" && !string.Equals(Convert.ToString(o).Trim(), cpu, StringComparison.OrdinalIgnoreCase)) return 0;
                if (!d.TryGetValue("bad", out o) || o == null) return 0;
                var bad = new List<int>();
                var arr = o as System.Collections.IEnumerable;
                if (arr != null && !(o is string)) foreach (var x in arr) bad.Add(Convert.ToInt32(x, CultureInfo.InvariantCulture));
                else bad.Add(Convert.ToInt32(o, CultureInfo.InvariantCulture));   // ConvertTo-Json writes a list of one as a number
                long mask = 0; int left = 0;
                for (int i = 0; i < n; i++) if (!bad.Contains(i)) { mask |= 1L << i; left++; }
                return bad.Count == 0 || left < 2 ? 0 : mask;
            }
            catch { return 0; }
        }

        // Why Windows ended the game, when it recorded it while the game ran: an Application Error for
        // gt5.exe (the exception and the module it was in) or Microsoft Defender acting on a GT5 file.
        // Null when there's nothing, or the logs can't be read.
        static string WindowsSaysWhy(DateTime since)
        {
            var found = new List<string>();
            long ms = (long)(DateTime.Now - since).TotalMilliseconds + 15000;
            try
            {
                var q = new EventLogQuery("Application", PathType.LogName,
                    "*[System[Provider[@Name='Application Error'] and EventID=1000 and TimeCreated[timediff(@SystemTime) <= " + ms + "]]]");
                using (var r = new EventLogReader(q))
                    for (EventRecord e = r.ReadEvent(); e != null; e = r.ReadEvent())
                        using (e)
                        {
                            var p = e.Properties;
                            if (p.Count < 8 || !string.Equals(Convert.ToString(p[0].Value), "gt5.exe", StringComparison.OrdinalIgnoreCase)) continue;
                            string s = string.Format("gt5.exe crashed with exception 0x{0} in {1} at offset {2}",
                                Convert.ToString(p[6].Value), Convert.ToString(p[3].Value), Convert.ToString(p[7].Value));
                            if (!found.Contains(s)) found.Add(s);
                        }
            }
            catch { }
            try
            {
                var q = new EventLogQuery("Microsoft-Windows-Windows Defender/Operational", PathType.LogName,
                    "*[System[(EventID=1116 or EventID=1117) and TimeCreated[timediff(@SystemTime) <= " + ms + "]]]");
                using (var r = new EventLogReader(q))
                    for (EventRecord e = r.ReadEvent(); e != null; e = r.ReadEvent())
                        using (e)
                        {
                            string d = null;
                            try { d = e.FormatDescription(); } catch { }
                            if (d == null || d.IndexOf("gt5", StringComparison.OrdinalIgnoreCase) < 0) continue;
                            string s = "Microsoft Defender " + (e.Id == 1117 ? "acted on" : "flagged") + " a GT5 file (Windows Security, Protection history)";
                            if (!found.Contains(s)) found.Add(s);
                        }
            }
            catch { }
            return found.Count == 0 ? null : string.Join("; ", found.ToArray());
        }

        // -- the report line: after a crash or a freeze, one sentence at the bottom with "Save a report", "Open the report
        // page" and a small x; nothing red, nothing over the game. A run's line goes for good once one of them is used.
        void BuildReportLine(Panel bottom)
        {
            repSave = ReportButton(T.Get("rep.save")); repPage = ReportButton(T.Get("rep.page")); repHide = ReportButton("×");
            repHide.Width = 30; repHide.AccessibleName = T.Get("rep.hide");
            repSave.Click += delegate { SaveReport(); };
            repPage.Click += delegate { OpenReportPage(); };
            repHide.Click += delegate { DismissReport(); };
            foreach (var b in new[] { repSave, repPage, repHide }) { b.Visible = false; bottom.Controls.Add(b); b.BringToFront(); }
            // Another message in the line (busy, an add-on's result, the next run): the buttons go with the sentence.
            status.TextChanged += delegate { if (repRun != null && status.Text != repText) HideReportLine(); };
            bottom.Resize += delegate { PlaceReport(); };
            if (repRun != null) { var r = repRun; repRun = null; ShowReportLine(r); }   // built again (the language changed)
        }

        static FlatButton ReportButton(string text)
        {
            var b = new FlatButton(text, Look.NavHot, Look.Line) { Font = Look.F(9.5f, FontStyle.Regular), Height = 30 };
            b.Width = TextRenderer.MeasureText(text, b.Font).Width + 26;
            return b;
        }

        void ShowReportLine(RunVerdict v)
        {
            if (status == null || status.IsDisposed || repSave == null) return;
            if (repRun == null) repBefore = status.Text;
            repRun = v;
            repText = T.Get(v.Kind == RunEnd.Freeze ? "rep.freeze" : v.Kind == RunEnd.NoStart ? "rep.nostart" : "crashed");
            status.Text = repText;
            repSaved = false;
            repSave.Visible = repPage.Visible = repHide.Visible = true;
            repSave.Enabled = true;
            PlaceReport();
        }

        void HideReportLine()
        {
            repRun = null;
            foreach (var b in new[] { repSave, repPage, repHide }) if (b != null && !b.IsDisposed) b.Visible = false;
            if (status != null && !status.IsDisposed && playButton != null) status.Width = Math.Max(100, playButton.Left - 48);
        }

        // The buttons right after the sentence, the line's label no wider than its words (nothing under the buttons).
        void PlaceReport()
        {
            if (repRun == null || status == null || status.IsDisposed) return;
            status.Width = TextRenderer.MeasureText(status.Text, status.Font).Width + 8;
            int x = status.Left + status.Width + 6;
            int y = status.Top + (status.Height - repSave.Height) / 2;
            // (Not b.Visible: that says false for every control of a window not shown yet.)
            foreach (var b in repSaved ? new[] { repPage, repHide } : new[] { repSave, repPage, repHide })
            {
                b.Location = new Point(x, y); x += b.Width + 8;
            }
        }

        void SetReportText(string key) { repText = T.Get(key); status.Text = repText; PlaceReport(); }

        // One ZIP on the desktop, shown in Explorer (made on a thread: a long log takes a moment).
        void SaveReport()
        {
            var v = repRun;
            if (v == null) return;
            repSave.Enabled = false;
            var th = new Thread(delegate ()
            {
                string zip = null;
                try { zip = ProblemReport.Save(P, v, null, null); } catch { }
                try
                {
                    BeginInvoke((MethodInvoker)delegate
                    {
                        if (repRun != v) return;
                        if (zip == null) { repSave.Enabled = true; SetReportText("rep.notsaved"); return; }
                        v.Used = true;
                        ProblemReport.MarkSeen(P, v.Key);
                        ProblemReport.Log(P, "report: saved as " + Path.GetFileName(zip));
                        repSaved = true;
                        repSave.Visible = false;
                        SetReportText("rep.saved");
                        try { Process.Start("explorer.exe", "/select,\"" + zip + "\""); } catch { }
                    });
                }
                catch { }
            });
            th.IsBackground = true; th.Start();
        }

        // GitHub's new-issue form in the browser, with a title, the version and the PC's parts (ProblemReport.IssueUrl):
        // nothing else is in the link and nothing is sent; the player attaches the ZIP there.
        void OpenReportPage()
        {
            var v = repRun;
            if (v == null) return;
            v.Used = true;
            ProblemReport.MarkSeen(P, v.Key);
            ProblemReport.Log(P, "report: the report page was opened");
            try { Process.Start(new ProcessStartInfo(ProblemReport.IssueUrl(P, v, Gpu)) { UseShellExecute = true }); } catch { }
        }

        void DismissReport()
        {
            var v = repRun;
            if (v == null) return;
            ProblemReport.MarkSeen(P, v.Key);
            string before = repBefore;
            HideReportLine();
            status.Text = before ?? "";
        }

        // The game froze (a [HANG] report in its log) or draws again, while it runs.
        void FreezeChanged(bool frozen)
        {
            if (!running) return;
            if (frozen)
            {
                if (repRun != null) return;
                var v = new RunVerdict { Kind = RunEnd.Freeze, Key = ProblemReport.RunKey(Path.Combine(P.Logs, "play.err")) };
                if (!ProblemReport.Seen(P, v.Key)) ShowReportLine(v);
            }
            else if (repRun != null && repRun.Kind == RunEnd.Freeze && !repRun.Used)
            {
                string before = repBefore;
                HideReportLine();
                status.Text = before ?? "";
            }
        }

        // At start: the last run, when it crashed, froze or showed nothing in the last three days and its line wasn't
        // dismissed or used.
        void CheckLastRun()
        {
            var th = new Thread(delegate ()
            {
                try
                {
                    string err = Path.Combine(P.Logs, "play.err");
                    // The last update didn't finish building the game: say so and keep Update now on (no report line
                    // for a run of the old game in between).
                    if (BuildPending(P))
                    {
                        if (!GameRunning()) BeginInvoke((MethodInvoker)delegate { if (!running) UpdateUnfinished(); });
                        return;
                    }
                    // The last start stopped because the game was built for another processor: no report line, the words
                    // and Update now instead (asked right after that start; here only said).
                    int cpu = ProblemReport.CpuRefused(P);
                    if (cpu != 0)
                    {
                        if (!GameRunning()) BeginInvoke((MethodInvoker)delegate { if (!running) CpuNeedsBuild(cpu, false); });
                        return;
                    }
                    if (!File.Exists(err) || (DateTime.Now - File.GetLastWriteTime(err)).TotalDays > 3 || GameRunning()) return;
                    var v = ProblemReport.Classify(err, null, -1);
                    if (v.Kind == RunEnd.Fine || ProblemReport.Seen(P, v.Key)) return;
                    BeginInvoke((MethodInvoker)delegate { if (!running && repRun == null) ShowReportLine(v); });
                }
                catch { }
            });
            th.IsBackground = true; th.Start();
        }

        void ApplyWindowMode(IntPtr hwnd, string mode)
        {
            try
            {
                if (mode == "max") { ShowWindow(hwnd, 3); return; }   // SW_MAXIMIZE
                if (mode != "borderless") return;
                var scr = Screen.FromHandle(hwnd).Bounds;
                int style = GetWindowLong(hwnd, GWL_STYLE);
                SetWindowLong(hwnd, GWL_STYLE, (style & ~WS_OVERLAPPEDWINDOW) | WS_POPUP | WS_VISIBLE);
                SetWindowPos(hwnd, IntPtr.Zero, scr.X, scr.Y, scr.Width, scr.Height, 0x0020 | 0x0040);   // FRAMECHANGED | SHOWWINDOW
                SetForegroundWindow(hwnd);
            }
            catch { }
        }
    }

    // ---- Problem reports: after a crash or a freeze ----------------------------------------------------
    // How a run ended, from its exit code and GT5\logs\play.err (one file a run: play.bat keeps the one before as
    // play.prev.err): a crash ([CRASH] / [ABORT] lines, or an exit code that isn't one of the game's own after it had
    // shown pictures), a freeze (a [HANG] report the game didn't recover from) or a start that never showed a picture.
    enum RunEnd { Fine, Crash, Freeze, NoStart }

    class RunVerdict
    {
        public RunEnd Kind = RunEnd.Fine;
        public string Key = "";          // which run (ProblemReport.RunKey)
        public bool Picture;             // it showed at least one picture
        public int? Code;                // its exit code, when known
        public double Seconds = -1;      // how long it ran, when known
        public string Windows = "";      // what Windows recorded about its end (the launcher's own line in play.err)
        public string Disc = "";         // the game's title ID (BCES00569, BCUS98114, ...)
        public bool Used;                // the player saved a report or opened the report page
        public int Cpu;                  // the game's start-up check refused this processor: 1 build again here, 2 too old
        public readonly List<string> Lines = new List<string>();   // the log lines that say what happened
    }

    // play.err read as it grows while the game runs: +1 when a freeze report starts, -1 when the game draws again within
    // ProblemReport.LongFreeze s (a longer freeze keeps its line: it counts at the end too).
    class HangWatch
    {
        readonly string path;
        long at;
        string part = "";
        bool open;
        public HangWatch(string path) { this.path = path; }
        public int Poll()
        {
            bool was = open, longOne = false;
            try
            {
                using (var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
                {
                    long len = f.Length;
                    if (len < at) { at = 0; part = ""; }                               // a new run started the file again
                    if (len - at > (8L << 20)) { at = len - (8L << 20); part = ""; }   // only the newest 8 MB
                    if (len > at)
                    {
                        f.Seek(at, SeekOrigin.Begin);
                        var b = new byte[len - at];
                        int n = 0, r;
                        while (n < b.Length && (r = f.Read(b, n, b.Length - n)) > 0) n += r;
                        at += n;
                        string text = part + Encoding.UTF8.GetString(b, 0, n);
                        int last = text.LastIndexOf('\n');
                        part = last < 0 ? text : text.Substring(last + 1);
                        if (part.Length > 65536) part = "";
                        if (last >= 0)
                            foreach (var l in text.Substring(0, last).Split('\n'))
                            {
                                if (!l.StartsWith("[HANG]", StringComparison.Ordinal)) continue;
                                if (ProblemReport.HangLine.IsMatch(l)) open = true;
                                else if (open && l.StartsWith("[HANG] flips again", StringComparison.Ordinal))
                                {
                                    open = false;
                                    if (ProblemReport.AgainSeconds(l) >= ProblemReport.LongFreeze) longOne = true;
                                }
                            }
                    }
                }
            }
            catch { }
            if (longOne && !open) return was ? 0 : 1;   // a long one (begun and ended between two looks, maybe): its line stays
            if (open == was) return 0;
            return open ? 1 : -1;
        }
    }

    // The report the player saves (one ZIP of a few MB at most) and the page they open. Nothing is ever sent by the
    // launcher. Everything in the ZIP passes through Scrubber first: no Windows user name, no PC name and no folder
    // outside the game's own.
    static class ProblemReport
    {
        const string Repo = "https://github.com/MormonFTP-hub/gt5-recomp";
        static readonly Encoding Utf8Strict = new UTF8Encoding(false, true);
        // A picture reached the screen: the renderers' first-frame lines, their 5-second counts, or a freeze report
        // (one comes only after pictures).
        static readonly Regex PictureLine = new Regex(@"^\[(live-draw\] (frame|flip) \d|present\] [1-9]|pacing\] |frame-time\] |stutter\] 5 s to t=\d+ s: [1-9]|framegen\] version|menu\] (settings|in-game) menu ready|HANG\] the game has asked|RSX vulkan\] (engine: async shaders|engine: depth read|\[slow-frame\]))", RegexOptions.CultureInvariant);
        internal static readonly Regex HangLine = new Regex(@"^\[HANG\] .*\bno (flip|picture) for\b", RegexOptions.CultureInvariant);
        static readonly Regex AgainLine = new Regex(@"^\[HANG\] flips again .*\bafter (\d+) s\b", RegexOptions.CultureInvariant);
        // A freeze the game came back from still counts when the picture stood still this long (the game's report
        // comes after 8 s).
        internal const int LongFreeze = 10;
        // "[HANG] flips again (flip 1826) after 18 s without one": 18 (0 when the line doesn't say).
        internal static int AgainSeconds(string l)
        {
            var m = AgainLine.Match(l);
            int s;
            return m.Success && int.TryParse(m.Groups[1].Value, NumberStyles.Integer, CultureInfo.InvariantCulture, out s) ? s : 0;
        }
        static readonly Regex EndLine = new Regex(@"^\[launcher\] the game ended with exit code (-?\d+)(?:; Windows says: (.*))?", RegexOptions.CultureInvariant);
        static readonly Regex DiscId = new Regex(@"\b(BC[AEJKU]S\d{5}|BL[AEJKU]S\d{5})\b", RegexOptions.CultureInvariant);
        // Lines worth keeping from the middle of a long log: the PC's parts and the settings in use.
        static readonly Regex KeyLine = new Regex(@"^\[(gpu|settings|launcher|exit-chain|mods|spu-native|res-scale|upscale|fsr|shaders|cellVideoOut|threads\] every|win\] |menu\] settings menu|framegen\] (NVIDIA|AMD|version)|cellAudio\] sound|wheel\] (found|no)|RSX vulkan\] (using|device)|present\] vertical)", RegexOptions.CultureInvariant);
        static readonly Regex Secret = new Regex(@"^(\s*set\s+""?)([A-Z0-9_]*(TOKEN|PASSWORD|PASSWD|SECRET|API_?KEY|AUTH)[A-Z0-9_]*)=([^""\r\n]*)", RegexOptions.Multiline | RegexOptions.IgnoreCase | RegexOptions.CultureInvariant);

        // Which run: play.err's first 4 KB (its thread ids and times differ every run), and its time when shorter.
        public static string RunKey(string err)
        {
            try
            {
                byte[] b;
                using (var f = new FileStream(err, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)) b = ReadBytes(f, 4096);
                string k;
                using (var sha = System.Security.Cryptography.SHA1.Create()) k = BitConverter.ToString(sha.ComputeHash(b), 0, 10).Replace("-", "");
                if (b.Length < 4096) k += "-" + File.GetLastWriteTimeUtc(err).Ticks.ToString(CultureInfo.InvariantCulture);
                return k;
            }
            catch { return ""; }
        }

        public static RunVerdict Classify(string err, int? code, double seconds)
        {
            var v = new RunVerdict { Code = code, Seconds = seconds, Key = RunKey(err) };
            var lines = ReadLines(err);
            int crashAt = -1, hangAt = -1, longAt = -1, againAt = -1;
            bool hangOpen = false;
            int? logged = null;
            for (int i = 0; i < lines.Count; i++)
            {
                string l = lines[i];
                if (l.Length == 0 || l[0] != '[') continue;
                if (!v.Picture && PictureLine.IsMatch(l)) v.Picture = true;
                if (crashAt < 0 && (l.StartsWith("[CRASH]", StringComparison.Ordinal) || l.StartsWith("[ABORT]", StringComparison.Ordinal))) crashAt = i;
                if (l.StartsWith("[HANG]", StringComparison.Ordinal))
                {
                    if (HangLine.IsMatch(l)) { if (!hangOpen) hangAt = i; hangOpen = true; }
                    else if (hangOpen && l.StartsWith("[HANG] flips again", StringComparison.Ordinal))
                    {
                        // It drew again: a freeze all the same when the picture stood still for LongFreeze s or more.
                        hangOpen = false;
                        if (AgainSeconds(l) >= LongFreeze && longAt < 0) { longAt = hangAt; againAt = i; }
                    }
                }
                if (l.StartsWith("[launcher]", StringComparison.Ordinal))
                {
                    var m = EndLine.Match(l);
                    int c;
                    if (m.Success && int.TryParse(m.Groups[1].Value, NumberStyles.Integer, CultureInfo.InvariantCulture, out c)) { logged = c; v.Windows = m.Groups[2].Value; }
                }
                if (v.Disc == "" && i < 5000) { var d = DiscId.Match(l); if (d.Success) v.Disc = d.Groups[1].Value; }
                if (v.Cpu == 0 && i < 20) v.Cpu = CpuLine(l);
            }
            if (!v.Code.HasValue) v.Code = logged;
            if (crashAt >= 0)
            {
                v.Kind = RunEnd.Crash;
                for (int i = crashAt; i < lines.Count && v.Lines.Count < 40; i++)
                    if (lines[i].StartsWith("[CRASH]", StringComparison.Ordinal) || lines[i].StartsWith("[ABORT]", StringComparison.Ordinal)) v.Lines.Add(lines[i]);
            }
            else if (hangOpen || longAt >= 0)
            {
                v.Kind = RunEnd.Freeze;
                // The report's first line, where the busiest threads were, and when it drew again.
                int at = hangOpen ? hangAt : longAt;
                for (int i = at; i < lines.Count && i < at + 400 && v.Lines.Count < 24; i++)
                {
                    string l = lines[i];
                    if (i == at || l.StartsWith("[HANG] host thread", StringComparison.Ordinal) || l.StartsWith("[HANG]     ", StringComparison.Ordinal)) v.Lines.Add(l);
                }
                if (!hangOpen) v.Lines.Add(lines[againAt]);
            }
            else if (v.Code.HasValue)
            {
                // The game's own ends: 0 (quit), 20 (its graphics couldn't start: it said so itself), 21 (the window was
                // closed while it ran), 22 (built for another processor: it said so itself, and Update is the fix, not a
                // report). Any other code is a crash once it had shown pictures, else a start that failed.
                int c = v.Code.Value;
                if (c == 20) v.Kind = RunEnd.NoStart;
                else if (c == 22) v.Kind = RunEnd.Fine;
                else if (c == 21) v.Kind = !v.Picture && seconds >= 30 ? RunEnd.NoStart : RunEnd.Fine;   // closed while stuck at start
                else if (c == 0) v.Kind = v.Picture ? RunEnd.Fine : RunEnd.NoStart;
                else v.Kind = v.Picture ? RunEnd.Crash : RunEnd.NoStart;
            }
            if (v.Kind != RunEnd.Fine && v.Lines.Count == 0)
                for (int i = Math.Max(0, lines.Count - 12); i < lines.Count; i++) if (lines[i].Trim() != "") v.Lines.Add(lines[i]);
            for (int i = 0; i < v.Lines.Count; i++) if (v.Lines[i].Length > 400) v.Lines[i] = v.Lines[i].Substring(0, 400) + " [...]";
            return v;
        }

        // src/gt5_cpuguard.c's line when it stopped the game at its start: "[cpu] built for avx2; this processor lacks
        // AVX2 ... (it has ...): the game has to be built again on this PC (Update in the launcher)" = 1, the same ending
        // "it is too old for the game" = 2; any other line 0.
        internal static int CpuLine(string l)
        {
            if (!l.StartsWith("[cpu] built for ", StringComparison.Ordinal) || l.IndexOf("; this processor lacks ", StringComparison.Ordinal) < 0) return 0;
            return l.IndexOf("too old for the game", StringComparison.Ordinal) >= 0 ? 2 : 1;
        }
        // That line in play.err's first lines, and gt5.exe not built since: what CpuLine says, else 0. (update.ps1's
        // Test-OtherCpuBuild asks the same, so Update now builds the game again even on the same version.)
        public static int CpuRefused(Paths p)
        {
            try
            {
                string err = Path.Combine(p.Logs, "play.err");
                if (!File.Exists(err) || !File.Exists(p.Exe) || File.GetLastWriteTimeUtc(err) <= File.GetLastWriteTimeUtc(p.Exe)) return 0;
                using (var r = new StreamReader(new FileStream(err, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete)))
                    for (int i = 0; i < 20; i++)
                    {
                        string l = r.ReadLine();
                        if (l == null) break;
                        int c = CpuLine(l);
                        if (c != 0) return c;
                    }
            }
            catch { }
            return 0;
        }

        public static string KindText(RunVerdict v)
        {
            return v.Kind == RunEnd.Crash ? "crash" : v.Kind == RunEnd.Freeze ? "freeze" : v.Kind == RunEnd.NoStart ? "didn't start" : "fine";
        }
        public static string CodeText(int c)
        {
            return c >= 0 && c < 0x10000 ? c.ToString(CultureInfo.InvariantCulture) : "0x" + ((uint)c).ToString("X8", CultureInfo.InvariantCulture);
        }

        // ---- reading logs ----
        static byte[] ReadBytes(Stream s, int n)
        {
            var b = new byte[n];
            int got = 0, r;
            while (got < n && (r = s.Read(b, got, n - got)) > 0) got += r;
            if (got < n) Array.Resize(ref b, got);
            return b;
        }

        // A log's lines: each one UTF-8 when it is, else in Windows' own code page (the game writes paths through
        // both), without NULs. Of a huge log, the first 16 MB and the last 48 MB. Open while the game writes it.
        public static List<string> ReadLines(string path)
        {
            var lines = new List<string>();
            if (!File.Exists(path)) return lines;
            const long H = 16L << 20, Tl = 48L << 20;
            byte[] head, tail = null;
            long len;
            using (var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            {
                len = f.Length;
                if (len <= H + Tl) head = ReadBytes(f, (int)len);
                else { head = ReadBytes(f, (int)H); f.Seek(len - Tl, SeekOrigin.Begin); tail = ReadBytes(f, (int)Tl); }
            }
            Split(head, lines, false);
            if (tail != null)
            {
                lines.Add("[... " + ((len - H - Tl) >> 20) + " MB of the log left out ...]");
                Split(tail, lines, true);
            }
            return lines;
        }

        static void Split(byte[] b, List<string> into, bool skipFirst)
        {
            int start = 0;
            if (skipFirst) { int nl = Array.IndexOf(b, (byte)'\n'); start = nl < 0 ? b.Length : nl + 1; }
            while (start < b.Length)
            {
                int nl = Array.IndexOf(b, (byte)'\n', start);
                int end = nl < 0 ? b.Length : nl, e = end;
                if (e > start && b[e - 1] == '\r') e--;
                into.Add(Decode(b, start, e - start));
                start = end + 1;
            }
        }

        static string Decode(byte[] b, int at, int n)
        {
            bool high = false, nul = false;
            for (int i = at; i < at + n; i++) { if (b[i] >= 0x80) high = true; else if (b[i] == 0) nul = true; }
            string s;
            if (!high) s = Encoding.ASCII.GetString(b, at, n);
            else
            {
                try { s = Utf8Strict.GetString(b, at, n); }
                catch (DecoderFallbackException) { s = Encoding.Default.GetString(b, at, n); }
            }
            return nul ? s.Replace("\0", "") : s;
        }

        static string ReadText(string path)
        {
            using (var f = new FileStream(path, FileMode.Open, FileAccess.Read, FileShare.ReadWrite | FileShare.Delete))
            using (var r = new StreamReader(f, Encoding.UTF8, true)) return r.ReadToEnd().Replace("\0", "");
        }

        static string Tail(string path, int count)
        {
            var lines = ReadLines(path);
            var sb = new StringBuilder();
            int from = Math.Max(0, lines.Count - count);
            if (from > 0) sb.Append("[... ").Append(from).Append(" lines left out ...]\r\n");
            for (int i = from; i < lines.Count; i++) sb.Append(lines[i].Length > 2000 ? lines[i].Substring(0, 2000) + " [...]" : lines[i]).Append("\r\n");
            return sb.ToString();
        }

        // The parts of a log that matter, when the whole is too long: the start (version, graphics card, settings),
        // every crash and freeze report whole, the lines naming the PC's parts and settings wherever they are, and the
        // end. What is left out is counted where it was.
        public static string Excerpt(List<string> lines, long fullChars, int head, int tail)
        {
            long total = 0;
            foreach (var l in lines) total += l.Length + 2;
            var keep = new bool[lines.Count];
            if (total <= fullChars) for (int i = 0; i < keep.Length; i++) keep[i] = true;
            else
            {
                for (int i = 0; i < Math.Min(head, lines.Count); i++) keep[i] = true;
                for (int i = Math.Max(0, lines.Count - tail); i < lines.Count; i++) keep[i] = true;
                for (int i = 0; i < lines.Count; i++)
                {
                    string l = lines[i];
                    if (l.Length == 0 || l[0] != '[') continue;
                    if (l.StartsWith("[CRASH] code=", StringComparison.Ordinal) || l.StartsWith("[ABORT]", StringComparison.Ordinal))
                        for (int j = Math.Max(0, i - 30); j < Math.Min(lines.Count, i + 200); j++) keep[j] = true;
                    else if (HangLine.IsMatch(l))
                        for (int j = i; j < lines.Count && j < i + 8000; j++)
                        {
                            keep[j] = true;
                            if (lines[j].StartsWith("[HANG] end of report", StringComparison.Ordinal)) break;
                        }
                    else if (l.StartsWith("[CRASH]", StringComparison.Ordinal) || l.StartsWith("[HANG]", StringComparison.Ordinal) || KeyLine.IsMatch(l)) keep[i] = true;
                }
            }
            var sb = new StringBuilder();
            int gap = 0;
            for (int i = 0; i < lines.Count; i++)
            {
                if (!keep[i]) { gap++; continue; }
                if (gap > 0) { sb.Append("[... ").Append(gap).Append(" lines left out ...]\r\n"); gap = 0; }
                string l = lines[i];
                sb.Append(l.Length > 2000 ? l.Substring(0, 2000) + " [...]" : l).Append("\r\n");
            }
            if (gap > 0) sb.Append("[... ").Append(gap).Append(" lines left out ...]\r\n");
            return sb.ToString();
        }

        // ---- the report ----
        // The folder a report keeps as %INSTALL%: the install folder, or a bare GT5 folder by itself.
        public static string InstallDir(Paths p)
        {
            return p.Root != null && (File.Exists(Path.Combine(p.Root, "update.ps1")) || File.Exists(Path.Combine(p.Root, "setup.ps1"))) ? p.Root : p.Gt5;
        }

        // The report as one ZIP named GT5-report-<date>-<time>.zip in dir (null: the desktop, else GT5\logs\reports);
        // its path. sc null: this PC's names and folders are taken out.
        public static string Save(Paths p, RunVerdict v, string dir, Scrubber sc)
        {
            if (sc == null) sc = Scrubber.ThisPc(InstallDir(p));
            if (string.IsNullOrEmpty(dir))
            {
                try { dir = Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory); } catch { dir = ""; }
                if (dir == "" || !Directory.Exists(dir)) dir = Path.Combine(p.Logs, "reports");
            }
            Directory.CreateDirectory(dir);
            string name = "GT5-report-" + DateTime.Now.ToString("yyyy-MM-dd-HHmm", CultureInfo.InvariantCulture);
            string zip = Path.Combine(dir, name + ".zip");
            for (int n = 2; File.Exists(zip); n++) zip = Path.Combine(dir, name + "-" + n + ".zip");
            // The details of the run from its log (a freeze seen while the game ran has only its kind).
            var d = Classify(Path.Combine(p.Logs, "play.err"), v.Code, v.Seconds);
            if (v.Kind != RunEnd.Fine && d.Kind != v.Kind) { d.Kind = v.Kind; }
            string tmp = Path.Combine(Path.GetTempPath(), "GT5-report-" + Guid.NewGuid().ToString("N") + ".zip");
            try
            {
                // A few MB at most: smaller parts of the logs until it fits.
                long[][] budgets = { new long[] { 3000000, 1500, 5000 }, new long[] { 1000000, 800, 2500 }, new long[] { 300000, 300, 1000 } };
                foreach (var b in budgets)
                {
                    MiniZip.Write(tmp, Entries(p, d, sc, b[0], (int)b[1], (int)b[2]));
                    if (new FileInfo(tmp).Length <= (6L << 20)) break;
                }
                File.Copy(tmp, zip, false);
            }
            finally { try { File.Delete(tmp); } catch { } }
            return zip;
        }

        static List<KeyValuePair<string, byte[]>> Entries(Paths p, RunVerdict v, Scrubber sc, long full, int head, int tail)
        {
            var e = new List<KeyValuePair<string, byte[]>>();
            Action<string, string> add = delegate (string n, string text)
            {
                e.Add(new KeyValuePair<string, byte[]>(n, Encoding.UTF8.GetBytes(sc.Apply(text))));
            };
            add("README.txt", Readme);
            add("summary.txt", Summary(p, v));
            foreach (var n in new[] { "play.err", "play.out", "play.prev.err" })
            {
                string f = Path.Combine(p.Logs, n);
                if (!File.Exists(f)) continue;
                bool main = n == "play.err";
                add(n + ".txt", Excerpt(ReadLines(f), main ? full : full / 3, main ? head : head / 2, main ? tail : tail / 3));
            }
            if (File.Exists(p.Settings)) add("settings.txt", Secret.Replace(ReadText(p.Settings), "$1$2=<removed>"));
            if (File.Exists(p.VersionFile)) add("version.txt", ReadText(p.VersionFile));
            // The game version, DLC, Master Mod and rebuild jobs too: a black screen or a stop after one of those is
            // explained by them, not by the game's own log (#69, 2 Dec 2026: an update whose rebuild missed its code).
            foreach (var n in new[] { "launcher.log", "update.log", "prepare.log", "game_version.log", "install_pkg.log",
                                      "master_mod.log", "setup.log" })
            {
                string f = Path.Combine(p.Logs, n);
                if (File.Exists(f)) add(n + ".txt", Tail(f, 1500));
            }
            string check = Path.Combine(p.Root ?? p.Gt5, ".gt5", "pc-check.json");
            if (File.Exists(check)) add("pc-check.txt", ReadText(check));
            // An online party's link (Online parties page): its log, with the internet addresses left out (127.x stays).
            string link = Path.Combine(p.Root ?? p.Gt5, ".gt5", "party", "link.log");
            if (File.Exists(link)) add("party_link.txt", Regex.Replace(Tail(link, 1500), @"\b(?!127\.)\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3}\b", "<ip>"));
            return e;
        }

        const string Readme =
            "GT5 PC problem report\r\n" +
            "Made by the GT5 launcher from this PC's game logs. Before anything was written, the Windows user name was\r\n" +
            "replaced by <user>, the PC's name by <pc>, the user's folder by %USER%, the game's folder by %INSTALL% and\r\n" +
            "every other folder by <folder>. No save data, game files or shader cache are in it. Open the files to\r\n" +
            "check them before you share it. Nothing was sent anywhere: you attach this file to a report yourself.\r\n" +
            "\r\n" +
            "GT5 PC 问题报告\r\n" +
            "由 GT5 启动器根据这台电脑的游戏日志生成。写入前，Windows 用户名已替换为 <user>，电脑名替换为 <pc>，用户文件夹\r\n" +
            "替换为 %USER%，游戏文件夹替换为 %INSTALL%，其他文件夹替换为 <folder>。不含存档、游戏文件或着色器缓存。分享前\r\n" +
            "可以打开文件检查。没有发送任何内容：请你自己把这个文件附加到报告中。\r\n";

        static string Summary(Paths p, RunVerdict v)
        {
            var sb = new StringBuilder();
            sb.Append("GT5 PC problem report, made ").Append(DateTime.Now.ToString("yyyy-MM-dd HH:mm", CultureInfo.InvariantCulture)).Append("\r\n\r\n");
            sb.Append("What happened: ").Append(v.Kind == RunEnd.Crash ? "the game stopped unexpectedly (crash)" : v.Kind == RunEnd.Freeze ? "the game stopped responding (freeze)" :
                      v.Kind == RunEnd.NoStart ? "the game didn't start properly (no picture)" : "saved by hand (the last run's log shows no crash or freeze)").Append("\r\n");
            if (v.Code.HasValue) sb.Append("Exit code: ").Append(CodeText(v.Code.Value)).Append("\r\n");
            if (v.Seconds >= 0) sb.Append(string.Format(CultureInfo.InvariantCulture, "Run time: {0:0} s\r\n", v.Seconds));
            sb.Append("Pictures shown: ").Append(v.Picture ? "yes" : "no").Append("\r\n");
            if (v.Windows != "") sb.Append("Windows says: ").Append(v.Windows).Append("\r\n");
            sb.Append("\r\n");
            string ver = p.InstalledVersion();
            sb.Append("Port version: ").Append(ver == "" ? "?" : ver).Append("\r\n");
            if (v.Disc != "") sb.Append("Game: ").Append(v.Disc).Append("\r\n");
            sb.Append("Windows: ").Append(WindowsName(true)).Append("\r\n");
            sb.Append("Processor: ").Append(CpuName()).Append(", ").Append(Environment.ProcessorCount).Append(" logical processors\r\n");
            sb.Append("Memory: ").Append(MemoryText()).Append("\r\n");
            foreach (var g in Graphics()) sb.Append("Graphics: ").Append(g).Append("\r\n");
            if (v.Lines.Count > 0)
            {
                sb.Append("\r\nFrom the log:\r\n");
                foreach (var l in v.Lines) sb.Append("  ").Append(l).Append("\r\n");
            }
            return sb.ToString();
        }

        // ---- the PC's parts (nothing that names the PC or its user) ----
        public static string WindowsName(bool build)
        {
            try
            {
                using (var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"SOFTWARE\Microsoft\Windows NT\CurrentVersion"))
                {
                    string name = Convert.ToString(k.GetValue("ProductName")), ver = Convert.ToString(k.GetValue("DisplayVersion")), cb = Convert.ToString(k.GetValue("CurrentBuild"));
                    object ubr = k.GetValue("UBR");
                    int b;
                    if (int.TryParse(cb, out b) && b >= 22000) name = name.Replace("Windows 10", "Windows 11");   // Windows 11 still says 10 there
                    string s = (name + " " + ver).Trim();
                    if (build) s += " (build " + cb + (ubr != null ? "." + Convert.ToString(ubr, CultureInfo.InvariantCulture) : "") + ")";
                    return s;
                }
            }
            catch { return Environment.OSVersion.VersionString; }
        }

        public static string CpuName()
        {
            try
            {
                using (var k = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"HARDWARE\DESCRIPTION\System\CentralProcessor\0"))
                    if (k != null) return Regex.Replace(Convert.ToString(k.GetValue("ProcessorNameString")), @"\s+", " ").Trim();
            }
            catch { }
            return "?";
        }

        [StructLayout(LayoutKind.Sequential)]
        class MemStatus { public uint Length = 64, Load; public ulong Total, Avail, TotalPage, AvailPage, TotalVirtual, AvailVirtual, AvailExtended; }
        [DllImport("kernel32.dll")] [return: MarshalAs(UnmanagedType.Bool)] static extern bool GlobalMemoryStatusEx([In, Out] MemStatus m);
        static string MemoryText()
        {
            try
            {
                var m = new MemStatus();
                if (GlobalMemoryStatusEx(m)) return string.Format(CultureInfo.InvariantCulture, "{0:0.0} GB, {1:0.0} GB free now", m.Total / 1073741824.0, m.Avail / 1073741824.0);
            }
            catch { }
            return "?";
        }

        // Each graphics card with its driver version (Windows' list of display drivers), else the names DXGI gives.
        static List<string> Graphics()
        {
            var r = new List<string>();
            try
            {
                using (var cls = Microsoft.Win32.Registry.LocalMachine.OpenSubKey(@"SYSTEM\CurrentControlSet\Control\Class\{4d36e968-e325-11ce-bfc1-08002be10318}"))
                    if (cls != null)
                        foreach (var sub in cls.GetSubKeyNames())
                        {
                            if (!Regex.IsMatch(sub, @"^\d{4}$")) continue;
                            try
                            {
                                using (var k = cls.OpenSubKey(sub))
                                {
                                    string desc = k == null ? "" : Convert.ToString(k.GetValue("DriverDesc")), ver = k == null ? "" : Convert.ToString(k.GetValue("DriverVersion"));
                                    if (desc == "") continue;
                                    string s = desc + (ver != "" ? " (driver " + ver + ")" : "");
                                    if (!r.Contains(s)) r.Add(s);
                                }
                            }
                            catch { }
                        }
            }
            catch { }
            if (r.Count == 0) try { r.AddRange(GpuInfo.Read().Names); } catch { }
            return r;
        }

        static string Clip(string s, int n) { s = (s ?? "").Trim(); return s.Length > n ? s.Substring(0, n) : s; }

        // GitHub's new-issue form for a problem, with a title and the version and the PC's parts filled in. Nothing else
        // goes in the link: no log text, no path, no name.
        public static string IssueUrl(Paths p, RunVerdict v, GpuInfo g)
        {
            string title = v.Kind == RunEnd.Freeze ? "The game froze" : v.Kind == RunEnd.NoStart ? "The game didn't start" : "The game stopped unexpectedly";
            string bare = Repo + "/issues/new?template=2-problem.yml&title=" + Uri.EscapeDataString("[Problem] " + title);
            string gpu = "";
            if (g != null) foreach (var n in g.Names) if (n.IndexOf("Microsoft Basic", StringComparison.OrdinalIgnoreCase) < 0) { gpu = n; break; }
            string ver = Clip(p.InstalledVersion(), 60), hw = Clip(CpuName(), 80) + ", " + Clip(gpu, 80) + ", " + Clip(WindowsName(false), 60);
            // Anything the scrubber would change (a name of this PC in a version line, say): the title alone.
            string filled = ver + "\n" + hw;
            if (Scrubber.ThisPc(InstallDir(p)).Apply(filled) != filled) return bare;
            return bare + "&version=" + Uri.EscapeDataString(ver) + "&hardware=" + Uri.EscapeDataString(hw) +
                   "&what=" + Uri.EscapeDataString(title + ".\n\nWhat I was doing:\n");
        }

        // ---- the seen list and the launcher's own log ----
        static string SeenFile(Paths p) { return Path.Combine(p.Root ?? p.Gt5, ".gt5", "report-seen.txt"); }
        public static bool Seen(Paths p, string key)
        {
            if (string.IsNullOrEmpty(key)) return false;
            try { foreach (var l in File.ReadAllLines(SeenFile(p))) if (l.Trim() == key) return true; } catch { }
            return false;
        }
        public static void MarkSeen(Paths p, string key)
        {
            if (string.IsNullOrEmpty(key) || Seen(p, key)) return;
            try
            {
                var all = new List<string>();
                try { all.AddRange(File.ReadAllLines(SeenFile(p))); } catch { }
                all.Add(key);
                if (all.Count > 30) all.RemoveRange(0, all.Count - 30);
                Directory.CreateDirectory(Path.GetDirectoryName(SeenFile(p)));
                File.WriteAllLines(SeenFile(p), all.ToArray());
            }
            catch { }
        }

        // GT5\logs\launcher.log: what the launcher saw of each run (start, end, exit code), a few lines a run; it goes
        // into the report.
        public static void Log(Paths p, string line)
        {
            try
            {
                Directory.CreateDirectory(p.Logs);
                string f = Path.Combine(p.Logs, "launcher.log");
                if (File.Exists(f) && new FileInfo(f).Length > 256 * 1024)
                {
                    var all = File.ReadAllLines(f);
                    var keep = new string[all.Length / 2];
                    Array.Copy(all, all.Length - keep.Length, keep, 0, keep.Length);
                    File.WriteAllLines(f, keep);
                }
                File.AppendAllText(f, DateTime.Now.ToString("yyyy-MM-dd HH:mm:ss", CultureInfo.InvariantCulture) + "  " + line + "\r\n");
            }
            catch { }
        }
    }

    // What a report may hold: the game's folder becomes %INSTALL%, the Windows user's folder %USER% (also any other
    // Users\<name> folder, as in a log from another PC), Windows' and the program folders their usual names, any other
    // folder <folder> (the file name stays: a crash names its DLL), and the Windows user name and this PC's name
    // anywhere else <user> and <pc>; e-mail addresses go, and a person's name in a device name ("Anna's AirPods").
    class Scrubber
    {
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern int GetShortPathName(string l, StringBuilder s, int n);
        [DllImport("kernel32.dll", CharSet = CharSet.Unicode)] static extern int GetLongPathName(string s, StringBuilder l, int n);
        const string Seg = @"[^\\/:*?""<>|\r\n\t]+";                // a folder's name (spaces allowed)
        // What follows the last separator, to a quote, a comma, the end of the line or the next path: a file name (and
        // the log's words after it), or a folder's last name, which goes whole, spaces and all.
        const string Last = @"((?:(?![A-Za-z]:[\\/])[^\\/:*?""'<>|\r\n\t,;)])*)";
        const string End = @"(?=[\\/""'<>|:;,)\]\s]|$)";              // where a folder's name ends
        const RegexOptions Opt = RegexOptions.IgnoreCase | RegexOptions.CultureInvariant;
        // User names that are also words of the logs: replaced in paths only.
        static readonly string[] Common = { "user", "users", "admin", "administrator", "owner", "pc", "game", "player", "guest", "default", "public", "test", "home", "windows", "gt5" };
        static readonly Regex FileName = new Regex(@"^[^.]*[^.\s]\.[A-Za-z0-9]{1,8}(?![A-Za-z0-9])");
        static readonly Regex Possessive = new Regex(@"(?<![A-Za-z0-9])\p{Lu}[\p{L}\p{N}_.-]*['’]s(?![A-Za-z0-9])");
        readonly List<KeyValuePair<Regex, MatchEvaluator>> rules = new List<KeyValuePair<Regex, MatchEvaluator>>();

        public static Scrubber ThisPc(string install)
        {
            var pcs = new List<string>();
            string user = "", profile = "";
            try { pcs.Add(Environment.MachineName); } catch { }
            try { pcs.Add(Dns.GetHostName()); } catch { }
            try
            {
                string d = Environment.UserDomainName;
                if (!string.IsNullOrEmpty(d) && !d.Equals("WORKGROUP", StringComparison.OrdinalIgnoreCase) && !d.Equals("AzureAD", StringComparison.OrdinalIgnoreCase)) pcs.Add(d);
            }
            catch { }
            try { user = Environment.UserName; } catch { }
            try { profile = Environment.GetFolderPath(Environment.SpecialFolder.UserProfile); } catch { }
            return new Scrubber(install, profile, user, pcs.ToArray());
        }

        public Scrubber(string install, string profile, string user, string[] pcs)
        {
            foreach (var f in Forms(install)) Folder(f, "%INSTALL%");
            foreach (var f in Forms(profile)) Folder(f, "%USER%");
            Add(@"(?:(?<![A-Za-z0-9])[A-Za-z]:)?[\\/]+Users[\\/]+" + Seg, "%USER%");   // also /c/Users/<name> (Git's shell)
            Add(@"%USER%[\\/]+AppData[\\/]+Local[\\/]+Temp" + End, "%TEMP%");
            Add(@"%USER%[\\/]+AppData[\\/]+Local" + End, "%LOCALAPPDATA%");
            Add(@"%USER%[\\/]+AppData[\\/]+Roaming" + End, "%APPDATA%");
            // Folders inside the user's own: <folder> (Desktop, Downloads and the like by name), the file name kept.
            Add(@"(%USER%|%TEMP%|%LOCALAPPDATA%|%APPDATA%)((?:[\\/]+" + Seg + @")*)[\\/]+" + Last, InUserFolder);
            Add(@"(?<![A-Za-z0-9])[A-Za-z]:[\\/]+Windows" + End, "%WINDIR%");
            Add(@"(?<![A-Za-z0-9])[A-Za-z]:[\\/]+Program Files \(x86\)" + End, "%ProgramFiles(x86)%");
            Add(@"(?<![A-Za-z0-9])[A-Za-z]:[\\/]+Program Files" + End, "%ProgramFiles%");
            Add(@"(?<![A-Za-z0-9])[A-Za-z]:[\\/]+ProgramData" + End, "%ProgramData%");
            // Any other folder, on a drive or a network share.
            Add(@"(?<![A-Za-z0-9])[A-Za-z]:[\\/]+(?:" + Seg + @"[\\/]+)*" + Last, KeepFile);
            Add(@"(?<![\\/A-Za-z0-9%:])[\\/]{2}(?![?.][\\/])[^\\/:*?""<>|\r\n\t ]+[\\/]+(?:" + Seg + @"[\\/]+)*" + Last, KeepFile);
            var leaf = Path.GetFileName((profile ?? "").TrimEnd('\\', '/'));
            Name(user, "<user>");
            if (!string.Equals(leaf, user, StringComparison.OrdinalIgnoreCase)) Name(leaf, "<user>");
            foreach (var pc in pcs) Name(pc, "<pc>");
            // (Only from the start of a word: tried at every letter of a long run it took seconds on some logs.)
            Add(@"(?<![A-Za-z0-9._%+-])[A-Za-z0-9._%+-]+@[A-Za-z0-9-]+(?:\.[A-Za-z0-9-]+)*\.[A-Za-z]{2,}", "<email>");
            // A sound device or a wheel named after its owner.
            Add(@"(sound device|audio|\[wheel\]|bluetooth)[^\r\n]*", delegate (Match m) { return Possessive.Replace(m.Value, "<name>'s"); });
        }

        public string Apply(string text)
        {
            foreach (var r in rules) text = r.Key.Replace(text, r.Value);
            return text;
        }

        void Add(string pattern, string to) { Add(pattern, delegate (Match m) { return to; }); }
        void Add(string pattern, MatchEvaluator ev) { rules.Add(new KeyValuePair<Regex, MatchEvaluator>(new Regex(pattern, Opt), ev)); }

        // A folder's path as a pattern: either slash, doubled ones too (as in JSON), any case.
        void Folder(string path, string to)
        {
            var parts = path.Split(new[] { '\\', '/' }, StringSplitOptions.RemoveEmptyEntries);
            if (parts.Length < 2) return;   // a drive alone is no folder of ours
            var sb = new StringBuilder(@"(?<![A-Za-z0-9])");
            for (int i = 0; i < parts.Length; i++) { if (i > 0) sb.Append(@"[\\/]+"); sb.Append(Regex.Escape(parts[i])); }
            Add(sb.Append(End).ToString(), to);
        }

        // The path as given, its short (8.3) and long forms: longest first.
        static List<string> Forms(string path)
        {
            var r = new List<string>();
            if (string.IsNullOrEmpty(path)) return r;
            string p = path.TrimEnd('\\', '/');
            if (p.Length < 3) return r;
            r.Add(p);
            try { var sb = new StringBuilder(1024); if (GetShortPathName(p, sb, sb.Capacity) > 0) { string s = sb.ToString().TrimEnd('\\'); if (!r.Contains(s)) r.Add(s); } } catch { }
            try { var sb = new StringBuilder(1024); if (GetLongPathName(p, sb, sb.Capacity) > 0) { string s = sb.ToString().TrimEnd('\\'); if (!r.Contains(s)) r.Add(s); } } catch { }
            r.Sort(delegate (string a, string b) { return b.Length - a.Length; });
            return r;
        }

        // A name anywhere, as a whole word (a name in another script: wherever it is).
        void Name(string n, string to)
        {
            n = (n ?? "").Trim();
            if (n.Length < 2 || Array.IndexOf(Common, n.ToLowerInvariant()) >= 0) return;
            bool ascii = true;
            foreach (char c in n) if (c >= 0x80) ascii = false;
            string pat = Regex.Escape(n);
            Add(ascii ? @"(?<![A-Za-z0-9])" + pat + @"(?![A-Za-z0-9])" : pat, to);
        }

        // A path in the user's own folders: the folder token, a well-known folder by name, <folder> for the rest, and
        // the file name.
        static readonly string[] UserFolders = { "desktop", "documents", "downloads", "onedrive", "pictures", "videos", "music", "saved games" };
        static string InUserFolder(Match m)
        {
            string last = m.Groups[3].Value;
            var dirs = m.Groups[2].Value.Split(new[] { '\\', '/' }, StringSplitOptions.RemoveEmptyEntries);
            var sb = new StringBuilder(m.Groups[1].Value);
            int i = 0;
            if (dirs.Length > 0 && Array.IndexOf(UserFolders, dirs[0].Trim().ToLowerInvariant()) >= 0) { sb.Append('\\').Append(dirs[0].Trim()); i = 1; }
            bool file = FileName.IsMatch(last);
            if (i < dirs.Length || (!file && last != "")) sb.Append("\\<folder>");
            if (file) sb.Append('\\').Append(last);
            return sb.ToString();
        }

        // <folder>, with the file name when the path ends in one.
        static string KeepFile(Match m)
        {
            string last = m.Groups[1].Value;
            if (FileName.IsMatch(last)) return "<folder>\\" + last;
            return last.Length == 0 ? "<folder>\\" : "<folder>";
        }
    }

    // A ZIP file (deflate) made with what .NET Framework's System.dll has: the launcher is built with no other library.
    // And Names lists a zip's entries from its central directory only (a big zip isn't read through); no ZIP64:
    // that reads as null.
    static class MiniZip
    {
        static void ReadAll(Stream s, byte[] b, int n)
        {
            int got = 0, k;
            while (got < n && (k = s.Read(b, got, n - got)) > 0) got += k;
            if (got != n) throw new EndOfStreamException();
        }

        // Each entry: [method, crc, packed size, size, local header offset, flags]; its name in names.
        static List<long[]> Central(FileStream fs, List<string> names)
        {
            long len = fs.Length;
            if (len < 22) return null;
            int tail = (int)Math.Min(len, 22 + 65535);
            var buf = new byte[tail];
            fs.Seek(len - tail, SeekOrigin.Begin);
            ReadAll(fs, buf, tail);
            int at = -1;
            for (int i = tail - 22; i >= 0; i--) if (BitConverter.ToUInt32(buf, i) == 0x06054b50u) { at = i; break; }
            if (at < 0) return null;
            int count = BitConverter.ToUInt16(buf, at + 10);
            uint size = BitConverter.ToUInt32(buf, at + 12), start = BitConverter.ToUInt32(buf, at + 16);
            if (count == 0xFFFF || start == 0xFFFFFFFFu || (long)start + size > len || size > 32 * 1024 * 1024) return null;
            var cd = new byte[size];
            fs.Seek(start, SeekOrigin.Begin);
            ReadAll(fs, cd, (int)size);
            var r = new List<long[]>();
            int p = 0;
            for (int k = 0; k < count; k++)
            {
                if (p + 46 > cd.Length || BitConverter.ToUInt32(cd, p) != 0x02014b50u) return null;
                int flags = BitConverter.ToUInt16(cd, p + 8), method = BitConverter.ToUInt16(cd, p + 10);
                int n = BitConverter.ToUInt16(cd, p + 28), e = BitConverter.ToUInt16(cd, p + 30), c = BitConverter.ToUInt16(cd, p + 32);
                if (p + 46 + n > cd.Length) return null;
                var enc = (flags & 0x800) != 0 ? Encoding.UTF8 : Encoding.GetEncoding(437);
                names.Add(enc.GetString(cd, p + 46, n).Replace('\\', '/'));
                r.Add(new long[] { method, BitConverter.ToUInt32(cd, p + 16), BitConverter.ToUInt32(cd, p + 20), BitConverter.ToUInt32(cd, p + 24),
                                   BitConverter.ToUInt32(cd, p + 42), flags });
                p += 46 + n + e + c;
            }
            return r;
        }

        public static List<string> Names(string path)
        {
            try
            {
                using (var fs = File.OpenRead(path))
                {
                    var names = new List<string>();
                    return Central(fs, names) == null ? null : names;
                }
            }
            catch { return null; }
        }

        static uint[] table;
        static uint Crc(byte[] d)
        {
            if (table == null)
            {
                var t = new uint[256];
                for (uint n = 0; n < 256; n++) { uint c = n; for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? 0xEDB88320u ^ (c >> 1) : c >> 1; t[n] = c; }
                table = t;
            }
            uint crc = 0xFFFFFFFFu;
            foreach (byte b in d) crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8);
            return crc ^ 0xFFFFFFFFu;
        }

        public static void Write(string path, List<KeyValuePair<string, byte[]>> files)
        {
            DateTime now = DateTime.Now;
            ushort time = (ushort)((now.Hour << 11) | (now.Minute << 5) | (now.Second / 2));
            ushort date = (ushort)(((now.Year - 1980) << 9) | (now.Month << 5) | now.Day);
            using (var fs = new FileStream(path, FileMode.Create, FileAccess.Write))
            using (var w = new BinaryWriter(fs))
            using (var cd = new MemoryStream())
            using (var c = new BinaryWriter(cd))
            {
                foreach (var f in files)
                {
                    byte[] name = Encoding.UTF8.GetBytes(f.Key), data = f.Value, packed;
                    using (var ms = new MemoryStream())
                    {
                        using (var ds = new System.IO.Compression.DeflateStream(ms, System.IO.Compression.CompressionMode.Compress, true)) ds.Write(data, 0, data.Length);
                        packed = ms.ToArray();
                    }
                    ushort method = 8;
                    if (packed.Length >= data.Length) { packed = data; method = 0; }
                    uint crc = Crc(data), at = (uint)fs.Position;
                    // local header, flag 0x800: the name is UTF-8
                    w.Write(0x04034b50u); w.Write((ushort)20); w.Write((ushort)0x800); w.Write(method); w.Write(time); w.Write(date);
                    w.Write(crc); w.Write((uint)packed.Length); w.Write((uint)data.Length); w.Write((ushort)name.Length); w.Write((ushort)0);
                    w.Write(name); w.Write(packed);
                    w.Flush();
                    c.Write(0x02014b50u); c.Write((ushort)20); c.Write((ushort)20); c.Write((ushort)0x800); c.Write(method); c.Write(time); c.Write(date);
                    c.Write(crc); c.Write((uint)packed.Length); c.Write((uint)data.Length); c.Write((ushort)name.Length); c.Write((ushort)0); c.Write((ushort)0);
                    c.Write((ushort)0); c.Write((ushort)0); c.Write(0u); c.Write(at); c.Write(name);
                }
                c.Flush();
                uint start = (uint)fs.Position;
                byte[] dir = cd.ToArray();
                w.Write(dir);
                w.Write(0x06054b50u); w.Write((ushort)0); w.Write((ushort)0); w.Write((ushort)files.Count); w.Write((ushort)files.Count);
                w.Write((uint)dir.Length); w.Write(start); w.Write((ushort)0);
            }
        }
    }
}
