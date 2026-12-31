"""career_season_data.py: what the racing career (career_season_rules.py) is made of: the classes, the tracks, the drivers, the teams and the
sponsors. Data only. All people, teams and sponsors are invented."""
import career_rivals as people

LANGS = people.LANGS

# ---- the classes, in the order one climbs them
# low, high: PS for each 1000 kg of the cars allowed; mid: what the field is built around, at a player's first season in it; kmh: how fast a lap goes, for the laps;
# minutes: a race at normal length; entry: what a start costs; prize: what a win pays; service: what a race costs the car besides; worn: percent a race takes
# off it; car: what cars cost here (the cheapest, the dearest); wage: a team's money for each race.
CLASSES = {
    "club": {"low": 76, "high": 128, "mid": 96, "kmh": 100, "minutes": 6, "races": 6, "entry": 300, "prize": 3600, "service": 260, "worn": 7,
             "car": (5000, 19000), "wage": 700, "skill": 76},
    "touring": {"low": 165, "high": 312, "mid": 215, "kmh": 128, "minutes": 7, "races": 7, "entry": 1200, "prize": 13000, "service": 900, "worn": 8,
                "car": (24000, 78000), "wage": 2600, "skill": 82},
    "gt": {"low": 388, "high": 478, "mid": 430, "kmh": 158, "minutes": 9, "races": 8, "entry": 3500, "prize": 36000, "service": 2600, "worn": 8,
           "car": (125000, 210000), "wage": 7000, "skill": 86},
    "endurance": {"low": 388, "high": 478, "mid": 435, "kmh": 158, "minutes": 24, "races": 5, "entry": 8000, "prize": 70000, "service": 6500, "worn": 14,
                  "car": (125000, 210000), "wage": 16000, "skill": 88},
    "proto": {"low": 560, "high": 960, "mid": 680, "kmh": 188, "minutes": 10, "races": 7, "entry": 9000, "prize": 80000, "service": 7500, "worn": 9,
              "car": (360000, 620000), "wage": 19000, "skill": 90},
}
ORDER = ("club", "touring", "gt", "endurance", "proto")
UP = {"club": ("touring",), "touring": ("gt",), "gt": ("endurance", "proto"), "endurance": ("proto",), "proto": ("endurance",)}
GUEST = {"club": "touring", "touring": "gt", "gt": "proto", "endurance": "proto", "proto": "club"}      # the race in the middle, in a team's car

CLASS_NAMES = {
    "club": ("Club Cup", "俱乐部杯", "Copa de clubes", "Copa de clubes", "Coupe des clubs", "Coppa dei club", "Clubpokal", "Клубный кубок"),
    "touring": ("Touring Cars", "房车赛", "Turismos", "Turismo", "Voitures de tourisme", "Turismo", "Tourenwagen", "Туринг"),
    "gt": ("GT", "GT 赛", "GT", "GT", "GT", "GT", "GT", "GT"),
    "endurance": ("Endurance", "耐力赛", "Resistencia", "Endurance", "Endurance", "Endurance", "Langstrecke", "Гонки на выносливость"),
    "proto": ("Prototypes", "原型车赛", "Prototipos", "Protótipos", "Prototypes", "Prototipi", "Prototypen", "Прототипы"),
}

POINTS = (20, 16, 13, 11, 9, 7, 6, 5, 4, 3, 2, 1)
PRIZES = (1.0, 0.70, 0.54, 0.43, 0.35, 0.29, 0.25, 0.22, 0.19, 0.17, 0.15, 0.14)      # of a win, by place
FIELD = 12

# ---- the tracks: its label in an event file, km (about: only for the laps), the classes that race there (c t g e p), what its seasons may end with
# (a capital letter: this class's last race), "wet": it rains, "night": lamps on, "dusk": day turns to night in a long race.
TRACKS = {
    "mini": (1.5, "c", ""), "tsukuba": (2.05, "ct", ""), "suzuka_east": (2.24, "ct", ""), "topgear": (2.8, "c", ""), "autumn": (2.95, "ct", ""),
    "grandvalley_east": (2.98, "ctg", ""), "eiger_short": (2.43, "ct", ""), "eiger_short_wet": (2.43, "ct", "wet"), "london": (1.9, "ct", ""),
    "route5_club": (2.4, "ct", "night"), "madrid_short": (2.2, "c", ""), "deepforest": (3.6, "ctg", ""), "laguna": (3.6, "tg", ""),
    "trialmt": (3.98, "Ctgp", ""), "highspeedring": (4.0, "Ctgp", ""), "highspeedring_wet": (4.0, "ctg", "wet"), "route5": (3.78, "tgp", "night"),
    "madrid": (3.4, "tg", ""), "rome": (3.4, "tg", ""), "akasaka": (5.12, "tgp", "night"), "montecarlo": (3.34, "tg", ""),
    "cape_ring_north": (6.0, "tg", ""), "cape_ring_south": (6.0, "tg", ""), "nurburgring_dtm": (3.6, "tg", ""), "grandvalley": (4.94, "CTgep", ""),
    "new_fisco": (4.56, "tgep", ""), "new_fisco_gt": (4.56, "ge", ""), "nurburgring_GP": (5.15, "tgep", ""), "suzuka": (5.8, "TGep", ""),
    "suzuka_wet": (5.8, "tge", "wet"), "monza": (5.79, "TGep", ""), "monza_wet": (5.79, "gp", "wet"), "monza_no_chicane": (5.75, "p", ""),
    "daytona_road": (5.73, "gep", ""), "indianapolis_f1": (4.19, "gep", ""), "nurburgring": (20.8, "TG", ""), "nurburgring_24h": (25.4, "EP", ""),
    "nurburgring_24h_daynight": (25.4, "E", "dusk"), "sarthe2009": (13.65, "eP", ""), "sarthe2009_old": (13.6, "P", ""), "sarthe2009_daynight": (13.65, "E", "dusk"),
}
LETTER = {"club": "c", "touring": "t", "gt": "g", "endurance": "e", "proto": "p"}
SAME = {"suzuka_wet": "suzuka", "monza_wet": "monza", "monza_no_chicane": "monza", "highspeedring_wet": "highspeedring", "eiger_short_wet": "eiger_short",
        "new_fisco_gt": "new_fisco", "sarthe2009_old": "sarthe2009", "sarthe2009_daynight": "sarthe2009", "nurburgring_24h_daynight": "nurburgring_24h",
        "nurburgring": "nurburgring_24h", "nurburgring_dtm": "nurburgring_GP", "madrid_short": "madrid", "route5_club": "route5", "suzuka_east": "suzuka",
        "grandvalley_east": "grandvalley", "cape_ring_south": "cape_ring_north", "mini": "autumn"}      # one of these a season

# ---- the drivers: the twelve of Rivals, by the same numbers, and eighteen more
# talent: against its class, -1 to 1; voice: how it talks (career_season_words.py); the cars it likes as in career_rivals.py.
_TWELVE = {"Nora Vance": (-0.7, "warm"), "Milo Garrick": (-0.5, "dry"), "Ida Brandt": (-0.2, "calm"), "Theo Marsh": (-0.4, "dry"), "Lena Okafor": (0.2, "calm"),
           "Ruben Salt": (-0.3, "loud"), "Petra Lind": (0.3, "dry"), "Owen Thorne": (0.0, "loud"), "Aiko Tani": (0.5, "calm"), "Viktor Hale": (0.6, "loud"),
           "Mara Quill": (0.7, "loud"), "Silas Crane": (0.95, "calm")}
_MORE = [
    ("Jonas Weir", -0.8, "warm", people.SMALL, (1950, 1990)), ("Carla Dune", 0.1, "loud", people.ITALIAN, (1960, 2010)),
    ("Emil Strand", 0.4, "dry", ("Volvo", "SAAB", "Saab", "Audi", "Volkswagen", "BMW"), (1970, 2010)), ("Tess Hollow", -0.1, "warm", people.BRITISH, (1955, 2010)),
    ("Rafa Monte", 0.35, "loud", ("SEAT", "Seat", "Renault", "Peugeot", "Citroën", "Alfa Romeo"), (1970, 2010)), ("Greta Falk", 0.8, "dry", people.GERMAN, (1980, 2010)),
    ("Hugo Blanc", -0.6, "calm", ("Renault", "Peugeot", "Citroën", "Alpine"), (1950, 2010)), ("Yuki Hara", 0.25, "warm", people.TUNERS, (1989, 2010)),
    ("Dario Selva", 0.55, "calm", people.ITALIAN, (1966, 2010)), ("Anton Grau", -0.35, "dry", people.GERMAN, (1950, 1995)),
    ("June Parrish", -0.15, "warm", people.AMERICAN, (1955, 2010)), ("Kofi Adar", 0.65, "warm", ("Honda", "Mazda", "Toyota", "Nissan"), (1985, 2010)),
    ("Elsa Nyberg", 0.45, "calm", ("Subaru", "Mitsubishi", "Volvo", "Audi"), (1985, 2010)), ("Bruno Castell", -0.25, "loud", ("Fiat", "Lancia", "Alfa Romeo", "Abarth"), (1960, 2010)),
    ("Mei Zhou", 0.9, "dry", (), (0, 0)), ("Finn Calder", -0.55, "loud", people.BRITISH + people.SMALL, (1960, 2005)),
    ("Olga Reznik", 0.15, "dry", (), (0, 0)), ("Sam Whitley", -0.9, "warm", ("Suzuki", "Daihatsu", "Honda", "Toyota", "Mazda"), (1980, 2010)),
]
DRIVERS = [{"name": p["name"], "talent": _TWELVE[p["name"]][0], "voice": _TWELVE[p["name"]][1], "brakes": p["brakes"], "corners": p["corners"],
            "makers": p["makers"], "years": p["years"]} for p in people.RIVALS] + \
          [{"name": n, "talent": t, "voice": v, "brakes": (i * 7) % 13 - 6, "corners": (i * 5) % 13 - 6, "makers": m, "years": y}
           for i, (n, t, v, m, y) in enumerate(_MORE)]

# ---- the teams: name, whose cars, the classes it runs, how good it is (1 to 3), its colour
TEAMS = {
    "halden": {"name": "Halden & Sons", "makers": (), "classes": ORDER, "rank": 1, "colour": 0x7A6A52},
    "tanuki": {"name": "Tanuki Garage", "makers": ("Honda", "Mazda", "Suzuki", "Daihatsu", "RE Amemiya", "RE"), "classes": ("club", "touring", "gt"), "rank": 1, "colour": 0x3E7C6B},
    "bluebarn": {"name": "Blue Barn", "makers": people.AMERICAN, "classes": ("touring", "gt", "endurance", "proto"), "rank": 1, "colour": 0x35598C},
    "mistral": {"name": "Atelier Mistral", "makers": ("Renault", "Peugeot", "Citroën", "Alpine", "Pescarolo"), "classes": ("club", "touring", "proto"), "rank": 2, "colour": 0x4C8FC0},
    "kestrel": {"name": "Kestrel Lane", "makers": people.BRITISH + ("Bentley", "McLaren"), "classes": ("club", "touring", "gt", "endurance", "proto"), "rank": 2, "colour": 0x1F5A3C},
    "polar": {"name": "Polar Line", "makers": ("Subaru", "Mitsubishi", "Volvo", "Audi"), "classes": ("touring", "gt", "endurance"), "rank": 2, "colour": 0x7FA6B8},
    "rosso": {"name": "Rosso Nove", "makers": people.ITALIAN + ("Fiat", "Autobianchi"), "classes": ("club", "touring", "gt", "proto"), "rank": 2, "colour": 0xB83324},
    "nordhang": {"name": "Nordhang", "makers": people.GERMAN, "classes": ("touring", "gt", "endurance", "proto"), "rank": 3, "colour": 0x9AA0A8},
    "hoshi": {"name": "Hoshi Works", "makers": ("Nissan", "NISMO", "Toyota", "Lexus", "MINOLTA"), "classes": ("touring", "gt", "endurance", "proto"), "rank": 3, "colour": 0xD9A62E},
    "meridian": {"name": "Meridian", "makers": (), "classes": ("gt", "endurance", "proto"), "rank": 3, "colour": 0x2B2F3A},
}
GOALS = {1: (10, 9, 8), 2: (7, 6, 5), 3: (4, 3, 2)}                    # the place a team asks for, by how good it is; the same team asks for more each year

# ---- the sponsors: name, its colour
SPONSORS = {
    "kettle": ("Kettle Street Tyres", 0x2B2F3A), "brenn": ("Brennwerk Oil", 0xD9A62E), "lind": ("Lindqvist Coffee", 0x6B4A32), "sixpence": ("Sixpence Tools", 0x3E7C6B),
    "orchard": ("Orchard Radio", 0xB83324), "lizard": ("Tin Lizard Cola", 0x4C8FC0), "crane": ("Paper Crane Post", 0xC98A9B), "marlow": ("Marlow Umbrellas", 0x35598C),
    "goose": ("Goose & Ladder", 0x7A6A52), "halo": ("Halo Batteries", 0x8C6FB0), "pasta": ("Moto Pasta", 0xB86B2B), "ostwind": ("Ostwind Shipping", 0x4F6D7A),
}
# What a sponsor can wish for. pay: of a win's prize money in the class.
WISHES = {
    "podium": 1.1, "win": 1.0, "six": 0.8, "row": 0.9, "beat": 0.9, "track": 0.8, "gain": 0.7, "old": 0.7, "rain": 0.8, "table": 1.3,
}
PLACES = {"club": 1, "touring": 2, "gt": 3, "endurance": 3, "proto": 3}      # how many at once
