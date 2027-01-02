#!/usr/bin/env python3
r"""career_licence.py: licence tests and missions of one's own: a car, a track, a time or a place for each medal; to drive, to keep and to share.

    ..\venv\Scripts\python.exe scripts\career_licence.py show
    ..\venv\Scripts\python.exe scripts\career_licence.py keep FILE [--id N]   the licence of a file (JSON as "show" gives it under "whole") into the list
    ..\venv\Scripts\python.exe scripts\career_licence.py start N|--seed N     its tests into the game; those of another one leave it
    ..\venv\Scripts\python.exe scripts\career_licence.py off                  no tests in the game
    ..\venv\Scripts\python.exe scripts\career_licence.py code N               GT5L-..., to send to somebody
    ..\venv\Scripts\python.exe scripts\career_licence.py export N FILE        the same as a small file
    ..\venv\Scripts\python.exe scripts\career_licence.py open CODE|FILE       somebody else's, into the list
    ..\venv\Scripts\python.exe scripts\career_licence.py drop N

A licence is up to eight tests. One asks for a time (alone on the track) or for a place (from the last place on the grid, the others may leave
some seconds earlier). Nobody has to guess the times for the medals: who makes a test drives it, and gold, silver and bronze follow from
their best time. So a licence can be sent to somebody only once all its times were driven, and each of them can be done.

All tests of a licence stand behind the races of the first A-Spec event at once, in cars that are lent, and can be driven as often as one likes.
src\gt5_career.cpp says what a test asks for and what it was worth, and writes it to career\results.txt; the next call here takes the best of it
into the list. A try that broke a rule of its test doesn't count, nor does one the autopilot drove.

GT5\career\licence:  list\N.json (the licences with the best of each test), NN.xml, table.txt, say.txt (those that are in the game).
"""
import argparse
import datetime
import hashlib
import json
import random
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import career_cup as cup                # noqa: E402
import career_race as cr                # noqa: E402
import career_season as cs              # noqa: E402
import career_season_rules as rules     # noqa: E402
import career_season_words as words     # noqa: E402
import race_maker as rm                 # noqa: E402
from career_season_data import DRIVERS, FIELD, LETTER, ORDER, SAME, TRACKS  # noqa: E402

KIND = cr.LICENCE
PREFIX = "GT5L-"
VERSION = 1
MOST = 8                                 # tests: more than that and the game's page gets long
GOALS = ("time", "place")
LIKE = ("same", "near")                  # the others' cars: the same one, or as strong ones
SKILL = {"easy": 66, "normal": 80, "hard": 94}
HOW = {"mild": (105, 110, 120), "fair": (102, 105, 110), "strict": (100, 102, 105)}       # gold, silver, bronze: percent of the time that sets them
LONGEST = 60 * 60 * 1000
FILE_MARK = re.compile(r"GT5L-[0-9A-Za-z\s\-]+")
MEDALS = ("gold", "silver", "bronze")

# en, zh, es, pt-br, fr, it, de, ru (career_season_words.py: LANGS). What the game's card says: a line of its own each.
GOLD = ("Gold", "金牌", "Oro", "Ouro", "Or", "Oro", "Gold", "Золото")
SILVER = ("Silver", "银牌", "Plata", "Prata", "Argent", "Argento", "Silber", "Серебро")
BRONZE = ("Bronze", "铜牌", "Bronce", "Bronze", "Bronze", "Bronzo", "Bronze", "Бронза")
NONE = ("No medal", "没有奖牌", "Sin medalla", "Sem medalha", "Pas de médaille", "Nessuna medaglia", "Keine Medaille", "Без медали")
MAKER = ("Gold, quicker than its maker: {0}", "金牌，比作者更快：{0}", "Oro, más rápido que su autor: {0}", "Ouro, mais rápido que o autor: {0}", "Or, plus vite que son auteur : {0}",
         "Oro, più veloce dell'autore: {0}", "Gold, schneller als wer ihn gemacht hat: {0}", "Золото, быстрее автора: {0}")
FIRST = ("{0}: this sets the medals", "{0}：奖牌时间由此确定", "{0}: con esto se fijan las medallas", "{0}: isto define as medalhas", "{0} : ce temps fixe les médailles", "{0}: questo fissa le medaglie",
         "{0}: das setzt die Medaillen", "{0}: по нему считаются медали")
UNSET = ("No times yet: yours sets the medals", "还没有时间：由你的成绩确定奖牌", "Aún sin tiempos: el tuyo fija las medallas", "Ainda sem tempos: o seu define as medalhas", "Pas encore de temps : le vôtre fixe les médailles",
         "Ancora nessun tempo: il tuo fissa le medaglie", "Noch keine Zeiten: deine setzt die Medaillen", "Времени ещё нет: медали по вашему")
ROAD = ("Off the road: this try doesn't count", "冲出赛道：本次不算", "Fuera de la pista: este intento no cuenta", "Fora da pista: esta tentativa não conta", "Hors de la piste : cet essai ne compte pas",
        "Fuori pista: questo tentativo non conta", "Neben der Strecke: dieser Versuch zählt nicht", "Вылет с трассы: попытка не в счёт")
HIT = ("A hard hit: this try doesn't count", "猛烈碰撞：本次不算", "Un golpe fuerte: este intento no cuenta", "Batida forte: esta tentativa não conta", "Un choc violent : cet essai ne compte pas",
       "Un urto forte: questo tentativo non conta", "Ein harter Stoß: dieser Versuch zählt nicht", "Сильный удар: попытка не в счёт")
BACK = ("Rewound: this try doesn't count", "用了倒带：本次不算", "Rebobinado: este intento no cuenta", "Rebobinado: esta tentativa não conta", "Course rembobinée : cet essai ne compte pas",
        "Riavvolto: questo tentativo non conta", "Zurückgespult: dieser Versuch zählt nicht", "Перемотка назад: попытка не в счёт")
STAY = ("Stay on the road", "不要冲出赛道", "No te salgas de la pista", "Fique na pista", "Restez sur la piste", "Resta in pista", "Bleib auf der Strecke", "Не вылетать с трассы")
CLEAN = ("No hard hits", "不要猛烈碰撞", "Sin golpes fuertes", "Sem batidas fortes", "Pas de choc violent", "Nessun urto forte", "Keine harten Stöße", "Без сильных ударов")


# ------------------------------------------------------------------ what a licence is
def whole(o):
    """Only what is known, within its limits: codes come from anybody."""
    if not isinstance(o, dict):
        raise cr.Fail("This is no licence", "code")
    tests = []
    for x in (o.get("tests") if isinstance(o.get("tests"), list) else [])[:MOST]:
        if not isinstance(x, dict) or not cup.label(x.get("track")) or not cup.label(x.get("car")):
            continue
        t = {"goal": cup.among(x.get("goal"), GOALS, "time"), "car": x["car"], "colour": cup.number(x.get("colour"), 0, 99, 0), "track": x["track"], "laps": cup.number(x.get("laps"), 1, 20, 1),
             "rain": x.get("rain") is True, "time": cup.among(x.get("time"), cup.TIMES, "day"), "roll": x.get("roll") is True, "road": x.get("road") is True, "clean": x.get("clean") is True, "bare": x.get("bare") is True}
        if t["goal"] == "time":
            t["ms"] = cup.number(x.get("ms"), 0, LONGEST, 0)                # who made it drove this, 0: the player's own best is taken
        else:
            n = cup.number(x.get("others"), 1, FIELD - 1, FIELD - 1)
            t.update(others=n, cars=cup.among(x.get("cars"), LIKE, "same"), skill=cup.among(x.get("skill"), SKILL, "normal"), wait=cup.number(x.get("wait"), 0, 60, 0), gold=cup.number(x.get("gold"), 1, n, 1))
        tests.append(t)
    if not tests:
        raise cr.Fail("This licence has no test", "code")
    return {"name": cup.clean(o.get("name")) or "Licence", "how": cup.among(o.get("how"), HOW, "fair"), "tests": tests}


def sign(t):
    """What a test is, in short: a time or a place belongs to it as long as nothing of this changes, in whatever licence it stands."""
    keys = "goal car track laps rain time roll road clean bare" + (" others cars skill wait" if t["goal"] == "place" else "")
    return hashlib.sha1(json.dumps([t[k] for k in keys.split()], separators=(",", ":")).encode("utf-8")).hexdigest()[:12]


def aims(s, t, best=None):
    """(gold, silver, bronze, its maker's time) in milliseconds, or the last places that are worth them; 0: none."""
    if t["goal"] == "place":
        return tuple(t["gold"] + i if t["gold"] + i <= t["others"] else 0 for i in range(3)) + (0,)     # the last place is worth nothing
    ms = t["ms"] or (best or {}).get("ms", 0)
    return tuple(-(-ms * p // 1000) * 10 for p in HOW[s["how"]]) + (t["ms"],)                          # up to the next hundredth


def medal(t, aim, best):
    """What the best of a test is worth, as gt5_career.h: medal has it for one try. "set": the player's own time is what the medals follow from."""
    if t["goal"] == "place":
        pos = (best or {}).get("pos", 0)
        return next((m for m, a in zip(MEDALS, aim) if 0 < pos <= a), "")
    ms = (best or {}).get("ms", 0)
    if not ms:
        return ""
    if not t["ms"]:
        return "set"
    return "maker" if ms < t["ms"] else next((m for m, a in zip(MEDALS, aim) if ms <= a), "")


def encode(s, best):
    """The code: the licence as a short list, packed, with a check over it. Its times are the ones that were driven."""
    rows = []
    for i, t in enumerate(s["tests"], 1):
        flags = sum(1 << k for k, x in enumerate(("rain", "roll", "road", "clean", "bare")) if t[x])
        row = [GOALS.index(t["goal"]), t["car"], t["colour"], t["track"], t["laps"], flags, list(cup.TIMES).index(t["time"])]
        if t["goal"] == "time":
            ms = t["ms"] or best.get(sign(t), {}).get("ms", 0)
            if not ms:
                raise cr.Fail("Drive test %d first: its medals follow from your time" % i, "undriven")
            row.append(ms)
        else:
            row += [t["others"], LIKE.index(t["cars"]), list(SKILL).index(t["skill"]), t["wait"], t["gold"]]
        rows.append(row)
    return cup.pack([s["name"], list(HOW).index(s["how"]), rows], PREFIX, VERSION)


def decode(text):
    if not re.sub(r"[\s\-]", "", text or "").upper().startswith(PREFIX[:-1]):
        raise cr.Fail("The code of a licence starts with GT5L-", "code")
    try:
        name, how, rows = cup.unpack(text, PREFIX, VERSION)
        tests = []
        for x in rows:
            t = {"goal": GOALS[x[0]], "car": x[1], "colour": x[2], "track": x[3], "laps": x[4], "time": list(cup.TIMES)[x[6]]}
            t.update((k, bool(x[5] >> i & 1)) for i, k in enumerate(("rain", "roll", "road", "clean", "bare")))
            if t["goal"] == "time":
                t["ms"] = x[7]
            else:
                t.update(others=x[7], cars=LIKE[x[8]], skill=list(SKILL)[x[9]], wait=x[10], gold=x[11])
            tests.append(t)
        return whole({"name": name, "how": list(HOW)[how], "tests": tests})
    except cr.Fail:
        raise
    except (rm.Fail, cup.zlib.error, ValueError, IndexError, TypeError, KeyError, RecursionError):
        raise cr.Fail("This code is not whole or has a mistake in it: copy it again", "code")


def read(arg):
    """A code, or a file that has one in it or is one of keep's."""
    if re.match(r"\s*GT5L", arg, re.I):
        return decode(arg)
    text = cup.start_of(arg)
    m = FILE_MARK.search(text)
    if m:
        return decode(m.group())
    try:
        return whole(json.loads(text))
    except (ValueError, RecursionError):
        raise cr.Fail("There is no licence in this file", "code")


# ------------------------------------------------------------------ the list
def places(gt5):
    return cr.folder(gt5) / KIND / "list"


def numbers(gt5):
    return sorted(int(f.stem) for f in places(gt5).glob("*.json") if cr.count(f.stem))


def kept(gt5):
    """{number: {"set", "best": {sign: {"ms" or "pos"}}, "gen": the number its tests had in the game last, "signs": which tests those were}}, or
    {"trouble": "newer" (a later version of the port wrote it) or "unread"}: such a file stays as it is. One that another program holds is said."""
    out = {}
    for n in numbers(gt5):
        path = places(gt5) / ("%d.json" % n)
        data = cr.patient(path.read_bytes, path)
        if data is None:
            continue
        try:
            o = json.loads(data.decode("utf-8"))
            if isinstance(o, dict) and type(o.get("version")) is int and o["version"] > VERSION:
                out[n] = {"trouble": "newer"}
                continue
            s, best, gen, signs = whole(o["set"]), o.get("best"), o.get("gen"), o.get("signs")
            good = lambda v: {k: v[k] for k in ("ms", "pos") if type(v.get(k)) is int and 0 < v[k] <= LONGEST} if isinstance(v, dict) else {}
            signs = [x for x in signs if isinstance(x, str)] if isinstance(signs, list) else []
            known = type(gen) is int and 0 < gen <= 0xFFF and 0 < len(signs) <= MOST
            out[n] = {"set": s, "best": {k: good(v) for k, v in best.items() if good(v)} if isinstance(best, dict) else {}, "gen": gen if known else 0, "signs": signs if known else []}
        except (ValueError, KeyError, TypeError, RecursionError, cr.Fail):
            out[n] = {"trouble": "unread"}
    return out


def store(gt5, n, rec):
    rm.write_file(places(gt5) / ("%d.json" % n), (json.dumps(dict(rec, version=VERSION), indent=1, ensure_ascii=False, sort_keys=True) + "\n").encode("utf-8"))


def add(gt5, s):
    n = max(numbers(gt5) + [0]) + 1
    rec = {"set": s, "best": {}, "gen": 0, "signs": []}
    store(gt5, n, rec)
    return n, rec


def settle(gt5, have):
    """What was driven since the last look: the best of each test into the list. The same log may be read as often as one likes."""
    log = {}
    for e in cr.entries(gt5):
        if e["kind"] == KIND and e["end"] and not e["ai"] and not e["fault"]:
            log.setdefault(e["gen"], []).append(e)
    for n, rec in have.items():
        new = {k: dict(v) for k, v in rec.get("best", {}).items()}
        for e in log.get(rec.get("gen"), []):
            if 1 <= e["step"] <= len(rec["signs"]):
                b = new.setdefault(rec["signs"][e["step"] - 1], {})
                for k in ("ms", "pos"):
                    if 0 < e[k] <= LONGEST:
                        b[k] = min(b.get(k, e[k]), e[k])
        new = {k: v for k, v in new.items() if v}
        if "set" in rec and new != rec["best"]:
            rec["best"] = new
            store(gt5, n, rec)


def missing(t, w):
    """What this release of the game doesn't have of a test."""
    return ([rm.track_name(t["track"])] if t["track"] not in w.tracks else []) + ([t["car"]] if t["car"] not in w.cars else [])


# ------------------------------------------------------------------ made up by chance
def idea(w, seed):
    """Six tests with one car, from one rival to a full field. They ask for places only: a time has to be driven by somebody first."""
    r = random.Random("licence/%d" % seed)
    kind = r.choice([k for k in ORDER if w.pools[k]])
    car = r.choice(w.pools[kind])
    may = [t for t in sorted(TRACKS) if t in w.tracks and LETTER[kind] in TRACKS[t][1].lower()] or sorted(w.tracks)
    picked, there = [], set()
    for t in r.sample(may, len(may)):
        if SAME.get(t, t) not in there:
            picked.append(t)
            there.add(SAME.get(t, t))
    wet = lambda t: t in TRACKS and TRACKS[t][2] == "wet"
    dry, tests, colour = [t for t in picked if not wet(t)] or picked, [], rules.colour(w, car, r)
    plan = ((1, 5, 1, "normal", "same", 1), (5, 0, 3, "easy", "same", 1), (11, 0, 6, "normal", "same", 1), (7, 8, 4, "normal", "same", 2), (9, 0, 3, "normal", "near", 1), (11, 0, 1, "hard", "same", 2))
    for i, (others, wait, gold, skill, cars, far) in enumerate(plan):
        rain = next((t for t in picked if wet(t)), None) if i == 4 else None
        t = rain or dry[i % len(dry)]
        km = TRACKS[t][0] if t in TRACKS and isinstance(TRACKS[t][0], (int, float)) else 4.0
        tests.append({"goal": "place", "car": car, "colour": colour, "track": t, "laps": max(1, int(5.0 * far / km + 0.5)), "rain": bool(rain), "time": "day", "others": others, "cars": cars, "skill": skill, "wait": wait, "gold": gold})
    return whole({"name": "%s School" % cup.short_name(w, car), "how": "fair", "tests": tests})


def week(w, many=3):
    n = datetime.date.today().toordinal() // 7
    return [(n * 8 + i, idea(w, n * 8 + i)) for i in range(1, many + 1)]


# ------------------------------------------------------------------ in the game
def field(w, t):
    """[(driver, car, colour, skill)] of the others, the quickest first. Drawn from what the test is: everybody meets the same ones."""
    r = random.Random("field/" + sign(t))
    who = r.sample(range(len(DRIVERS)), t["others"])
    who.sort(key=lambda d: -DRIVERS[d]["talent"] if isinstance(DRIVERS[d].get("talent"), (int, float)) else 0)
    pool = [t["car"]] * t["others"] if t["cars"] == "same" else cup.near(w, t["car"], 26)
    cars = pool if t["cars"] == "same" or len(pool) < t["others"] else sorted(r.sample(pool, t["others"]), key=lambda l: -w.strength(l))
    free, out = [c for c in sorted(w.colours.get(t["car"], ())) if c != t["colour"]], []
    r.shuffle(free)
    for i, d in enumerate(who):
        l = cars[i % len(cars)] if cars else t["car"]
        skill = SKILL[t["skill"]] + 4 - 8 * i // max(1, len(who) - 1)
        out.append((DRIVERS[d], l, free[i % len(free)] if l == t["car"] and free else rules.colour(w, l, r), skill))
    return out


def race_file(w, s, t, best, gen, step):
    others = field(w, t) if t["goal"] == "place" else []
    lines = cr.entry(True, t["car"], colour=t["colour"], wait=t.get("wait", 0))
    for d, l, colour, skill in others:
        lines += cr.entry(False, l, colour=colour, driver=(cr.short(d["name"]), int(rules.mid(skill + d["brakes"], 1, 100)), int(rules.mid(skill + d["corners"], 1, 100))))
    text = cr.event("Test %d" % step, t["track"], t["laps"], [l for _, l, _, _ in others] or [t["car"]], len(others) + 1, SKILL[t.get("skill", "normal")], [0], cr.mark(KIND, gen, step), time=cup.TIMES[t["time"]],
                    entries=lines, grid=tuple(range(1, len(others) + 1)) + (0,), race={"weather": "rain" if t["rain"] else "dry", "clock": 0, "start": "rolling" if t["roll"] else "grid"})
    gold, silver, bronze, _ = aims(s, t, best)

    def put(old, new):
        nonlocal text
        if text.count(old) != 1:
            raise cr.Fail("the test could not be made (%s)" % old, "error")
        text = text.replace(old, new)
    if gold:                                                              # the game shows them beside the race
        put('<eval_condition>\r\n<type value="NONE" />\r\n<gold value="0" />\r\n<silver value="0" />\r\n<bronze value="0" />',
            '<eval_condition>\r\n<type value="%s" />\r\n<gold value="%d" />\r\n<silver value="%d" />\r\n<bronze value="%d" />' % ("TIME" if t["goal"] == "time" else "ORDER", gold, silver, bronze))
    if t["bare"]:                                                         # as the game's own races that forbid them; it greys them in its page
        for k in ("asm", "tcs", "driving_line"):
            put('<%s value="-1" />' % k, '<%s value="0" />' % k)
    return text


def clock(ms):
    return "%d:%02d.%03d" % (ms // 60000, ms // 1000 % 60, ms % 1000)


def say_lines(s, t, best, step, lang):
    """The lines of say.txt for a test. {0} is what was driven, put in by the game."""
    of, (gold, silver, bronze, maker) = (lambda row: words.of(row, lang, "{0}")), aims(s, t, best)
    time = t["goal"] == "time"
    put = clock if time else "P{}".format
    goals = [(of(n), put(a)) for n, a in zip((GOLD, SILVER, BRONZE), (gold, silver, bronze)) if a]
    ask = "   ".join("%s %s" % g for g in goals) or of(UNSET)
    now = "{0}" if time else "P{0}"
    out = {"start": ask, "none": "%s: %s" % (of(NONE), now), "road": of(ROAD), "hit": of(HIT)}
    for i, (m, row) in enumerate(zip(MEDALS, (GOLD, SILVER, BRONZE))):
        if i < len(goals):
            out[m] = "%s: %s" % (of(row), now) + ("   %s: %s" % goals[i - 1] if i else "")
    if goals:
        out["none"] += "   %s: %s" % goals[-1]
    if time:
        out["rewound"] = of(BACK)                                        # gt5_career.h: broken
    if time and not gold:
        out["first"] = of(FIRST)
    if maker:
        out["maker"] = of(MAKER)
    rule = ", ".join(of(x) for x, k in ((STAY, "road"), (CLEAN, "clean")) if t[k])
    name = "%s %d" % (s["name"], step)
    return "".join("%d\t%s\t%s\t%s\n" % (step, k, "%d: %s" % (step, rule) if k == "start" and rule else name, v) for k, v in out.items())


def files(w, rec, gen, lang):
    """{name: text} of what the game reads. A test whose car or track isn't in this game is left out; the others keep their numbers."""
    out, table, said = {}, "", ""
    for i, t in enumerate(rec["set"]["tests"], 1):
        if missing(t, w):
            continue
        best = rec["best"].get(sign(t))
        out["%02d.xml" % i] = race_file(w, rec["set"], t, best, gen, i)
        table += "test %d %s %d %d %d %d %d %d\n" % ((i, t["goal"]) + aims(rec["set"], t, best) + (t["road"], t["clean"]))
        said += say_lines(rec["set"], t, best, i, lang)
    return dict(out, **{"table.txt": table, "say.txt": said}) if out else {}


def new_number(gt5, have):
    """A number of its own whenever other tests go into the game: the log knows them by it."""
    n = max([e["gen"] for e in cr.entries(gt5) if e["kind"] == KIND] + [r.get("gen", 0) for r in have.values()] + [0]) + 1
    if n > 0xFFF:
        raise cr.Fail("GT5\\career\\results.txt is full: delete it to start afresh", "full")
    return n


def into_game(gt5, w, have, n, lang):
    rec = have[n]
    signs = [sign(t) for t in rec["set"]["tests"]]
    gen = rec["gen"] if rec["gen"] and rec["signs"] == signs else new_number(gt5, have)
    out = files(w, rec, gen, lang)
    if not out:
        raise cr.Fail("Not in this release of the game: %s" % ", ".join(x for t in rec["set"]["tests"] for x in missing(t, w)), "tracks")
    if gen != rec["gen"]:
        rec["gen"], rec["signs"] = gen, signs
        store(gt5, n, rec)
    cs.write_files(gt5, KIND, out)
    cr.switch(gt5, KIND, gen, len(signs))


# ------------------------------------------------------------------ what the launcher shows
def test_row(w, s, t, best):
    gold, silver, bronze, maker = aim = aims(s, t, best)
    gone = missing(t, w) if w else []
    row = {k: t[k] for k in t if k not in ("car", "colour", "track", "gold", "ms")}
    row.update(track=rm.track_name(t["track"]), track_label=t["track"], wet=t["rain"], night=t["time"] == "night", car=cs.car_row(w, {"label": t["car"], "colour": t["colour"]}) if w and t["car"] in w.cars else None,
               gold=gold, silver=silver, bronze=bronze, maker=maker, medal=medal(t, aim, best), best=(best or {}).get("ms" if t["goal"] == "time" else "pos", 0), missing=gone)
    return row


def row(w, n, rec, on=0):
    if "trouble" in rec:
        return {"id": n, "trouble": rec["trouble"]}
    s = rec["set"]
    tests = [test_row(w, s, t, rec["best"].get(sign(t))) for t in s["tests"]]
    out = {"id": n, "name": s["name"], "how": s["how"], "on": n == on != 0, "tests": tests, "done": sum(bool(t["medal"]) for t in tests), "whole": s,
           "missing": sorted({x for t in tests for x in t["missing"]}), "undriven": [i for i, t in enumerate(tests, 1) if t["goal"] == "time" and not t["gold"]]}
    worst = [("bronze", "silver", "gold", "set", "maker").index(t["medal"]) for t in tests if t["medal"]]
    if len(worst) == len(tests):                                          # passed: as good as its weakest test
        out["passed"] = ("bronze", "silver", "gold", "gold", "gold")[min(worst)]
    return out


def show(gt5, w, have, on):
    r = {"on": on, "list": [row(w, n, rec, on) for n, rec in have.items()], "ideas": []}
    if w:
        mine = [rec.get("set") for rec in have.values()]
        r["ideas"] = [dict(row(w, 0, {"set": s, "best": {}}), **{"from": seed}) for seed, s in week(w, 3 if have else 6) if s not in mine]
    return r


def act(a):
    gt5, title, lang = Path(a.gt5), a.title_id, cr.lang_of(a.lang)
    if a.what == "off":                                                   # before anything else is looked at: the game's list is the player's own again
        cr.switch(gt5, KIND)
    extra, w = {}, None
    try:
        w = cs.world(gt5, title)
    except cr.Fail as e:
        if e.why != "cars" or a.what not in ("show", "off", "drop", "code", "export"):
            raise
    have, seen = kept(gt5), cr.kinds_on(gt5).get(KIND)
    settle(gt5, have)
    on = next((n for n, rec in have.items() if seen and rec.get("gen") == seen[0]), 0)

    def one():
        n = int(a.n) if cr.count(a.n) else -1
        if n not in have or "set" not in have[n] and a.what != "drop":
            raise cr.Fail("There is no such licence", "none")
        return n
    if a.what == "tracks":
        return {"tracks": [t for t in rm.tracks(gt5, title)[0] if t["label"] in w.tracks]}
    if a.what == "keep":
        n, s = a.id or 0, read(a.n)
        old = have.get(n, {})
        if n and "set" not in old:
            raise cr.Fail("There is no such licence", "none")
        if n:                                                             # a time stays with its test only as long as the test is the same
            was = {sign(t): t["ms"] for t in old["set"]["tests"] if t["goal"] == "time"}
            for t in s["tests"]:
                if t["goal"] == "time":
                    t["ms"] = was.get(sign(t), 0)
            store(gt5, n, dict(old, set=s))
            have[n] = dict(old, set=s)
        else:
            n, have[n] = add(gt5, s)
        extra["id"] = n
    elif a.what == "open":
        s = read(a.n)
        n = next((k for k, rec in have.items() if rec.get("set") == s), 0)
        if not n:
            n, have[n] = add(gt5, s)
        extra["id"] = n
    elif a.what in ("code", "export"):
        n = one()
        extra["code"] = encode(have[n]["set"], have[n]["best"])
        if a.what == "export":
            rm.write_file(Path(a.file), ("%s\r\n%s\r\n" % (have[n]["set"]["name"], extra["code"])).encode("utf-8"))
        return extra
    elif a.what == "drop":
        n = one()
        if have[n].get("trouble") == "newer":
            raise cr.Fail("A newer version of GT5 Recomp wrote this: it stays as it is", "newer")
        if n == on:
            cr.switch(gt5, KIND)
            on = 0
        path = places(gt5) / ("%d.json" % n)
        cr.patient(path.unlink, path)
        del have[n]
    elif a.what == "start":
        tid, version, _, _ = rm.game_info(gt5)
        if tid.startswith("BCAS") and version.startswith("02"):
            raise cr.Fail("Not on this release of the game: it can't be read who wins", "notgame")
        if a.seed:                                                        # one of the week's, kept from now on
            s = idea(w, a.seed)
            on = next((k for k, rec in have.items() if rec.get("set") == s), 0)
            if not on:
                on, have[on] = add(gt5, s)
        else:
            on = one()
        extra["id"] = on
    if on and w:
        try:
            into_game(gt5, w, have, on, lang)
        except cr.Fail as e:
            if a.what == "start" or e.why != "tracks":
                raise
            on = 0                                                        # (nothing of it is in this game now)
    if not on and KIND in cr.kinds_on(gt5):
        cr.switch(gt5, KIND)
    return dict(show(gt5, w, have, on), **extra)


def text(r):
    out = [r["code"]] if "code" in r else []
    for x in r.get("list", []) + r.get("ideas", []):
        if "trouble" in x:
            out.append("%3d  %s" % (x["id"], "written by a newer version" if x["trouble"] == "newer" else "damaged"))
            continue
        out.append("%3s  %s, %d of %d%s" % (x["id"] or "", x["name"], x["done"], len(x["tests"]), ", in the game" if x["on"] else ""))
        for i, t in enumerate(x["tests"], 1):
            time = t["goal"] == "time"
            put = clock if time else "P{}".format
            out.append("       %d. %s, %d: %s%s" % (i, t["track"], t["laps"], " / ".join(put(v) for v in (t["gold"], t["silver"], t["bronze"]) if v) or "not driven yet", "   " + put(t["best"]) + " " + t["medal"] if t["best"] else ""))
    return "\n".join(out) or "\n".join("%-22s %s" % (t["label"], t["name"]) for t in r.get("tracks", [])) or "No licence yet: keep, open, start --seed 1"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=["show", "tracks", "keep", "open", "code", "export", "drop", "start", "off"])
    ap.add_argument("n", nargs="?", default="")
    ap.add_argument("file", nargs="?", default="")
    ap.add_argument("--id", type=int)
    ap.add_argument("--seed", type=int)
    return cs.run(ap, argv, act, text)


if __name__ == "__main__":
    sys.exit(main())
