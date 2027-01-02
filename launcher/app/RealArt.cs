using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Media;
using System.Windows.Media.Effects;
using System.Windows.Media.Imaging;

namespace Gt5Launcher
{
    // "Pictures: From my game" (GT5_LAUNCHER_ART=game): the cards show a track and a car of the player's own disc in the place of the drawings,
    // put together here like a photo: the track out of focus, the car in front of it. Nothing of the game is part of the launcher.
    static class RealArt
    {
        public const string Key = "GT5_LAUNCHER_ART";
        static Hub hub;
        public static void Of(Hub a) { hub = a; }
        public static bool Can { get { return hub != null && GamePics.Any(hub.P); } }
        public static bool On { get { return hub != null && hub.S.Get(Key).Trim() == "game" && GamePics.Any(hub.P); } }

        // card, track, car ("-": the track alone, sharp)
        const string All =
            "autopilot route7 prius_g_09|bumps eiger_dirt_west -|careercard rome s500_63|carstats suzuka_east nsx_r_02|chat topgear lupo_14_02|cockpits nurburgring_GP mp4_12c_10|collections madrid miura_p400_proto_67|" +
            "colours route5_club zonda_r_09|dirt eiger_dirt_east focus_rs_wrc_08|discord cape_ring -|drift tsukuba s15_silvia_specr_aero_02|endurance sarthe2009_night _908_hdi_fap_oreca_10|engineer monza r8_lms_09|engines laguna camaro_ss_69|" +
            "events daytona camaro_ss_10|freecam grandcanyon -|ghostrace trialmt skyline_1500dx_63|ghosts nurburgring gtr_specv_09|glass new_fisco lancer_evo9_gsr_05|grip autumn sls_amg_10|hardcore nurburgring_24h xj13_66|hardmode nurburgring_dtm clk_gtr_race_98|" +
            "hd madrid_short _458_italia_09|headlights route5 rx7_spiritr_a_02|headtrack grandvalley f430_f1_06|highlights deepforest calsonic_gtr_00|hudedit highspeedring au_supra_01|lan indianapolis pdi_racing_kart_100_xx|laps suzuka nsx_r_92|" +
            "livery london _500_f_68|master valencia gtr_concept_lm_01|menus toscana sl500_98|meters monza veyron_16_4_09|music rome countach_lp400_74|newgame tsukuba _500_f_68|onecar assisi delta_hf_integrale_evo_91|parties cape_ring_inner_periphery typ2_t1_sambabus_62|" +
            "partygames cape_ring beetle_20_00|phone hongkong _500_12_lounge_08|photo akasaka zonda_c12s_00|pictures yosemite -|pinkslip seattle challenger_rt_70|playercard montecarlo e_type_coupe_61|profile london spitfire_1500_74|psp grandvalley_east r34_gtr_v2_nur_02|" +
            "races sarthe _787b_91|radar daytona impreza_22b_98|rewind laguna corvette_zr1_09|rivals trialmt mustang_gt_05|seasonal matterhorn golf_gti_76|shuffle apricot copen_activetop_02|sounds sarthe2005 gt40_race_69|split eiger_short lancer_evo10_gsr_premium_07|" +
            "spotter indianapolis eagle_type122_09|steam seattle viper_srt10_coupe_06|sync tahiti_maze ram_1500_hemi_4cab_04|telemetry new_fisco_gt xanavi_nismo_gtr_08|tracks template10 -|traffic hongkong prius_g_touring_03|triple nurburgring_vln -|vertical paris_tarmac db9_06|" +
            "video grandcanyon ford_gt_05|weather suzuka_wet raybrig_nsx_06|feel eiger_long elise_type72_01|tyres new_fisco falken_gtr_nur_04|wheelfeel nurburgring r8_v10_09|season template01 celica_gtr_4ws_91|cup madrid nomado_diablo_gt1_00|racers deepforest castrol_supra_00|" +
            "ranked cape_ring_periphery arta_nsx_06|worldtimes sarthe2009_daynight -|clubs autumn s2000_06|daylight nurburgring_daynight -|licence highspeedring trueno_gt_apex_83|enginesound monza_no_chicane challenger_srt8_08|headphones route5_club r33_gtr_v_97|revs rome miura_p400_proto_67|" +
            "roundtrees deepforest -|racesave nurburgring_24h_daynight gtr_specv_09_ac|classes sarthe r8_race_01|owncar toscana _240sx_silvia_us_96|openroof tahiti_maze copen_detachabletop_02|rules icerace lancer_wrc_03|damage daytona_road impreza_sedan_wrx_sti_10|stdcars apricot supra_rz_97|director hongkong f40_92";
        static Dictionary<string, string[]> of;
        static string[] Row(string id)
        {
            if (of == null) { of = new Dictionary<string, string[]>(StringComparer.Ordinal); foreach (string l in All.Split('|')) { var c = l.Split(' '); of[c[0]] = c; } }
            string[] r; return of.TryGetValue(id, out r) ? r : null;
        }

        // The card's picture, w pixels wide and 9/16 of it high; null: the drawing.
        public static BitmapSource Card(string id, int w)
        {
            var r = Row(id); if (r == null || !On) return null;
            var track = GamePics.Photo(hub.P, r[1]); var car = r[2] == "-" ? null : GamePics.Car(hub.P, r[2]);
            return track == null && car == null ? null : Photo(track, car, w, (int)Math.Round(w * 9 / 16.0));
        }

        // The drawing at the right of a page's band.
        public static BitmapSource Band(string id)
        {
            string track = id == "settings" ? "nurburgring_GP" : id == "save" ? "toscana" : id == "online" ? "cape_ring" : id == "installed" ? "new_fisco" : null, car = id == "settings" ? "lancer_evo9_gsr_05" : id == "save" ? "s500_63" : id == "online" ? "nsx_r_02" : "gtr_07";
            return track == null || !On ? null : Photo(GamePics.Photo(hub.P, track), GamePics.Car(hub.P, car), 1000, 360);
        }
        // The Play page before there is a picture of the player's own race.
        public static BitmapSource Home(string hour)
        {
            if (!On) return null;
            string track = hour == "night" ? "route5" : hour == "morning" ? "matterhorn" : hour == "evening" ? "cape_ring" : "trialmt", car = hour == "night" ? "rx7_spiritr_a_02" : hour == "morning" ? "delta_hf_integrale_evo_91" : hour == "evening" ? "zonda_r_09" : "nsx_r_02";
            var t = GamePics.Photo(hub.P, track); return t == null ? null : Photo(t, GamePics.Car(hub.P, car), 1760, 990, 0.4, 0.72);
        }

        static BitmapSource Photo(BitmapSource track, BitmapSource car, int w, int h) { return Photo(track, car, w, h, 0.74, 0.955); }
        // The track fills it; with a car in front it is out of focus. share: how much of the width the car has; foot: where it stands, from the top.
        public static BitmapSource Photo(BitmapSource track, BitmapSource car, int w, int h, double share, double foot)
        {
            var all = new ContainerVisual(); var far = new DrawingVisual(); RenderOptions.SetBitmapScalingMode(far, BitmapScalingMode.HighQuality);
            double soft = car == null || track == null ? 0 : w / 90.0;
            int W = w, H = h; if (soft > 0) { w = (w + 3) / 4; h = (h + 3) / 4; soft /= 4; }      // out of focus: a quarter of the size shows all of it, and takes a sixteenth of the time
            using (var d = far.RenderOpen())
            {
                if (track == null) d.DrawRectangle(CarLook.Floor, null, new Rect(0, 0, w, h));
                else
                {
                    double s = Math.Max((w + 4 * soft) / track.PixelWidth, (h + 4 * soft) / track.PixelHeight), tw = track.PixelWidth * s, th = track.PixelHeight * s;
                    d.DrawImage(track, new Rect((w - tw) / 2, (h - th) / 2, tw, th));
                }
            }
            if (soft > 0) far.Effect = new BlurEffect { Radius = soft * 2, KernelType = KernelType.Gaussian, RenderingBias = RenderingBias.Quality };
            RenderTargetBitmap back = null; if (soft > 0) { back = new RenderTargetBitmap(w, h, 96, 96, PixelFormats.Pbgra32); back.Render(far); back.Freeze(); w = W; h = H; } else all.Children.Add(far);
            var near = new DrawingVisual(); RenderOptions.SetBitmapScalingMode(near, BitmapScalingMode.HighQuality); all.Children.Add(near);
            using (var d = near.RenderOpen())
            {
                if (back != null) d.DrawImage(back, new Rect(0, 0, w, h));
                var edge = new LinearGradientBrush(Color.FromArgb(0, 0, 0, 0), Color.FromArgb(70, 0, 0, 0), 90); d.DrawRectangle(edge, null, new Rect(0, h * 0.6, w, h * 0.4));
                if (car != null)
                {
                    double cw = w * share, ch = cw * car.PixelHeight / car.PixelWidth; if (ch > h * 0.86) { ch = h * 0.86; cw = ch * car.PixelWidth / car.PixelHeight; }
                    var under = new RadialGradientBrush { RadiusX = 0.5, RadiusY = 0.5 }; under.GradientStops.Add(new GradientStop(Color.FromArgb(190, 0, 0, 0), 0)); under.GradientStops.Add(new GradientStop(Color.FromArgb(150, 0, 0, 0), 0.55)); under.GradientStops.Add(new GradientStop(Color.FromArgb(0, 0, 0, 0), 1));
                    d.DrawEllipse(under, null, new Point(w / 2.0, h * foot - ch * 0.14), cw * 0.5, ch * 0.2);
                    d.DrawImage(Clear(car), new Rect((w - cw) / 2, h * foot - ch, cw, ch));
                }
            }
            var b = new RenderTargetBitmap(w, h, 96, 96, PixelFormats.Pbgra32); b.Render(all); b.Freeze(); return b;
        }
        // The game's photo of a car has a breath of black all over it, for the game's own dark pages: taken off, what is darker (the shadow under it) stays.
        static BitmapSource Clear(BitmapSource car)
        {
            int w = car.PixelWidth, h = car.PixelHeight; var p = new byte[w * h * 4]; car.CopyPixels(p, w * 4, 0);
            int least = Math.Min(Math.Min((int)p[3], (int)p[(w - 1) * 4 + 3]), 90); if (least == 0) least = 8;
            for (int i = 0; i < p.Length; i += 4)
            {
                int a = p[i + 3]; if (a == 255) continue;
                int now = a <= least + 4 ? 0 : (a - least) * 255 / (255 - least);
                for (int k = 0; k < 3; k++) p[i + k] = (byte)(a == 0 ? 0 : p[i + k] * now / a);
                p[i + 3] = (byte)now;
            }
            var r = BitmapSource.Create(w, h, 96, 96, PixelFormats.Pbgra32, null, p, w * 4); r.Freeze(); return r;
        }
    }
}
