// Made by GT5/scripts/settings_gen.py from GT5/config/settings.toml. Change that file, not this one.
// Included by gt5_menu_rows.cpp. Languages: en, zh, es, pt-br, fr, it, de; 0: as in English.

extern "C" int gt5_autopilot_found(void);
extern "C" int gt5_car_detail_found(void);
extern "C" int gt5_car_passes_found(void);
extern "C" int gt5_chasecam_found(void);
extern "C" int gt5_cockpit_steady_found(void);
extern "C" int gt5_endurance_found(void);
extern "C" int gt5_envshadow_found(void);
extern "C" int gt5_freecam_found(void);
extern "C" int gt5_hud_found(void);
extern "C" int gt5_mirror_found(void);
extern "C" int gt5_orbit_found(void);
extern "C" int gt5_outside_fov_found(void);
extern "C" int gt5_passcard_found(void);
extern "C" int gt5_radar_found(void);
extern "C" int gt5_skip_found(void);
extern "C" int gt5_sunglare_found(void);
extern "C" int gt5_telemetry_found(void);
extern "C" int gt5_units_found(void);
extern "C" int gt5_world_detail_found(void);
extern "C" int gt5_world_shadow_found(void);
extern "C" int ps3_display_wide(void);

namespace gt5m {

const char* const k_group_name[][LANGS] = {
    { "Picture", "图像", "Imagen", "Imagem", "Image", "Immagine", "Bild" },
    { "Shadows", "阴影", "Sombras", "Sombras", "Ombres", "Ombre", "Schatten" },
    { "Cars", "车辆", "Coches", "Carros", "Voitures", "Auto", "Autos" },
    { "Track", "赛道", "Circuito", "Pista", "Circuit", "Pista", "Strecke" },
    { "Race", "比赛", "Carrera", "Corrida", "Course", "Gara", "Rennen" },
    { "HUD" },
    { "Camera", "视角", "Cámara", "Câmera", "Caméra", "Visuale", "Kamera" },
    { "Sound", "声音", "Sonido", "Som", "Son", "Audio", "Ton" },
    { "Wheel", "方向盘", "Volante", "Volante", "Volant", "Volante", "Lenkrad" },
    { "Controller", "手柄", "Mando", "Controle", "Manette" },
    { "PC", "电脑" },
};
enum Word { W_GRAPHICS, W_CONTROLS, W_GAME, W_ALL, W_CUSTOM, W_ON, W_OFF, W_0_SCREEN, W_NO_LIMIT, W_KEYBOARD };
const char* const k_word[][LANGS] = {
    { "Graphics", "画面", "Gráficos", "Gráficos", "Graphismes", "Grafica", "Grafik" },
    { "Controls", "控制", "Controles", "Controles", "Commandes", "Comandi", "Steuerung" },
    { "Game", "游戏", "Juego", "Jogo", "Jeu", "Gioco", "Spiel" },
    { "All", "全部", "Todo", "Tudo", "Tout", "Tutto", "Alle" },
    { "Custom", "自定义", "Personalizada", "Personalizada", "Personnalisée", "Personalizzata", "Eigene" },
    { "On", "开", "Sí", "Ligado", "Oui", "Sì", "Ein" },
    { "Off", "关", "No", "Desligado", "Non", "No", "Aus" },
    { "{0} (screen)", "{0}（屏幕）", "{0} (pantalla)", "{0} (tela)", "{0} (écran)", "{0} (schermo)", "{0} (Bildschirm)" },
    { "No limit", "不限", "Sin límite", "Sem limite", "Sans limite", "Senza limite", "Unbegrenzt" },
    { "Keyboard", "键盘", "Teclado", "Teclado", "Clavier", "Tastiera", "Tastatur" },
};

const ListValue k_v0[] = {
    { "", { "Low", "低", "Baja", "Baixa", "Basse", "Bassa", "Niedrig" }, 0, "LD_SHADOWS=standard LD_REFLECTIONS=1 LD_TEX_DETAIL=half PS3_CAR_DETAIL=50 PS3_WORLD_DETAIL=50 PS3_DETAIL_DIST=100 PS3_SHADOW_DIST= PS3_NO_CROWD=1 PS3_CAR_NO_REFLECT=1 GT5_DETAIL= PS3_DRAW_DIST= PS3_SHADOW_CASCADES= PS3_SHADOW_REACH= PS3_SHADOW_RATE= PS3_SHADOW_FAR_RATE= PS3_CAR_NO_SHADOW= PS3_CAR_SHADOW_NEAR= PS3_CAR_SHADOW_DIST= PS3_CAR_SHADOW_FADE= PS3_CAR_SHADOW_ROUGH= PS3_LIGHT_SHADOWS= PS3_TRACK_SHADOWS= PS3_ENVMAP_RATE= PS3_NO_INTERIOR= PS3_WORLD_ROUGHEST= GT5_HEAVY_TRACKS= LD_TEX_FILTER= GT5_LOOK_PIXELS=", false },
    { "", { "Medium", "中", "Media", "Média", "Moyenne", "Media", "Mittel" }, 0, "LD_SHADOWS=standard LD_REFLECTIONS=2 LD_TEX_DETAIL= PS3_CAR_DETAIL= PS3_WORLD_DETAIL= PS3_DETAIL_DIST=100 PS3_SHADOW_DIST= PS3_NO_CROWD= PS3_CAR_NO_REFLECT= GT5_DETAIL= PS3_DRAW_DIST= PS3_SHADOW_CASCADES= PS3_SHADOW_REACH= PS3_SHADOW_RATE= PS3_SHADOW_FAR_RATE= PS3_CAR_NO_SHADOW= PS3_CAR_SHADOW_NEAR= PS3_CAR_SHADOW_DIST= PS3_CAR_SHADOW_FADE= PS3_CAR_SHADOW_ROUGH= PS3_LIGHT_SHADOWS= PS3_TRACK_SHADOWS= PS3_ENVMAP_RATE= PS3_NO_INTERIOR= PS3_WORLD_ROUGHEST= GT5_HEAVY_TRACKS= LD_TEX_FILTER= GT5_LOOK_PIXELS=", false },
    { "", { "High", "高", "Alta", "Alta", "Haute", "Alta", "Hoch" }, 0, "LD_SHADOWS=high LD_REFLECTIONS=4 LD_TEX_DETAIL= PS3_CAR_DETAIL= PS3_WORLD_DETAIL= PS3_DETAIL_DIST=150 PS3_SHADOW_DIST= PS3_NO_CROWD= PS3_CAR_NO_REFLECT= GT5_DETAIL= PS3_DRAW_DIST= PS3_SHADOW_CASCADES= PS3_SHADOW_REACH= PS3_SHADOW_RATE= PS3_SHADOW_FAR_RATE= PS3_CAR_NO_SHADOW= PS3_CAR_SHADOW_NEAR= PS3_CAR_SHADOW_DIST= PS3_CAR_SHADOW_FADE= PS3_CAR_SHADOW_ROUGH= PS3_LIGHT_SHADOWS= PS3_TRACK_SHADOWS= PS3_ENVMAP_RATE= PS3_NO_INTERIOR= PS3_WORLD_ROUGHEST= GT5_HEAVY_TRACKS= LD_TEX_FILTER= GT5_LOOK_PIXELS=", false },
    { "", { "Ultra", "极高" }, 0, "LD_SHADOWS=ultra LD_REFLECTIONS=4 LD_TEX_DETAIL= PS3_CAR_DETAIL= PS3_WORLD_DETAIL= PS3_DETAIL_DIST=200 PS3_SHADOW_DIST= PS3_NO_CROWD= PS3_CAR_NO_REFLECT= GT5_DETAIL= PS3_DRAW_DIST= PS3_SHADOW_CASCADES= PS3_SHADOW_REACH= PS3_SHADOW_RATE= PS3_SHADOW_FAR_RATE= PS3_CAR_NO_SHADOW= PS3_CAR_SHADOW_NEAR= PS3_CAR_SHADOW_DIST= PS3_CAR_SHADOW_FADE= PS3_CAR_SHADOW_ROUGH= PS3_LIGHT_SHADOWS= PS3_TRACK_SHADOWS= PS3_ENVMAP_RATE= PS3_NO_INTERIOR= PS3_WORLD_ROUGHEST= GT5_HEAVY_TRACKS= LD_TEX_FILTER= GT5_LOOK_PIXELS=", false },
};
const ListValue k_v2[] = {
    { "|smaa|off|0|fxaa|msaa4", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "dlaa", { "DLAA" }, "rtx", 0, false },
    { "dlss_q", { "DLSS Quality", "DLSS 质量", "DLSS Calidad", "DLSS Qualidade", "DLSS Qualité", "DLSS Qualità", "DLSS Qualität" }, "rtx", 0, false },
    { "dlss_b", { "DLSS Balanced", "DLSS 平衡", "DLSS Equilibrado", "DLSS Equilibrado", "DLSS Équilibré", "DLSS Bilanciato", "DLSS Ausgewogen" }, "rtx", 0, false },
    { "dlss_p", { "DLSS Performance", "DLSS 性能", "DLSS Rendimiento", "DLSS Desempenho", 0, "DLSS Prestazioni", "DLSS Leistung" }, "rtx", 0, false },
    { "dlss_u", { "DLSS Ultra Performance", "DLSS 超级性能", "DLSS Ultrarrendimiento", "DLSS Ultradesempenho", "DLSS Ultra-performance", "DLSS Ultra prestazioni", "DLSS Ultra-Leistung" }, "rtx", 0, false },
    { "dlss_c", { "DLSS" }, 0, 0, true },
    { "fsr_aa", { "FSR Native", "FSR 原生", "FSR Nativo", "FSR Nativo", "FSR Natif", "FSR Nativo", "FSR Nativ" }, "fsr !rtx", 0, false },
    { "fsr_q", { "FSR Quality", "FSR 质量", "FSR Calidad", "FSR Qualidade", "FSR Qualité", "FSR Qualità", "FSR Qualität" }, "fsr !rtx", 0, false },
    { "fsr_b", { "FSR Balanced", "FSR 平衡", "FSR Equilibrado", "FSR Equilibrado", "FSR Équilibré", "FSR Bilanciato", "FSR Ausgewogen" }, "fsr !rtx", 0, false },
    { "fsr_p", { "FSR Performance", "FSR 性能", "FSR Rendimiento", "FSR Desempenho", 0, "FSR Prestazioni", "FSR Leistung" }, "fsr !rtx", 0, false },
};
const ListValue k_v4[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, "LD_FRAMEGEN=|0 LD_FRAMEGEN_MULT=|2|3|4", false },
    { "", { "2x" }, 0, "LD_FRAMEGEN=1 LD_FRAMEGEN_MULT=|2", false },
    { "", { "3x" }, "fg3", "LD_FRAMEGEN=1 LD_FRAMEGEN_MULT=3", false },
    { "", { "4x" }, "fg4", "LD_FRAMEGEN=1 LD_FRAMEGEN_MULT=4", false },
    { "", { "2x" }, "!fg3", "LD_FRAMEGEN=1 LD_FRAMEGEN_MULT=3|4", true },
    { "", { "3x" }, "fg3 !fg4", "LD_FRAMEGEN=1 LD_FRAMEGEN_MULT=4", true },
    { "", { "Replays", "回放", "Repeticiones", 0, 0, "Replay", "Wiederholungen" }, 0, "LD_FRAMEGEN=replay LD_FRAMEGEN_MULT=|2|3|4", true },
};
const ListValue k_v6[] = {
    { "borderless", { "Fullscreen", "全屏", "Pantalla completa", "Tela cheia", "Plein écran", "Schermo intero", "Vollbild" }, 0, 0, false },
    { "windowed", { "Window", "窗口", "Ventana", "Janela", "Fenêtre", "Finestra", "Fenster" }, 0, 0, false },
    { "max", { "Maximised", "最大化", "Maximizada", "Maximizada", "Agrandie", "Ingrandita", "Maximiert" }, 0, 0, true },
};
const ListValue k_v8[] = {
    { "|0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "1", { "FPS" }, 0, 0, false },
    { "2", { "Details", "详细", "Detalles", "Detalhes", "Détails", "Dettagli" }, 0, 0, false },
};
const ListValue k_v10[] = {
    { "", { "Gears", "换挡", "Marchas", "Marchas", "Vitesses", "Marce", "Gänge" }, 0, 0, false },
    { "drive", { "Throttle and brake", "油门和刹车", "Acelerador y freno", "Acelerador e freio", "Accélérateur et frein", "Acceleratore e freno", "Gas und Bremse" }, 0, 0, false },
};
const ListValue k_v11[] = {
    { "", { "PlayStation" }, 0, 0, false },
    { "xbox", { "Xbox" }, 0, 0, false },
    { "keys", { "Keyboard", "键盘", "Teclado", "Teclado", "Clavier", "Tastiera", "Tastatur" }, 0, 0, false },
    { "auto", { "Automatic", "自动", "Automático", "Automático", "Automatique", "Automatico", "Automatisch" }, 0, 0, true },
};
const ListValue k_v19[] = {
    { "", { "mph, hp" }, "lang=en|en-gb", "GT5_UNIT_SPEED=|mph GT5_UNIT_POWER=|hp GT5_UNIT_TORQUE=|ftlb", false },
    { "", { "km/h, kW" }, "lang=de", "GT5_UNIT_SPEED=|kmh GT5_UNIT_POWER=|kw GT5_UNIT_TORQUE=|nm", false },
    { "", { "km/h, PS", 0, 0, 0, "km/h, ch", "km/h, CV" }, "!lang=en|en-gb|de", "GT5_UNIT_SPEED=|kmh GT5_UNIT_POWER=|ps|cv|ch GT5_UNIT_TORQUE=|kgfm", false },
    { "", { "km/h, PS", 0, 0, 0, "km/h, ch", "km/h, CV" }, "lang=en|en-gb|de", "GT5_UNIT_SPEED=kmh GT5_UNIT_POWER=ps|cv|ch GT5_UNIT_TORQUE=kgfm", false },
    { "", { "km/h, kW" }, "!lang=de", "GT5_UNIT_SPEED=kmh GT5_UNIT_POWER=kw GT5_UNIT_TORQUE=nm", false },
    { "", { "mph, hp" }, "!lang=en|en-gb", "GT5_UNIT_SPEED=mph GT5_UNIT_POWER=hp GT5_UNIT_TORQUE=ftlb", false },
};
const ListValue k_v22[] = {
    { "-10", { "-10°" }, 0, "PS3_COCKPIT_FOV=-10", false },
    { "-5", { "-5°" }, 0, "PS3_COCKPIT_FOV=-5", false },
    { "|0", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, "PS3_COCKPIT_FOV=", false },
    { "5", { "+5°" }, 0, "PS3_COCKPIT_FOV=5", false },
    { "10", { "+10°" }, 0, "PS3_COCKPIT_FOV=10", false },
    { "15", { "+15°" }, 0, "PS3_COCKPIT_FOV=15", false },
    { "20", { "+20°" }, 0, "PS3_COCKPIT_FOV=20", false },
    { "25", { "+25°" }, 0, "PS3_COCKPIT_FOV=25", false },
    { "30", { "+30°" }, 0, "PS3_COCKPIT_FOV=30", false },
    { "40", { "+40°" }, 0, "PS3_COCKPIT_FOV=40", false },
};
const ListValue k_v23[] = {
    { "50", { "50 %" }, 0, 0, false },
    { "60", { "60 %" }, 0, 0, false },
    { "70", { "70 %" }, 0, 0, false },
    { "80", { "80 %" }, 0, 0, false },
    { "90", { "90 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
    { "110", { "110 %" }, 0, 0, false },
    { "125", { "125 %" }, 0, 0, false },
    { "150", { "150 %" }, 0, 0, false },
    { "200", { "200 %" }, 0, 0, false },
};
const ListValue k_v24[] = {
    { "once", { "Once", "一次", "Una vez", "Uma vez", "Une fois", "Una volta", "Einmal" }, 0, 0, false },
    { "", { "Always", "始终", "Siempre", "Sempre", "Toujours", "Sempre", "Immer" }, 0, 0, false },
    { "1", { "Never", "从不", "Nunca", "Nunca", "Jamais", "Mai", "Nie" }, 0, 0, false },
};
const ListValue k_v25[] = {
    { "|gt5", { "Full", "完整", "Completo", "Completo", "Complet", "Completo", "Vollständig" }, 0, 0, false },
    { "clean", { "No driver list", "无车手列表", "Sin lista de pilotos", "Sem lista de pilotos", "Sans liste des pilotes", "Senza elenco piloti", "Ohne Fahrerliste" }, 0, 0, false },
    { "photo", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "corner", { "Corner meter", "仪表在角落", "Velocímetro en la esquina", "Velocímetro no canto", "Compteur dans le coin", "Tachimetro nell'angolo", "Tacho in der Ecke" }, 0, 0, true },
    { "widecentre", { "Centred", "居中", "Centrado", "Centralizado", "Centré", "Centrato", "Mittig" }, 0, 0, true },
};
const ListValue k_v26[] = {
    { "|smaa|fxaa|msaa4", { "SMAA" }, 0, 0, false },
    { "off|0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
};
const ListValue k_v27[] = {
    { "1", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "2", { "2x" }, 0, 0, false },
    { "4", { "4x" }, 0, 0, false },
    { "8", { "8x" }, 0, 0, false },
    { "|16", { "16x" }, 0, 0, false },
};
const ListValue k_v28[] = {
    { "quarter", { "Low", "低", "Baja", "Baixa", "Basse", "Bassa", "Niedrig" }, 0, 0, false },
    { "half", { "Medium", "中", "Media", "Média", "Moyenne", "Media", "Mittel" }, 0, 0, false },
    { "", { "High", "高", "Alta", "Alta", "Haute", "Alta", "Hoch" }, 0, 0, false },
    { "eighth", { "Very low", "很低", "Muy baja", "Muito baixa", "Très basse", "Molto bassa", "Sehr niedrig" }, 0, 0, true },
};
const ListValue k_v31[] = {
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "vivid", { "Vivid", "鲜艳", "Vivo", "Vivo", "Vif", "Vivido", "Kräftig" }, 0, 0, false },
    { "warm", { "Warm", "暖色", "Cálido", "Quente", "Chaud", "Caldo" }, 0, 0, false },
    { "cool", { "Cool", "冷色", "Frío", "Frio", "Froid", "Freddo", "Kühl" }, 0, 0, false },
    { "soft", { "Soft", "柔和", "Suave", "Suave", "Doux", "Morbido", "Weich" }, 0, 0, false },
    { "mono", { "Black and white", "黑白", "Blanco y negro", "Preto e branco", "Noir et blanc", "Bianco e nero", "Schwarzweiß" }, 0, 0, false },
    { "film", { "Film", "胶片", "Cine", "Filme", 0, "Pellicola" }, 0, 0, false },
    { "dramatic", { "Dramatic", "浓烈", "Dramático", "Dramático", "Dramatique", "Drammatico", "Dramatisch" }, 0, 0, false },
    { "faded", { "Faded", "褪色", "Desvaído", "Desbotado", "Délavé", "Sbiadito", "Verblasst" }, 0, 0, false },
    { "vintage", { "Vintage", "复古" }, 0, 0, false },
    { "bleach", { "Bleach bypass", "漂白效果", 0, 0, "Sans blanchiment", 0, "Bleach Bypass" }, 0, 0, false },
};
const ListValue k_v36[] = {
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "30", { "+30 %" }, 0, 0, false },
    { "60", { "+60 %" }, 0, 0, false },
    { "100", { "+100 %" }, 0, 0, false },
};
const ListValue k_v37[] = {
    { "0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "25", { "25 %" }, 0, 0, false },
    { "50", { "50 %" }, 0, 0, false },
    { "75", { "75 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
};
const ListValue k_v38[] = {
    { "standard", { "1024" }, 0, 0, false },
    { "high|2", { "2048" }, 0, 0, false },
    { "ultra|4", { "4096" }, 0, 0, false },
};
const ListValue k_v42[] = {
    { "10", { "10 %" }, 0, 0, false },
    { "20", { "20 %" }, 0, 0, false },
    { "35", { "35 %" }, 0, 0, false },
    { "50", { "50 %" }, 0, 0, false },
    { "70", { "70 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
    { "140", { "140 %" }, 0, 0, false },
    { "200", { "200 %" }, 0, 0, false },
};
const ListValue k_v43[] = {
    { "1", { "Low", "低", "Baja", "Baixa", "Basse", "Bassa", "Niedrig" }, 0, 0, false },
    { "2", { "Medium", "中", "Media", "Média", "Moyenne", "Media", "Mittel" }, 0, 0, false },
    { "4", { "High", "高", "Alta", "Alta", "Haute", "Alta", "Hoch" }, 0, 0, false },
};
const ListValue k_v47[] = {
    { "10", { "10 %" }, 0, 0, false },
    { "20", { "20 %" }, 0, 0, false },
    { "35", { "35 %" }, 0, 0, false },
    { "50", { "50 %" }, 0, 0, false },
    { "70", { "70 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
    { "140", { "140 %" }, 0, 0, false },
    { "200", { "200 %" }, 0, 0, false },
};
const ListValue k_v48[] = {
    { "25", { "25 %" }, 0, 0, false },
    { "50", { "50 %" }, 0, 0, false },
    { "75", { "75 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
};
const ListValue k_v50[] = {
    { "4", { "4" }, 0, 0, false },
    { "6", { "6" }, 0, 0, false },
    { "8", { "8" }, 0, 0, false },
    { "12", { "12" }, 0, 0, false },
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
};
const ListValue k_v51[] = {
    { "1", { "1" }, 0, 0, false },
    { "3", { "3" }, 0, 0, false },
    { "5", { "5" }, 0, 0, false },
    { "x0.5", { "Half", "一半", "Mitad", "Metade", "Moitié", "Metà", "Halb" }, 0, 0, false },
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "x2", { "Double", "两倍", "Doble", "Dobro", 0, "Doppio", "Doppelt" }, 0, 0, false },
};
const ListValue k_v52[] = {
    { "30", { "30 min" }, 0, 0, false },
    { "60", { "1 h" }, 0, 0, false },
    { "120", { "2 h" }, 0, 0, false },
    { "240", { "4 h" }, 0, 0, false },
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
};
const ListValue k_v54[] = {
    { "", { "50 %" }, 0, "GT5_GRIP_COMFORT=50 GT5_GRIP_SPORTS=50 GT5_GRIP_RACING=50", false },
    { "", { "70 %" }, 0, "GT5_GRIP_COMFORT=70 GT5_GRIP_SPORTS=70 GT5_GRIP_RACING=70", false },
    { "", { "80 %" }, 0, "GT5_GRIP_COMFORT=80 GT5_GRIP_SPORTS=80 GT5_GRIP_RACING=80", false },
    { "", { "90 %" }, 0, "GT5_GRIP_COMFORT=90 GT5_GRIP_SPORTS=90 GT5_GRIP_RACING=90", false },
    { "", { "100 %" }, 0, "GT5_GRIP_COMFORT=|100 GT5_GRIP_SPORTS=|100 GT5_GRIP_RACING=|100", false },
    { "", { "110 %" }, 0, "GT5_GRIP_COMFORT=110 GT5_GRIP_SPORTS=110 GT5_GRIP_RACING=110", false },
    { "", { "120 %" }, 0, "GT5_GRIP_COMFORT=120 GT5_GRIP_SPORTS=120 GT5_GRIP_RACING=120", false },
    { "", { "130 %" }, 0, "GT5_GRIP_COMFORT=130 GT5_GRIP_SPORTS=130 GT5_GRIP_RACING=130", false },
    { "", { "140 %" }, 0, "GT5_GRIP_COMFORT=140 GT5_GRIP_SPORTS=140 GT5_GRIP_RACING=140", false },
    { "", { "150 %" }, 0, "GT5_GRIP_COMFORT=150 GT5_GRIP_SPORTS=150 GT5_GRIP_RACING=150", false },
    { "", { "175 %" }, 0, "GT5_GRIP_COMFORT=175 GT5_GRIP_SPORTS=175 GT5_GRIP_RACING=175", false },
    { "", { "200 %" }, 0, "GT5_GRIP_COMFORT=200 GT5_GRIP_SPORTS=200 GT5_GRIP_RACING=200", false },
};
const ListValue k_v55[] = {
    { "", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "dials", { "Round", "圆形", "Redondo", "Redondo", "Rond", "Rotondo", "Rund" }, 0, 0, false },
    { "digital", { "Digital", "数字", 0, 0, "Numérique", "Digitale" }, 0, 0, false },
};
const ListValue k_v56[] = {
    { "", { "16:9" }, 0, 0, false },
    { "half", { "Between", "折中", "Intermedio", "Intermediário", "Intermédiaire", "Intermedia", "Dazwischen" }, 0, 0, false },
    { "1", { "Screen", "屏幕", "Pantalla", "Tela", "Écran", "Schermo", "Bildschirm" }, 0, 0, false },
};
const ListValue k_v64[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "near", { "Near cars", "靠近车辆时", "Cerca de coches", "Perto de carros", "Près des voitures", "Vicino alle auto", "Nahe Autos" }, 0, 0, false },
    { "1", { "On", "开", "Sí", "Ligado", "Oui", "Sì", "Ein" }, 0, 0, false },
};
const ListValue k_v65[] = {
    { "", { "Left", "左侧", "Izquierda", "Esquerda", "Gauche", "Sinistra", "Links" }, 0, "GT5_HUD_RADAR_X= GT5_HUD_RADAR_Y=", false },
    { "right", { "Right", "右侧", "Derecha", "Direita", "Droite", "Destra", "Rechts" }, 0, "GT5_HUD_RADAR_X= GT5_HUD_RADAR_Y=", false },
    { "bottom", { "Bottom", "下方", "Abajo", "Embaixo", "Bas", "In basso", "Unten" }, 0, "GT5_HUD_RADAR_X= GT5_HUD_RADAR_Y=", false },
    { "top", { "Top", "上方", "Arriba", "Em cima", "Haut", "In alto", "Oben" }, 0, "GT5_HUD_RADAR_X= GT5_HUD_RADAR_Y=", false },
    { "custom", { "Custom", "自定义", "Personalizada", "Personalizada", "Personnalisée", "Personalizzata", "Eigene" }, 0, 0, true },
};
const ListValue k_v66[] = {
    { "75", { "75 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
    { "140", { "140 %" }, 0, 0, false },
};
const ListValue k_v67[] = {
    { "-10", { "-10°" }, 0, 0, false },
    { "-5", { "-5°" }, 0, 0, false },
    { "|0", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "5", { "+5°" }, 0, 0, false },
    { "10", { "+10°" }, 0, 0, false },
    { "15", { "+15°" }, 0, 0, false },
    { "20", { "+20°" }, 0, 0, false },
    { "25", { "+25°" }, 0, 0, false },
    { "30", { "+30°" }, 0, 0, false },
    { "40", { "+40°" }, 0, 0, false },
};
const ListValue k_v68[] = {
    { "-30", { "-30 cm" }, 0, 0, false },
    { "-20", { "-20 cm" }, 0, 0, false },
    { "-10", { "-10 cm" }, 0, 0, false },
    { "-5", { "-5 cm" }, 0, 0, false },
    { "|0", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "5", { "+5 cm" }, 0, 0, false },
    { "10", { "+10 cm" }, 0, 0, false },
    { "20", { "+20 cm" }, 0, 0, false },
    { "30", { "+30 cm" }, 0, 0, false },
};
const ListValue k_v69[] = {
    { "-10", { "-10 cm" }, 0, 0, false },
    { "-5", { "-5 cm" }, 0, 0, false },
    { "|0", { "Original", "原版", 0, 0, "D'origine", "Originale" }, 0, 0, false },
    { "5", { "+5 cm" }, 0, 0, false },
    { "10", { "+10 cm" }, 0, 0, false },
};
const ListValue k_v70[] = {
    { "0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "25", { "25 %" }, 0, 0, false },
    { "50", { "50 %" }, 0, 0, false },
    { "75", { "75 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
};
const ListValue k_v72[] = {
    { "|0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "10", { "10°" }, 0, 0, false },
    { "20", { "20°" }, 0, 0, false },
    { "30", { "30°" }, 0, 0, false },
    { "45", { "45°" }, 0, 0, false },
    { "60", { "60°" }, 0, 0, false },
};
const ListValue k_v73[] = {
    { "50", { "50 %" }, 0, 0, false },
    { "60", { "60 %" }, 0, 0, false },
    { "70", { "70 %" }, 0, 0, false },
    { "80", { "80 %" }, 0, 0, false },
    { "90", { "90 %" }, 0, 0, false },
    { "|100", { "100 %" }, 0, 0, false },
    { "110", { "110 %" }, 0, 0, false },
    { "125", { "125 %" }, 0, 0, false },
    { "150", { "150 %" }, 0, 0, false },
    { "200", { "200 %" }, 0, 0, false },
};
const ListValue k_v75[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "1", { "This PC", "本机", "Este PC", "Este PC", "Ce PC", "Questo PC", "Dieser PC" }, 0, 0, false },
    { "2", { "Network", "网络", "Red", "Rede", "Réseau", "Rete", "Netzwerk" }, 0, 0, false },
};
const ListValue k_v77[] = {
    { "|0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "1.4", { "f/1.4" }, 0, 0, false },
    { "2", { "f/2" }, 0, 0, false },
    { "2.8", { "f/2.8" }, 0, 0, false },
    { "4", { "f/4" }, 0, 0, false },
    { "5.6", { "f/5.6" }, 0, 0, false },
    { "8", { "f/8" }, 0, 0, false },
    { "11", { "f/11" }, 0, 0, false },
    { "16", { "f/16" }, 0, 0, false },
};
const ListValue k_v78[] = {
    { "", { "Screen", "屏幕", "Pantalla", "Tela", "Écran", "Schermo", "Bildschirm" }, 0, 0, false },
    { "4:5", { "4:5" }, 0, 0, false },
    { "1:1", { "1:1" }, 0, 0, false },
    { "3:2", { "3:2" }, 0, 0, false },
    { "16:9", { "16:9" }, 0, 0, false },
    { "21:9", { "21:9" }, 0, 0, false },
    { "9:16", { "9:16" }, 0, 0, false },
};
const ListValue k_v79[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "white", { "White", "白色", "Blanco", "Branca", "Blanche", "Bianco", "Weiß" }, 0, 0, false },
    { "black", { "Black", "黑色", "Negro", "Preta", "Noire", "Nero", "Schwarz" }, 0, 0, false },
    { "gallery", { "Wide", "宽", "Ancho", "Larga", "Large", "Largo", "Breit" }, 0, 0, false },
};
const ListValue k_v80[] = {
    { "|2", { "Stereo", "立体声", "Estéreo", "Estéreo", "Stéréo" }, 0, 0, false },
    { "6", { "5.1" }, 0, 0, false },
    { "8", { "7.1" }, 0, 0, false },
};
const ListValue k_v83[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "voice", { "Voice", "语音", "Voz", "Voz", "Voix", "Voce", "Stimme" }, 0, 0, false },
    { "beep", { "Beeps", "提示音", "Pitidos", "Bipes", "Bips", "Bip", "Pieptöne" }, 0, 0, false },
};
const ListValue k_v85[] = {
    { "270", { "270°" }, 0, 0, false },
    { "540", { "540°" }, 0, 0, false },
    { "720", { "720°" }, 0, 0, false },
    { "|900", { "900°" }, 0, 0, false },
    { "1080", { "1080°" }, 0, 0, false },
};
const ListValue k_v88[] = {
    { "", { "Logitech G27" }, 0, 0, false },
    { "dfgt", { "Driving Force GT" }, 0, 0, false },
};
const ListValue k_v91[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "light", { "Light", "轻", "Ligera", "Leve", "Légère", "Leggera", "Leicht" }, 0, 0, false },
    { "strong", { "Strong", "强", "Fuerte", "Forte", "Forte", "Forte", "Stark" }, 0, 0, false },
};
const ListValue k_v95[] = {
    { "|0", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "50", { "Slow", "慢", "Lento", "Lento", "Lent", "Lento", "Langsam" }, 0, 0, false },
    { "100", { "Medium", "中", "Media", "Média", "Moyenne", "Media", "Mittel" }, 0, 0, false },
    { "200", { "Fast", "快", "Rápido", "Rápido", "Rapide", "Veloce", "Schnell" }, 0, 0, false },
};
const ListValue k_v98[] = {
    { "", { "Select + Start" }, 0, 0, false },
    { "l3r3", { "L3 + R3" }, 0, 0, false },
    { "guide", { "PS or Xbox button", "PS 键或 Xbox 键", "Botón PS o Xbox", "Botão PS ou Xbox", "Bouton PS ou Xbox", "Tasto PS o Xbox", "PS- oder Xbox-Taste" }, 0, 0, false },
    { "off", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
};
const ListValue k_v99[] = {
    { "|dx12", { "DirectX 12" }, 0, 0, false },
    { "vulkan", { "Vulkan" }, 0, 0, false },
};
const ListValue k_v100[] = {
    { "", { "Off", "关", "No", "Desligado", "Non", "No", "Aus" }, 0, 0, false },
    { "dirt", { "DiRT Rally" }, 0, 0, false },
    { "outgauge", { "OutGauge" }, 0, 0, false },
    { "gt7", { "Gran Turismo 7" }, 0, 0, false },
};

const ListRow k_rows[] = {
    { "quality", "", P_GRAPHICS, -1, K_CHOICE, S_QUALITY, true, { "Quality", "画质", "Calidad", "Qualidade", "Qualité", "Qualità", "Qualität" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v0, 4 },
    { "resolution", "LD_RES_TARGET", P_GRAPHICS, -1, K_CHOICE, S_RESOLUTIONS, false, { "Resolution", "分辨率", "Resolución", "Resolução", "Résolution", "Risoluzione", "Auflösung" }, 0, 0, "", "", 0, 0, 0, 0, "p", 0, 0 },
    { "upscaling", "LD_AA", P_GRAPHICS, -1, K_CHOICE, S_LIST, false, { "Upscaling", "超分辨率", "Reescalado", 0, "Mise à l'échelle", 0, "Hochskalierung" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v2, 11 },
    { "rate", "GT5_SPEED", P_GRAPHICS, -1, K_CHOICE, S_RATES, true, { "Frame rate", "帧率", "Imágenes por segundo", "Taxa de quadros", "Images par seconde", "Frequenza fotogrammi", "Bildrate" }, 0, 0, "", "", 0, 0, 0, 0, " fps", 0, 0 },
    { "framegen", "", P_GRAPHICS, -1, K_CHOICE, S_LIST, true, { "Frame generation", "帧生成", "Generación de imágenes", "Geração de quadros", "Génération d'images", "Generazione fotogrammi", "Bilderzeugung" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v4, 7 },
    { "vsync", "LD_PRESENT_SYNC", P_GRAPHICS, -1, K_TOGGLE, S_LIST, true, { "V-sync", "垂直同步", "Sincronización vertical", "Sincronização vertical", "Synchro verticale", "Sincronia verticale", "V-Sync" }, 0, 0, "|1|2|3|4", "0", 0, 0, 0, 0, 0, 0, 0 },
    { "window", "GT5_LAUNCH_WINDOW", P_GRAPHICS, -1, K_CHOICE, S_LIST, true, { "Window", "窗口", "Ventana", "Janela", "Fenêtre", "Finestra", "Fenster" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v6, 3 },
    { "monitor", "PS3_MONITOR", P_GRAPHICS, -1, K_CHOICE, S_MONITORS, true, { "Monitor", "显示器", 0, 0, "Écran" }, "monitors2 windows", 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "fps", "GT5_OSD", P_GRAPHICS, -1, K_CHOICE, S_LIST, true, { "FPS counter", "帧率显示", "Contador de FPS", "Contador de FPS", "Compteur de FPS", "Contatore FPS", "FPS-Anzeige" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v8, 3 },
    { "controller", "PS3_WHEEL", P_CONTROLS, -1, K_CHOICE, S_CONTROLLERS, true, { "Controller", "手柄", "Mando", "Controle", "Manette" }, 0, 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "triggers", "PAD_TRIGGERS", P_CONTROLS, -1, K_CHOICE, S_LIST, true, { "Triggers", "扳机键", "Gatillos", "Gatilhos", "Gâchettes", "Grilletti", "Trigger" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v10, 2 },
    { "symbols", "GT5_BUTTON_SYMBOLS", P_CONTROLS, -1, K_CHOICE, S_LIST, true, { "Button symbols", "按键图标", "Símbolos de botones", "Símbolos dos botões", "Symboles des boutons", "Simboli dei tasti", "Tastensymbole" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v11, 4 },
    { "vibration", "PAD_RUMBLE_STRENGTH", P_CONTROLS, -1, K_NUMBER, S_LIST, true, { "Vibration", "振动", "Vibración", "Vibração", 0, "Vibrazione" }, 0, 0, "", "", 0, 200, 10, 100, " %", 0, 0 },
    { "wheel", "", P_CONTROLS, -1, K_ACTION, S_LIST, true, { "Wheel", "方向盘", "Volante", "Volante", "Volant", "Volante", "Lenkrad" }, "wheel !PS3_WHEEL=off|0|no", 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "wheelforce", "PS3_WHEEL_FFB", P_CONTROLS, -1, K_NUMBER, S_LIST, true, { "Wheel force", "方向盘力度", "Fuerza del volante", "Força do volante", "Force du volant", "Forza del volante", "Lenkradkraft" }, "wheel !PS3_WHEEL=off|0|no", 0, "", "", 0, 100, 10, 100, " %", 0, 0 },
    { "keys", "", P_CONTROLS, -1, K_ACTION, S_LIST, true, { "Keyboard keys", "键盘按键", "Teclas", "Teclas", "Touches du clavier", "Tasti", "Tastenbelegung" }, 0, 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_mouse_steer", "PS3_MOUSE_STEER", P_CONTROLS, -1, K_TOGGLE, S_LIST, true, { "Mouse steering", "鼠标转向", "Dirección con ratón", "Direção com mouse", "Direction à la souris", "Sterzo con mouse", "Lenken mit der Maus" }, 0, 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_tilt_steer", "PS3_TILT_STEER", P_CONTROLS, -1, K_TOGGLE, S_LIST, true, { "Tilt steering", "体感转向", "Dirección por inclinación", "Direção por inclinação", "Direction par inclinaison", "Sterzo inclinando", "Lenken durch Neigen" }, "sony", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "language", "PS3_LANG", P_GAME, -1, K_CHOICE, S_LANGUAGES, false, { "Language", "语言", "Idioma", "Idioma", "Langue", "Lingua", "Sprache" }, 0, 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "units", "", P_GAME, -1, K_CHOICE, S_LIST, true, { "Units", "单位", "Unidades", "Unidades", "Unités", "Unità", "Einheiten" }, 0, [] { return (bool)(gt5_units_found()); }, "", "", 0, 0, 0, 0, 0, k_v19, 6 },
    { "gt5_volume", "GT5_VOLUME", P_GAME, -1, K_NUMBER, S_LIST, true, { "Volume", "音量", "Volumen", 0, 0, 0, "Lautstärke" }, 0, 0, "", "", 0, 100, 5, 100, " %", 0, 0 },
    { "music", "GT5_MUSIC", P_GAME, -1, K_TOGGLE, S_LIST, false, { "Music from a folder", "文件夹中的音乐", "Música de una carpeta", "Música de uma pasta", "Musique d'un dossier", "Musica da una cartella", "Musik aus einem Ordner" }, 0, 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "fov", "PS3_OUTSIDE_FOV", P_GAME, -1, K_CHOICE, S_LIST, true, { "Field of view", "视野", "Campo de visión", "Campo de visão", "Champ de vision", "Campo visivo", "Sichtfeld" }, 0, [] { return (bool)(gt5_outside_fov_found()); }, "", "", 0, 0, 0, 0, "°", k_v22, 10 },
    { "ps3_chase_dist", "PS3_CHASE_DIST", P_GAME, -1, K_CHOICE, S_LIST, true, { "Chase camera distance", "追尾视角距离", "Distancia de cámara trasera", "Distância da câmera traseira", "Distance caméra arrière", "Distanza visuale esterna", "Abstand der Verfolgerkamera" }, 0, [] { return (bool)(gt5_chasecam_found()); }, "", "", 0, 0, 0, 0, " %", k_v23, 10 },
    { "movie", "PS3_SKIP_INTRO", P_GAME, -1, K_CHOICE, S_LIST, false, { "Opening movie", "开场影片", "Vídeo de introducción", "Vídeo de abertura", "Vidéo d'introduction", "Filmato iniziale", "Vorspannfilm" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v24, 3 },
    { "hud", "GT5_HUD_THEME", P_GAME, -1, K_CHOICE, S_HUD, true, { "HUD" }, 0, [] { return (bool)(gt5_hud_found()); }, "", "", 0, 0, 0, 0, 0, k_v25, 5 },
    { "antialiasing", "LD_AA", P_ALL, 0, K_CHOICE, S_LIST, false, { "Anti-aliasing", "抗锯齿", "Antialiasing", "Antisserrilhado", "Anticrénelage", "Antialiasing", "Kantenglättung" }, "smaa LD_AA=|smaa|off|0|fxaa|msaa4", 0, "", "", 0, 0, 0, 0, 0, k_v26, 2 },
    { "ld_aniso", "LD_ANISO", P_ALL, 0, K_CHOICE, S_LIST, true, { "Anisotropic filtering", "各向异性过滤", "Filtro anisotrópico", "Filtro anisotrópico", "Filtrage anisotrope", "Filtro anisotropico", "Anisotrope Filterung" }, 0, 0, "", "", 0, 0, 0, 0, "x", k_v27, 5 },
    { "ld_tex_detail", "LD_TEX_DETAIL", P_ALL, 0, K_CHOICE, S_LIST, false, { "Textures", "贴图", "Texturas", "Texturas", 0, "Texture", "Texturen" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v28, 4 },
    { "ld_hdr", "LD_HDR", P_ALL, 0, K_TOGGLE, S_LIST, false, { "HDR" }, "hdr dx12", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ld_hdr_paper", "LD_HDR_PAPER", P_ALL, 0, K_NUMBER, S_LIST, true, { "HDR brightness", "HDR 亮度", "Brillo HDR", "Brilho do HDR", "Luminosité HDR", "Luminosità HDR", "HDR-Helligkeit" }, "hdr dx12 LD_HDR=1", 0, "", "", 80, 500, 10, 200, " nits", 0, 0 },
    { "look", "GT5_LOOK", P_ALL, 0, K_CHOICE, S_LOOKS, true, { "Look", "色彩风格", "Estilo", "Estilo", "Style", "Stile", "Farbstil" }, "LD_FRAMEGEN=|0|replay", 0, "", "", 0, 0, 0, 0, 0, k_v31, 11 },
    { "gt5_look_bright", "GT5_LOOK_BRIGHT", P_ALL, 0, K_NUMBER, S_LIST, true, { "Brightness", "亮度", "Brillo", "Brilho", "Luminosité", "Luminosità", "Helligkeit" }, "LD_FRAMEGEN=|0|replay", 0, "", "", -20, 20, 1, 0, 0, 0, 0 },
    { "gt5_look_contrast", "GT5_LOOK_CONTRAST", P_ALL, 0, K_NUMBER, S_LIST, true, { "Contrast", "对比度", "Contraste", "Contraste", "Contraste", "Contrasto", "Kontrast" }, "LD_FRAMEGEN=|0|replay", 0, "", "", 50, 150, 2, 100, " %", 0, 0 },
    { "gt5_look_colour", "GT5_LOOK_COLOUR", P_ALL, 0, K_NUMBER, S_LIST, true, { "Saturation", "饱和度", "Saturación", "Saturação", 0, "Saturazione", "Sättigung" }, "LD_FRAMEGEN=|0|replay", 0, "", "", 0, 200, 5, 100, " %", 0, 0 },
    { "gt5_look_warm", "GT5_LOOK_WARM", P_ALL, 0, K_NUMBER, S_LIST, true, { "Warmth", "色温", "Calidez", "Temperatura de cor", "Chaleur", "Calore", "Farbwärme" }, "LD_FRAMEGEN=|0|replay", 0, "", "", -20, 20, 1, 0, 0, 0, 0 },
    { "gt5_look_sharpen", "GT5_LOOK_SHARPEN", P_ALL, 0, K_CHOICE, S_LIST, true, { "Sharpness", "锐度", "Nitidez", "Nitidez", "Netteté", "Nitidezza", "Schärfe" }, "LD_FRAMEGEN=|0|replay", 0, "", "", 0, 0, 0, 0, " %", k_v36, 4 },
    { "ps3_sun_glare", "PS3_SUN_GLARE", P_ALL, 0, K_CHOICE, S_LIST, true, { "Sun glare", "阳光眩光", "Deslumbramiento del sol", "Brilho do sol", "Éblouissement du soleil", "Bagliore del sole", "Sonnenblendung" }, 0, [] { return (bool)(gt5_sunglare_found()); }, "", "", 0, 0, 0, 0, " %", k_v37, 5 },
    { "ld_shadows", "LD_SHADOWS", P_ALL, 1, K_CHOICE, S_LIST, true, { "Shadows", "阴影", "Sombras", "Sombras", "Ombres", "Ombre", "Schatten" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v38, 3 },
    { "ps3_car_no_shadow", "PS3_CAR_NO_SHADOW", P_ALL, 1, K_TOGGLE, S_LIST, true, { "Car shadows", "车辆阴影", "Sombras de coches", "Sombras dos carros", "Ombres des voitures", "Ombre delle auto", "Autoschatten" }, 0, [] { return (bool)((gt5_car_passes_found() & 1) != 0); }, "", "1", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_track_shadows", "PS3_TRACK_SHADOWS", P_ALL, 1, K_TOGGLE, S_LIST, true, { "Scenery shadows", "场景阴影", "Sombras del entorno", "Sombras do cenário", "Ombres du décor", "Ombre dello scenario", "Umgebungsschatten" }, 0, [] { return (bool)((gt5_envshadow_found() & 16) != 0); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_light_shadows", "PS3_LIGHT_SHADOWS", P_ALL, 1, K_TOGGLE, S_LIST, true, { "Headlight shadows", "车灯阴影", "Sombras de los faros", "Sombras dos faróis", "Ombres des phares", "Ombre dei fari", "Scheinwerferschatten" }, 0, [] { return (bool)((gt5_world_shadow_found() & 2) != 0); }, "|1|2", "0", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_car_detail", "PS3_CAR_DETAIL", P_ALL, 2, K_CHOICE, S_LIST, true, { "Car detail", "车辆细节", "Detalle de coches", "Detalhe dos carros", "Détail des voitures", "Dettaglio auto", "Autodetails" }, 0, [] { return (bool)(gt5_car_detail_found()); }, "", "", 0, 0, 0, 0, " %", k_v42, 8 },
    { "ld_reflections", "LD_REFLECTIONS", P_ALL, 2, K_CHOICE, S_LIST, true, { "Car reflections", "车身反射", "Reflejos en coches", "Reflexos nos carros", "Reflets des voitures", "Riflessi sulle auto", "Autospiegelungen" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v43, 3 },
    { "ps3_no_mirror", "PS3_NO_MIRROR", P_ALL, 2, K_TOGGLE, S_LIST, true, { "Mirror", "后视镜", "Retrovisor", "Retrovisor", "Rétroviseur", "Specchietto", "Rückspiegel" }, 0, [] { return (bool)(gt5_mirror_found()); }, "", "1", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_no_window_fx", "PS3_NO_WINDOW_FX", P_ALL, 2, K_TOGGLE, S_LIST, true, { "Rain and dirt on glass", "车窗雨滴和污渍", "Lluvia y suciedad en el cristal", "Chuva e sujeira no vidro", "Pluie et saleté sur la vitre", "Pioggia e sporco sul vetro", "Regen und Schmutz auf Glas" }, 0, [] { return (bool)((gt5_skip_found() & 2) != 0); }, "", "1", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_std_cockpit", "GT5_STD_COCKPIT", P_ALL, 2, K_TOGGLE, S_LIST, false, { "Standard car cockpits", "标准车驾驶舱", "Interiores de coches estándar", "Cockpits dos carros padrão", "Cockpits des voitures standard", "Abitacoli delle auto standard", "Cockpits der Standardautos" }, 0, 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_world_detail", "PS3_WORLD_DETAIL", P_ALL, 3, K_CHOICE, S_LIST, true, { "Track detail", "赛道细节", "Detalle del circuito", "Detalhe da pista", "Détail du circuit", "Dettaglio pista", "Streckendetails" }, 0, [] { return (bool)(gt5_world_detail_found()); }, "", "", 0, 0, 0, 0, " %", k_v47, 8 },
    { "ps3_draw_dist", "PS3_DRAW_DIST", P_ALL, 3, K_CHOICE, S_LIST, true, { "View distance", "可视距离", "Distancia de visión", "Distância de visão", "Distance de vue", "Distanza visiva", "Sichtweite" }, 0, [] { return (bool)(gt5_world_detail_found()); }, "", "", 0, 0, 0, 0, " %", k_v48, 4 },
    { "ps3_no_crowd", "PS3_NO_CROWD", P_ALL, 3, K_TOGGLE, S_LIST, true, { "Spectators", "观众", "Espectadores", "Espectadores", "Spectateurs", "Spettatori", "Zuschauer" }, 0, [] { return (bool)((gt5_skip_found() & 1) != 0); }, "", "1", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_race_cars", "PS3_RACE_CARS", P_ALL, 4, K_CHOICE, S_LIST, true, { "Cars in a race", "比赛车辆数", "Coches por carrera", "Carros por corrida", "Voitures par course", "Auto in gara", "Autos im Rennen" }, 0, [] { return (bool)(gt5_car_detail_found()); }, "", "", 0, 0, 0, 0, 0, k_v50, 5 },
    { "gt5_race_laps", "GT5_RACE_LAPS", P_ALL, 4, K_CHOICE, S_LIST, true, { "Laps in a race", "比赛圈数", "Vueltas por carrera", "Voltas por corrida", "Tours par course", "Giri per gara", "Runden im Rennen" }, 0, [] { return (bool)(gt5_endurance_found()); }, "", "", 0, 0, 0, 0, 0, k_v51, 6 },
    { "gt5_endurance", "GT5_ENDURANCE", P_ALL, 4, K_CHOICE, S_LIST, true, { "Endurance length", "耐力赛时长", "Duración de resistencia", "Duração das de resistência", "Durée des courses d'endurance", "Durata gare endurance", "Dauer der Langstrecken" }, 0, [] { return (bool)(gt5_endurance_found()); }, "", "", 0, 0, 0, 0, " min", k_v52, 5 },
    { "gt5_autopilot", "GT5_AUTOPILOT", P_ALL, 4, K_TOGGLE, S_LIST, true, { "Autopilot", "自动驾驶", "Piloto automático", "Piloto automático", "Pilote automatique", "Pilota automatico" }, 0, [] { return (bool)(gt5_autopilot_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "grip", "", P_ALL, 4, K_CHOICE, S_LIST, false, { "Tyre grip", "轮胎抓地力", "Agarre de neumáticos", "Aderência dos pneus", "Adhérence des pneus", "Aderenza gomme", "Reifenhaftung" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v54, 12 },
    { "gt5_hud_meter", "GT5_HUD_METER", P_ALL, 5, K_CHOICE, S_LIST, true, { "Speedometer", "车速表", "Velocímetro", "Velocímetro", "Compteur de vitesse", "Tachimetro", "Tacho" }, "!GT5_HUD_THEME=photo", [] { return (bool)((gt5_hud_found() & 1) != 0); }, "", "", 0, 0, 0, 0, 0, k_v55, 3 },
    { "gt5_hud_wide", "GT5_HUD_WIDE", P_ALL, 5, K_CHOICE, S_LIST, true, { "HUD width", "HUD 宽度", "Ancho del HUD", "Largura do HUD", "Largeur du HUD", "Larghezza HUD", "HUD-Breite" }, "wide !GT5_HUD_THEME=photo", [] { return (bool)((gt5_hud_found() & 2) != 0 && ps3_display_wide() > 0); }, "", "", 0, 0, 0, 0, 0, k_v56, 3 },
    { "hudedit", "", P_ALL, 5, K_ACTION, S_LIST, true, { "Move HUD parts", "移动 HUD 部件", "Mover partes del HUD", "Mover partes do HUD", "Déplacer le HUD", "Sposta parti HUD", "HUD anordnen" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_hud_found()); }, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_inputs", "GT5_HUD_INPUTS", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Pedals and steering", "踏板和转向", "Pedales y dirección", "Pedais e direção", "Pédales et direction", "Pedali e sterzo", "Pedale und Lenkung" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_telemetry_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_delta", "GT5_HUD_DELTA", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Lap time difference", "单圈时间差", "Diferencia por vuelta", "Diferença por volta", "Écart au tour", "Distacco sul giro", "Rundenzeitdifferenz" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_telemetry_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_sectors", "GT5_HUD_SECTORS", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Sector times", "分段时间", "Tiempos por sector", "Tempos por setor", "Temps par secteur", "Tempi per settore", "Sektorzeiten" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_telemetry_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_fuel", "GT5_HUD_FUEL", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Fuel per lap", "每圈油耗", "Combustible por vuelta", "Combustível por volta", "Carburant par tour", "Carburante per giro", "Verbrauch pro Runde" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_telemetry_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_overtake", "GT5_HUD_OVERTAKE", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Names of overtaken cars", "被超车辆的名称", "Nombre de coches adelantados", "Nomes dos carros ultrapassados", "Noms des voitures doublées", "Nomi delle auto superate", "Namen überholter Autos" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_passcard_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_hud_drift", "GT5_HUD_DRIFT", P_ALL, 5, K_TOGGLE, S_LIST, true, { "Drift score", "漂移得分", "Puntos de derrape", "Pontos de drift", "Score de drift", "Punteggio drift", "Driftpunkte" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_telemetry_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "radar", "GT5_HUD_RADAR", P_ALL, 5, K_CHOICE, S_LIST, true, { "Radar", "雷达" }, "!GT5_HUD_THEME=photo", [] { return (bool)(gt5_radar_found()); }, "", "", 0, 0, 0, 0, 0, k_v64, 3 },
    { "gt5_hud_radar_pos", "GT5_HUD_RADAR_POS", P_ALL, 5, K_CHOICE, S_LIST, true, { "Radar position", "雷达位置", "Posición del radar", "Posição do radar", "Position du radar", "Posizione radar", "Radarposition" }, "!GT5_HUD_RADAR= !GT5_HUD_THEME=photo", [] { return (bool)(gt5_radar_found()); }, "", "", 0, 0, 0, 0, 0, k_v65, 5 },
    { "gt5_hud_radar_size", "GT5_HUD_RADAR_SIZE", P_ALL, 5, K_CHOICE, S_LIST, true, { "Radar size", "雷达大小", "Tamaño del radar", "Tamanho do radar", "Taille du radar", "Dimensione radar", "Radargröße" }, "!GT5_HUD_RADAR= !GT5_HUD_THEME=photo", [] { return (bool)(gt5_radar_found()); }, "", "", 0, 0, 0, 0, " %", k_v66, 3 },
    { "ps3_cockpit_fov", "PS3_COCKPIT_FOV", P_ALL, 6, K_CHOICE, S_LIST, true, { "Cockpit field of view", "车内视野", "Campo de visión interior", "Campo de visão interno", "Champ de vision cockpit", "Campo visivo abitacolo", "Sichtfeld im Cockpit" }, 0, 0, "", "", 0, 0, 0, 0, "°", k_v67, 10 },
    { "ps3_cockpit_seat", "PS3_COCKPIT_SEAT", P_ALL, 6, K_CHOICE, S_LIST, true, { "Seat position", "座椅前后", "Posición del asiento", "Posição do banco", "Position du siège", "Posizione sedile", "Sitzposition" }, 0, 0, "", "", 0, 0, 0, 0, " cm", k_v68, 9 },
    { "ps3_cockpit_height", "PS3_COCKPIT_HEIGHT", P_ALL, 6, K_CHOICE, S_LIST, true, { "Seat height", "座椅高度", "Altura del asiento", "Altura do banco", "Hauteur du siège", "Altezza sedile", "Sitzhöhe" }, 0, 0, "", "", 0, 0, 0, 0, " cm", k_v69, 5 },
    { "ps3_cockpit_head", "PS3_COCKPIT_HEAD", P_ALL, 6, K_CHOICE, S_LIST, true, { "Head movement", "头部晃动", "Movimiento de cabeza", "Movimento da cabeça", "Mouvement de la tête", "Movimento della testa", "Kopfbewegung" }, 0, [] { return (bool)(gt5_cockpit_steady_found()); }, "", "", 0, 0, 0, 0, " %", k_v70, 5 },
    { "ps3_cockpit_level", "PS3_COCKPIT_LEVEL", P_ALL, 6, K_TOGGLE, S_LIST, true, { "Level horizon", "保持地平线水平", "Horizonte nivelado", "Horizonte nivelado", "Horizon stable", "Orizzonte livellato", "Gerader Horizont" }, 0, [] { return (bool)(gt5_cockpit_steady_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_cockpit_look", "PS3_COCKPIT_LOOK", P_ALL, 6, K_CHOICE, S_LIST, true, { "Look into turns", "看向弯道", "Mirar hacia la curva", "Olhar para a curva", "Regard dans les virages", "Sguardo in curva", "Blick in die Kurve" }, 0, [] { return (bool)(gt5_cockpit_steady_found()); }, "", "", 0, 0, 0, 0, "°", k_v72, 6 },
    { "ps3_chase_height", "PS3_CHASE_HEIGHT", P_ALL, 6, K_CHOICE, S_LIST, true, { "Chase camera height", "追尾视角高度", "Altura de cámara trasera", "Altura da câmera traseira", "Hauteur caméra arrière", "Altezza visuale esterna", "Höhe der Verfolgerkamera" }, 0, [] { return (bool)(gt5_chasecam_found()); }, "", "", 0, 0, 0, 0, " %", k_v73, 10 },
    { "gt5_orbit_cam", "GT5_ORBIT_CAM", P_ALL, 6, K_TOGGLE, S_LIST, true, { "Right stick looks around", "右摇杆环顾", "Mirar con stick derecho", "Olhar com direcional direito", "Regarder au stick droit", "Guarda con levetta destra", "Umsehen mit rechtem Stick" }, 0, [] { return (bool)(gt5_orbit_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_headtrack", "PS3_HEADTRACK", P_ALL, 6, K_CHOICE, S_LIST, true, { "Head tracking", "头部追踪", "Seguimiento de cabeza", "Rastreio de cabeça", "Suivi de la tête", "Tracciamento testa", "Kopfverfolgung" }, 0, [] { return (bool)(gt5_cockpit_steady_found()); }, "", "", 0, 0, 0, 0, 0, k_v75, 3 },
    { "gt5_freecam", "GT5_FREECAM", P_ALL, 6, K_TOGGLE, S_LIST, true, { "Free camera", "自由视角", "Cámara libre", "Câmera livre", "Caméra libre", "Visuale libera", "Freie Kamera" }, 0, [] { return (bool)(gt5_freecam_found()); }, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_photo_aperture", "GT5_PHOTO_APERTURE", P_ALL, 6, K_CHOICE, S_LIST, true, { "Photo aperture", "照片光圈", "Apertura de foto", "Abertura da foto", "Ouverture photo", "Apertura foto", "Fotoblende" }, "dx12 GT5_FREECAM=1", [] { return (bool)(gt5_freecam_found()); }, "", "", 0, 0, 0, 0, 0, k_v77, 9 },
    { "gt5_photo_crop", "GT5_PHOTO_CROP", P_ALL, 6, K_CHOICE, S_LIST, true, { "Photo shape", "照片比例", "Formato de foto", "Formato da foto", "Format photo", "Formato foto", "Fotoformat" }, "dx12 GT5_FREECAM=1", [] { return (bool)(gt5_freecam_found()); }, "", "", 0, 0, 0, 0, 0, k_v78, 7 },
    { "gt5_photo_border", "GT5_PHOTO_BORDER", P_ALL, 6, K_CHOICE, S_LIST, true, { "Photo border", "照片边框", "Borde de foto", "Borda da foto", "Bordure photo", "Bordo foto", "Fotorahmen" }, "dx12 GT5_FREECAM=1", [] { return (bool)(gt5_freecam_found()); }, "", "", 0, 0, 0, 0, 0, k_v79, 4 },
    { "ps3_audio_channels", "PS3_AUDIO_CHANNELS", P_ALL, 7, K_CHOICE, S_LIST, false, { "Speakers", "扬声器", "Altavoces", "Alto-falantes", "Haut-parleurs", "Altoparlanti", "Lautsprecher" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v80, 3 },
    { "gt5_mute_background", "GT5_MUTE_BACKGROUND", P_ALL, 7, K_TOGGLE, S_LIST, true, { "Sound in the background", "后台声音", "Sonido en segundo plano", "Som em segundo plano", "Son en arrière-plan", "Audio in background", "Ton im Hintergrund" }, 0, 0, "|0", "1", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_music_shuffle", "GT5_MUSIC_SHUFFLE", P_ALL, 7, K_TOGGLE, S_LIST, false, { "Shuffle music", "随机播放音乐", "Música aleatoria", "Música aleatória", "Musique aléatoire", "Musica casuale", "Zufällige Musik" }, "GT5_MUSIC=1", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_spotter", "GT5_SPOTTER", P_ALL, 7, K_CHOICE, S_LIST, true, { "Spotter", "语音提示", "Observador", "Observador" }, 0, [] { return (bool)(gt5_radar_found()); }, "", "", 0, 0, 0, 0, 0, k_v83, 3 },
    { "gt5_spotter_volume", "GT5_SPOTTER_VOLUME", P_ALL, 7, K_NUMBER, S_LIST, true, { "Spotter volume", "语音提示音量", "Volumen del observador", "Volume do observador", "Volume du spotter", "Volume spotter", "Spotter-Lautstärke" }, "!GT5_SPOTTER=", [] { return (bool)(gt5_radar_found()); }, "", "", 0, 100, 5, 50, " %", 0, 0 },
    { "ps3_wheel_range", "PS3_WHEEL_RANGE", P_ALL, 8, K_CHOICE, S_LIST, true, { "Wheel rotation", "方向盘转角", "Giro del volante", "Giro do volante", "Rotation du volant", "Rotazione volante", "Lenkradwinkel" }, "wheel !PS3_WHEEL=off|0|no", 0, "", "", 0, 0, 0, 0, "°", k_v85, 5 },
    { "ps3_wheel_ffb_invert", "PS3_WHEEL_FFB_INVERT", P_ALL, 8, K_TOGGLE, S_LIST, true, { "Reverse wheel force", "反转方向盘力", "Invertir fuerza del volante", "Inverter força do volante", "Inverser la force du volant", "Inverti forza volante", "Lenkradkraft umkehren" }, "wheel !PS3_WHEEL=off|0|no", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_wheel_pedal_deadzone", "PS3_WHEEL_PEDAL_DEADZONE", P_ALL, 8, K_NUMBER, S_LIST, true, { "Pedal dead zone", "踏板死区", "Zona muerta de pedales", "Zona morta dos pedais", "Zone morte des pédales", "Zona morta pedali", "Pedal-Totzone" }, "wheel !PS3_WHEEL=off|0|no", 0, "", "", 0, 30, 1, 2, " %", 0, 0 },
    { "ps3_wheel_model", "PS3_WHEEL_MODEL", P_ALL, 8, K_CHOICE, S_LIST, true, { "Wheel type", "方向盘型号", "Tipo de volante", "Tipo de volante", "Type de volant", "Tipo di volante", "Lenkradtyp" }, "wheel !PS3_WHEEL=off|0|no", 0, "", "", 0, 0, 0, 0, 0, k_v88, 2 },
    { "ps3_pad_steer", "PS3_PAD_STEER", P_ALL, 9, K_TOGGLE, S_LIST, true, { "Direct stick steering", "摇杆直接转向", "Dirección directa del stick", "Direção direta no analógico", "Direction directe au stick", "Sterzo diretto levetta", "Direkte Stick-Lenkung" }, 0, 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_pad_steer_lock", "PS3_PAD_STEER_LOCK", P_ALL, 9, K_NUMBER, S_LIST, true, { "Stick steering lock", "摇杆转向幅度", "Giro máximo del stick", "Giro máximo do analógico", "Braquage max du stick", "Sterzata massima levetta", "Lenkeinschlag am Stick" }, "PS3_PAD_STEER=1", 0, "", "", 10, 100, 5, 100, " %", 0, 0 },
    { "pad_ds_triggers", "PAD_DS_TRIGGERS", P_ALL, 9, K_CHOICE, S_LIST, true, { "Trigger resistance", "扳机阻力", "Resistencia de gatillos", "Resistência dos gatilhos", "Résistance des gâchettes", "Resistenza grilletti", "Triggerwiderstand" }, "sony", 0, "", "", 0, 0, 0, 0, 0, k_v91, 3 },
    { "pad_ds_haptics", "PAD_DS_HAPTICS", P_ALL, 9, K_TOGGLE, S_LIST, true, { "DualSense haptics", "DualSense 触觉反馈", "Vibración háptica DualSense", "Resposta tátil DualSense", "Retour haptique DualSense", "Feedback aptico DualSense", "DualSense-Haptik" }, "sony", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "ps3_tilt_steer_angle", "PS3_TILT_STEER_ANGLE", P_ALL, 9, K_NUMBER, S_LIST, true, { "Tilt for full lock", "满舵倾斜角度", "Inclinación máxima", "Inclinação máxima", "Inclinaison maximale", "Inclinazione massima", "Neigung für Vollausschlag" }, "sony PS3_TILT_STEER=1", 0, "", "", 10, 120, 5, 40, "°", 0, 0 },
    { "ps3_mouse_steer_sens", "PS3_MOUSE_STEER_SENS", P_ALL, 9, K_NUMBER, S_LIST, true, { "Mouse sensitivity", "鼠标灵敏度", "Sensibilidad del ratón", "Sensibilidade do mouse", "Sensibilité de la souris", "Sensibilità mouse", "Mausempfindlichkeit" }, "PS3_MOUSE_STEER=1", 0, "", "", 5, 1000, 5, 100, " %", 0, 0 },
    { "ps3_mouse_steer_center", "PS3_MOUSE_STEER_CENTER", P_ALL, 9, K_CHOICE, S_LIST, true, { "Mouse returns to centre", "鼠标自动回正", "Centrado del ratón", "Mouse volta ao centro", "Retour de la souris au centre", "Ritorno al centro del mouse", "Maus kehrt zur Mitte zurück" }, "PS3_MOUSE_STEER=1", 0, "", "", 0, 0, 0, 0, 0, k_v95, 4 },
    { "pad_cursor_clip", "PAD_CURSOR_CLIP", P_ALL, 9, K_TOGGLE, S_LIST, true, { "Keep mouse in window", "鼠标限制在窗口内", "Ratón dentro de la ventana", "Mouse preso na janela", "Souris dans la fenêtre", "Mouse nella finestra", "Maus im Fenster halten" }, "windows", 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "pad_background", "PAD_BACKGROUND", P_ALL, 9, K_TOGGLE, S_LIST, true, { "Controller in the background", "后台使用手柄", "Mando en segundo plano", "Controle em segundo plano", "Manette en arrière-plan", "Controller in background", "Controller im Hintergrund" }, 0, 0, "1", "", 0, 0, 0, 0, 0, 0, 0 },
    { "gt5_menu_pad", "GT5_MENU_PAD", P_ALL, 9, K_CHOICE, S_LIST, true, { "Menu buttons", "菜单按键", "Botones del menú", "Botões do menu", "Boutons du menu", "Tasti del menu", "Menütasten" }, 0, 0, "", "", 0, 0, 0, 0, 0, k_v98, 4 },
    { "renderer", "GT5_RENDERER", P_ALL, 10, K_CHOICE, S_LIST, false, { "Renderer", "渲染器", "Renderizador", "Renderizador", "Moteur de rendu" }, "windows", 0, "", "", 0, 0, 0, 0, 0, k_v99, 2 },
    { "gt5_telemetry", "GT5_TELEMETRY", P_ALL, 10, K_CHOICE, S_LIST, true, { "Telemetry", "遥测", "Telemetría", "Telemetria", "Télémétrie", "Telemetria", "Telemetrie" }, 0, [] { return (bool)(gt5_telemetry_found()); }, "", "", 0, 0, 0, 0, 0, k_v100, 4 },
    { "shot", "", P_ALL, 10, K_ACTION, S_LIST, true, { "Screenshot", "截图", "Captura de pantalla", "Captura de tela", "Capture d'écran", "Cattura schermo", "Bildschirmfoto" }, 0, 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
    { "record", "", P_ALL, 10, K_ACTION, S_LIST, true, { "Record video", "录制视频", "Grabar vídeo", "Gravar vídeo", "Enregistrer une vidéo", "Registra video", "Video aufnehmen" }, 0, 0, "", "", 0, 0, 0, 0, 0, 0, 0 },
};

}  // namespace gt5m
