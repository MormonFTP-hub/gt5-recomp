#!/usr/bin/env python3
r"""career_cup.py: championships of one's own: a name, a car, the rivals' cars, up to twelve races, points; to drive, to keep and to share.

    ..\venv\Scripts\python.exe scripts\career_cup.py show
    ..\venv\Scripts\python.exe scripts\career_cup.py idea [--seed N]      one made up by chance: a car, cars like it, tracks that suit
    ..\venv\Scripts\python.exe scripts\career_cup.py keep FILE [--id N]   the championship of a file (JSON as "idea" gives it) into the list
    ..\venv\Scripts\python.exe scripts\career_cup.py start N|--seed N | again   from its first race; the one before is put away (career\cup\old)
    ..\venv\Scripts\python.exe scripts\career_cup.py on|off|seen|skip|stop
    ..\venv\Scripts\python.exe scripts\career_cup.py code N               GT5C-..., to send to somebody
    ..\venv\Scripts\python.exe scripts\career_cup.py export N FILE        the same as a small file
    ..\venv\Scripts\python.exe scripts\career_cup.py open CODE|FILE       somebody else's, into the list
    ..\venv\Scripts\python.exe scripts\career_cup.py drop N

It is driven like a season of career_season.py: the next race and its practice stand behind the races of the first A-Spec event, the car is
lent, the rivals are the season's thirty drivers, and the table follows from career\results.txt. A championship has no money of its own;
the game pays each race like any other event.

GT5\career\cup:  list\N.json (the championships), state.json (the one that is driven), NN.xml, NNp.xml, table.txt, say.txt.
"""
import argparse
import binascii
import datetime
import json
import random
import re
import sys
import unicodedata
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import career_race as cr                # noqa: E402
import career_season as cs              # noqa: E402
import career_season_rules as rules     # noqa: E402
import career_season_words as words     # noqa: E402
import race_maker as rm                 # noqa: E402
from career_season_data import CLASSES, DRIVERS, FIELD, LETTER, ORDER, SAME, TRACKS  # noqa: E402

KIND = "cup"
PREFIX = "GT5C-"
VERSION = 1
MOST = 12                                # races
POINTS = {"gt": (20, 16, 13, 11, 9, 7, 6, 5, 4, 3, 2, 1), "f1": (25, 18, 15, 12, 10, 8, 6, 4, 2, 1), "even": (12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1), "win": (10, 6, 4, 3, 2, 1)}
TIMES = {"day": "12:00", "evening": "17:30", "night": "23:00"}
LEVELS = ("auto", "easy", "normal", "hard")
LIKE = ("same", "near")                  # the rivals' cars: the same one, or as strong ones; else a list
FILE_MARK = re.compile(r"GT5C-[0-9A-Za-z\s\-]+")


# ------------------------------------------------------------------ what a championship is
def number(v, lo, hi, usual):
    return max(lo, min(hi, v)) if isinstance(v, int) and not isinstance(v, bool) else usual


def label(v):
    return v if isinstance(v, str) and rm.LABEL.fullmatch(v) else ""


def among(v, those, usual):
    return v if isinstance(v, str) and v in those else usual


def clean(name, most=32):
    """A name out of a code or a file: one line, no signs of XML, no halves of letters, nothing that can't be seen or turns the writing round."""
    name = "".join(" " if x in '<>"&' or unicodedata.category(x)[0] in "CZ" else x for x in name) if isinstance(name, str) else ""
    return " ".join(name.split())[:most].strip()


def whole(o):
    """Only what is known, within its limits: codes come from anybody."""
    if not isinstance(o, dict):
        raise cr.Fail("This is no championship", "code")
    races = []
    for x in (o.get("races") if isinstance(o.get("races"), list) else [])[:MOST]:
        if isinstance(x, dict) and label(x.get("track")):
            races.append({"track": x["track"], "laps": number(x.get("laps"), 1, 99, 3), "rain": x.get("rain") is True, "time": among(x.get("time"), TIMES, "day")})
    cars = o.get("cars")
    if isinstance(cars, list):
        cars = [c for c in cars[:FIELD - 1] if label(c)] or "near"
    else:
        cars = among(cars, LIKE, "near")
    if not label(o.get("car")) or not races:
        raise cr.Fail("This championship has no car or no race", "code")
    return {"name": clean(o.get("name")) or "Championship", "car": o["car"], "colour": number(o.get("colour"), 0, 99, 0), "cars": cars, "rivals": among(o.get("rivals"), LEVELS, "auto"),
            "points": among(o.get("points"), POINTS, "gt"), "wear": o.get("wear") is True, "seed": number(o.get("seed"), 1, (1 << 30) - 1, 1), "races": races}


def encode(c):
    """The code: the championship as a short list, packed, with a check over it."""
    short = [c["name"], c["car"], c["colour"], c["cars"], LEVELS.index(c["rivals"]), sorted(POINTS).index(c["points"]), int(c["wear"]), c["seed"],
             [[x["track"], x["laps"], int(x["rain"]), list(TIMES).index(x["time"])] for x in c["races"]]]
    return pack(short, PREFIX, VERSION)


def pack(short, prefix, version):
    raw = json.dumps(short, ensure_ascii=False, separators=(",", ":")).encode("utf-8")
    z = zlib.compressobj(9, zlib.DEFLATED, -15, 9, zlib.Z_DEFAULT_STRATEGY, rm.ZDICT_V1)
    return prefix + rm.b32(bytes([version]) + z.compress(raw) + z.flush() + (binascii.crc32(raw) & 0xFFFFFFFF).to_bytes(4, "big"))


def unpack(text, prefix, version):
    """The list in a code; ValueError and its like when it isn't whole."""
    data = rm.unb32(re.sub(r"[\s\-]", "", text).upper()[len(prefix) - 1:])
    if len(data) < 6 or data[0] != version:
        raise ValueError
    z = zlib.decompressobj(-15, rm.ZDICT_V1)
    raw = z.decompress(data[1:-4], 1 << 16)
    if z.unconsumed_tail or not z.eof or (binascii.crc32(raw) & 0xFFFFFFFF).to_bytes(4, "big") != data[-4:]:
        raise ValueError
    return json.loads(raw.decode("utf-8"))


def decode(text):
    if not re.sub(r"[\s\-]", "", text or "").upper().startswith(PREFIX[:-1]):
        raise cr.Fail("The code of a championship starts with GT5C-", "code")
    try:
        s = unpack(text, PREFIX, VERSION)
        return whole({"name": s[0], "car": s[1], "colour": s[2], "cars": s[3], "rivals": LEVELS[s[4]], "points": sorted(POINTS)[s[5]], "wear": s[6] == 1, "seed": s[7],
                      "races": [{"track": x[0], "laps": x[1], "rain": x[2] == 1, "time": list(TIMES)[x[3]]} for x in s[8]]})
    except (rm.Fail, zlib.error, ValueError, IndexError, TypeError, KeyError, RecursionError):
        raise cr.Fail("This code is not whole or has a mistake in it: copy it again", "code")


# ------------------------------------------------------------------ the list
def places(gt5):
    return cr.folder(gt5) / KIND / "list"


def kept(gt5):
    """{number: championship}, those that can be read."""
    out = {}
    for f in places(gt5).glob("*.json"):
        try:
            if cr.count(f.stem):
                o = json.loads(cr.patient(f.read_bytes, f).decode("utf-8"))
                b = o.get("best") if isinstance(o, dict) else None
                out[int(f.stem)] = dict(whole(o), best={k: b[k] for k in ("place", "points")} if isinstance(b, dict) and all(type(b.get(k)) is int for k in ("place", "points")) else None)
        except (AttributeError, ValueError, RecursionError, cr.Fail):
            pass
    return dict(sorted(out.items()))


def keep(gt5, c, n=0):
    if not n:
        n = max([int(f.stem) for f in places(gt5).glob("*.json") if cr.count(f.stem)] + [0]) + 1
    rm.write_file(places(gt5) / ("%d.json" % n), (json.dumps(c, indent=1, ensure_ascii=False, sort_keys=True) + "\n").encode("utf-8"))
    return n


def missing(c, w):
    """What this release of the game doesn't have of it."""
    out = [rm.track_name(x["track"]) for x in c["races"] if x["track"] not in w.tracks]
    return out + [x for x in [c["car"]] + (c["cars"] if isinstance(c["cars"], list) else []) if x not in w.cars]


# ------------------------------------------------------------------ made up by chance
def sort_of(w, l):
    """A car for the road or one for the circuit: they don't mix."""
    return bool(rules.TRACK_CAR.search(w.cars[l]["name"]))


def near(w, car, n):
    """The n cars whose strength is closest, of the same sort."""
    pool = [l for l in w.cars if w.cars[l].get("power") and w.cars[l].get("weight", 0) > 300 and sort_of(w, l) == sort_of(w, car) and l != car]
    s = w.strength(car)
    return sorted(pool, key=lambda l: (abs(w.strength(l) / s - 1), l))[:n]


def short_name(w, car):
    """"NSX": the car without its year and what stands in brackets."""
    n = re.sub(r"(?i)\(.*?\)|'\d\d|\b(super touring|touring|race|racing) car\b|\b(LM|base model|concept)\b", " ", w.cars[car].get("short") or w.cars[car]["name"])
    n = re.sub(r"(?i)\s+(type|spec|version|ver\.?)$", "", " ".join(n.split()[:3])).strip(" -/")
    return (n or w.cars[car]["maker"])[:22].strip()


def title(w, car, r):
    return "%s %s" % (short_name(w, car), r.choice(("Cup", "Cup", "Trophy", "Challenge", "Series")))


def idea(w, seed):
    r = random.Random("idea/%d" % seed)
    kind = r.choice([k for k in ORDER if w.pools[k]])
    car = r.choice(w.pools[kind])
    may = [t for t in sorted(TRACKS) if t in w.tracks and LETTER[kind] in TRACKS[t][1].lower()] or sorted(w.tracks)
    tracks, there, n = [], set(), r.choice((4, 5, 5, 6))
    for t in r.sample(may, len(may)):                                    # no place twice, rain once
        if len(tracks) < n and SAME.get(t, t) not in there and not (TRACKS.get(t, ("", "", ""))[2] == "wet" and any(TRACKS.get(x, ("", "", ""))[2] == "wet" for x in tracks)):
            tracks.append(t)
            there.add(SAME.get(t, t))
    return whole({"name": title(w, car, r), "car": car, "colour": rules.colour(w, car, r), "cars": r.choice(("same", "near", "near")), "points": r.choice(("gt", "gt", "f1", "win")),
                  "seed": r.randrange(1, 1 << 30), "wear": kind == "endurance", "rivals": "auto",
                  "races": [{"track": t, "laps": rules.laps(t, kind, "normal") if t in TRACKS else 3, "rain": t in TRACKS and TRACKS[t][2] == "wet", "time": "day"} for t in tracks]})


def week(w, many=3):
    """[(seed, championship)]: some for this week."""
    n = datetime.date.today().toordinal() // 7
    return [(n * 8 + i, idea(w, n * 8 + i)) for i in range(1, many + 1)]


# ------------------------------------------------------------------ driven
def build(w, c, gen):
    """The state of a championship before its first race, in the shape of a season (career_season_rules.py)."""
    gone = missing(c, w)
    if gone:
        raise cr.Fail("Not in this release of the game: %s" % ", ".join(gone), "tracks")
    r, mine = random.Random("cup/%d" % c["seed"]), c["car"]
    who = sorted(r.sample(range(len(DRIVERS)), FIELD - 1))
    kind = w.home(mine) or min(ORDER, key=lambda k: abs(CLASSES[k]["mid"] - w.strength(mine)))
    people = [rules.person(i) for i in range(len(DRIVERS))]
    grid, seen = [], [c["colour"]]
    cars = [mine] * len(who) if c["cars"] == "same" else r.sample(near(w, mine, 26), len(who)) if c["cars"] == "near" and len(near(w, mine, 26)) >= len(who) else None
    if cars is None:
        some = c["cars"] if isinstance(c["cars"], list) else near(w, mine, len(who)) or [mine]
        cars = [some[i % len(some)] for i in range(len(who))]
        r.shuffle(cars)
    else:                                                                 # the better ones have the better cars
        cars.sort(key=lambda l: w.strength(l))
        rank = sorted(range(len(who)), key=lambda i: people[who[i]]["talent"] + r.gauss(0, 0.4))
        cars = [cars[rank.index(i)] for i in range(len(who))]
    for d, l in zip(who, cars):
        colour = rules.colour(w, l, r)
        for _ in range(12):                                               # told apart by the colour where the car is the same
            if l != mine or colour not in seen:
                break
            colour = rules.colour(w, l, r)
        if l == mine:
            seen.append(colour)
            if len(seen) > len(w.colours.get(l, ())):
                seen = []
        grid.append({"d": d, "car": l, "colour": colour, "team": ""})
    rounds = []
    for i, x in enumerate(c["races"], 1):
        rounds.append({"step": i, "kind": "race", "class": kind, "track": x["track"], "laps": x["laps"], "wet": x["rain"], "night": x["time"] == "night" or (x["track"] in TRACKS and TRACKS[x["track"]][2] == "night"),
                       "time": TIMES[x["time"]], "clock": 1, "long": c["wear"], "prize": CLASSES[kind]["prize"]})
    state = {"version": rules.VERSION, "seed": c["seed"], "gen": gen, "rivals": c["rivals"], "length": "normal", "year": 1, "class": kind, "open": [kind], "money": 0, "fame": 0, "level": 0.0, "base": 0.0,
             "most": 9999, "places": [], "cars": [], "car": 0, "next_car": 1, "seat": {"team": "", "car": {"label": mine, "colour": c["colour"]}}, "people": people, "sold": [], "news": [], "history": [],
             "sponsors": [], "offers": [], "call": None, "over": False, "choices": [], "lately": [], "grid": grid, "rounds": rounds, "step": 1, "week": 0, "points": list(POINTS[c["points"]]), "cup": c}
    state["base"] = rules.level(state)
    rules.plan(state, w)
    return state


def drove(state, w, step, pos, order=None, ms=0):
    """A race of it is over; pos 0: without the player. Returns what is to be said of it."""
    x = rules.current(state)
    if x is None or x["step"] != step:
        raise cr.Fail("This race is not the next one", "order")
    if pos and rules.whole(order, x, state):
        pos = order.index(0) + 1
    else:
        pos = rules.mid(pos, 0, FIELD)
        order = rules.simulate(state, w, x, pos)
    x["done"] = {"pos": pos, "order": order, "ms": ms, "drove": state["seat"]["car"]["label"] if pos else "", "start": x["start"] if pos else 0}
    slip = None
    if pos:
        state["places"] = (state["places"] + [pos])[-6:]
        rules.remember(state, x, 0)
        rules.learn(state, pos)
        give = state["points"]
        slip = {"step": step, "pos": pos, "start": x["start"], "prize": 0, "entry": 0, "service": 0, "wage": 0, "sponsors": [], "money": 0, "points": give[pos - 1] if pos <= len(give) else 0, "kind": "race",
                "table": rules.place_of(rules.table(state), rules.PLAYER), "words": rules.after(state, x)}
        state["people"][state["grid"][x["foil"] - 1]["d"]]["talk"] += 1
    state["step"] += 1
    if state["step"] > len(state["rounds"]):
        state["over"] = True
    else:
        rules.plan(state, w)
    return slip


def follow(gt5, state, w):
    log = cs.finished(gt5, KIND, state["gen"])
    while not state["over"] and state["step"] in log:
        e = log[state["step"]]
        state["slip"] = drove(state, w, e["step"], e["pos"] or 1, e["order"] or None, e["ms"])


# ------------------------------------------------------------------ what the launcher shows
def row(w, n, c):
    cars = c["cars"] if isinstance(c["cars"], str) else "list"
    out = {"id": n, "name": c["name"], "car": cs.car_row(w, {"label": c["car"], "colour": c["colour"]}) if c["car"] in w.cars else None, "cars": cars, "rivals": c["rivals"], "points": c["points"], "wear": c["wear"],
           "races": [{"track": rm.track_name(x["track"]), "track_label": x["track"], "laps": x["laps"], "wet": x["rain"], "night": x["time"] == "night"} for x in c["races"]],
           "missing": missing(c, w), "whole": {k: c[k] for k in c if k != "best"}}
    if c.get("best"):
        out["best"] = c["best"]
    return out


def show(gt5, w, state, lang):
    if not w:                                                             # (without its list of cars nothing can be said of them)
        return {"there": False, "on": False, "list": [], "ideas": [], "points": {}}
    have = kept(gt5)
    r = {"there": bool(state), "on": KIND in cr.kinds_on(gt5), "list": [row(w, n, c) for n, c in have.items()],
         "ideas": [dict(row(w, 0, c), **{"from": s}) for s, c in week(w, 3 if have else 6) if c not in [whole(x) for x in have.values()]], "points": {k: list(v) for k, v in POINTS.items()}}
    if state:
        r.update(going(state, w, lang))
    return r


def going(state, w, lang):
    """The one that is driven."""
    rows = rules.table(state)
    r = {"id": state.get("id", 0), "name": state["cup"]["name"], "class": state["class"], "over": state["over"], "place": rules.place_of(rows, rules.PLAYER), "calendar": [cs.race_row(state, w, x) for x in state["rounds"]],
              "next": None, "slip": cs.slip_row(state, w, lang), "table": cs.table_rows(state, w, rows), "car": cs.car_row(w, state["seat"]["car"])}
    x = rules.current(state)
    if x:
        r["next"] = dict(cs.next_row(state, w, x, lang), prizes=[])
    return r


def one(gt5, a):
    c = kept(gt5).get(int(a.n) if a.n.isdigit() else -1)
    if not c:
        raise cr.Fail("There is no such championship", "none")
    return int(a.n), c


def start_of(path):
    """The text of a file somebody sent: it may be anything, of any size."""
    try:
        with open(path, "rb") as f:
            return f.read(1 << 16).decode("utf-8-sig", "replace")
    except (OSError, ValueError) as e:
        raise cr.Fail("The file can't be read: %s" % e, "file")


def read(arg):
    """A code, or a file that has one in it or is one of keep's."""
    if not re.match(r"\s*GT5C", arg, re.I):
        text = start_of(arg)
        m = FILE_MARK.search(text)
        if not m:
            try:
                return whole(json.loads(text))
            except (ValueError, RecursionError):
                raise cr.Fail("There is no championship in this file", "code")
        arg = m.group()
    return decode(arg)


def put_away(gt5, state):
    if state:
        best(gt5, state)
        cs.save(gt5, state, KIND)
    cs.put_away(gt5, KIND)


def best(gt5, state, write=True):
    """A championship that was driven to its end: the place in the list, when it is better than the one there."""
    c, n = kept(gt5), state.get("id", 0)
    if not state["over"] or n not in c or c[n]["races"] != state["cup"]["races"]:
        return
    rows = rules.table(state)
    now = {"place": rules.place_of(rows, rules.PLAYER), "points": next(x["points"] for x in rows if x["d"] == rules.PLAYER)}
    old = c[n].get("best")
    if write and (not old or (now["place"], -now["points"]) < (old["place"], -old["points"])):
        keep(gt5, dict(c[n], best=now), n)


def act(a):
    gt5, title, lang = Path(a.gt5), a.title_id, cr.lang_of(a.lang)
    if a.what in ("off", "stop"):                                         # before anything else is looked at: the game's list is the player's own again
        cs.off(gt5, KIND)
    extra, on, w, state, trouble = {}, cs.is_on(gt5, KIND), None, None, None
    try:
        w = cs.world(gt5, title)
    except Exception as e:
        if a.what != "stop" and (a.what not in ("show", "off") or getattr(e, "why", "") != "cars") or not cs.is_there(gt5, KIND):
            raise

    def work(s):
        if not isinstance(s["cup"], dict):
            raise ValueError
        follow(gt5, s, w)
        cs.race_files(KIND, s, w, lang)
        going(s, w, lang)
        best(gt5, s, False)
    try:
        state = cs.load(gt5, KIND, w, work)
    except cs.Trouble as t:
        if a.what in ("on", "seen", "skip", "again") or a.what == "start" and t.why == "newer":
            raise cs.cannot(t)
        trouble = t
        cs.rest(gt5, KIND)
    except cr.Fail:
        if a.what != "stop":
            raise
    if a.what == "stop" and not (trouble and trouble.why == "newer"):
        if not cs.is_there(gt5, KIND):
            raise cr.Fail("There is no championship going on", "none")
        put_away(gt5, state)
        return show(gt5, w, None, lang)
    if a.what == "idea":
        c = idea(w, a.seed or random.SystemRandom().randrange(1, 1 << 30))
        return {"idea": row(w, 0, c)}
    if a.what == "tracks":
        return {"tracks": [dict(t, usual=rules.laps(t["label"], "gt", "normal") if t["label"] in TRACKS else 3) for t in rm.tracks(gt5, title)[0] if t["label"] in w.tracks]}
    if a.what == "keep":
        n = int(a.id or 0)
        c = read(a.n)
        old = kept(gt5).get(n)
        extra["id"] = keep(gt5, dict(c, best=old["best"]) if old and old.get("best") and old["races"] == c["races"] and old["car"] == c["car"] else c, n)
    elif a.what == "open":
        c = read(a.n)
        same = [n for n, x in kept(gt5).items() if whole(x) == c]
        extra["id"] = same[0] if same else keep(gt5, c)
    elif a.what in ("code", "export"):
        n, c = one(gt5, a)
        extra["code"] = encode(c)
        if a.what == "export":
            rm.write_file(Path(a.file), ("%s\r\n%s\r\n" % (c["name"], extra["code"])).encode("utf-8"))
        return extra
    elif a.what == "drop":
        n, c = one(gt5, a)
        (places(gt5) / ("%d.json" % n)).unlink()
    elif a.what in ("start", "again"):
        if a.what == "again" and not state:
            raise cr.Fail("There is no championship going on", "none")
        if a.what == "start" and a.seed:                                  # one of the week's, kept from now on
            c = idea(w, a.seed)
            a.n = str(next((n for n, x in kept(gt5).items() if whole(x) == c), 0) or keep(gt5, c))
        n, c = one(gt5, a) if a.what == "start" else (state.get("id", 0), state["cup"])
        tid, version, _, _ = rm.game_info(gt5)
        if tid.startswith("BCAS") and version.startswith("02"):
            raise cr.Fail("Not on this release of the game: it can't be read who wins", "notgame")
        new = build(w, whole(c), cs.new_number(gt5, KIND))
        if state or trouble:
            put_away(gt5, state)
        state, on, trouble = dict(new, id=n), True, None
    elif a.what in ("on", "off"):
        on = a.what == "on"
    elif a.what != "show" and not state and not trouble:
        raise cr.Fail("There is no championship going on", "none")
    elif a.what == "seen":
        if state.get("slip"):
            state["slip"]["seen"] = 1
    elif a.what == "skip":
        x = rules.current(state)
        if x is None:
            raise cr.Fail("There is no race left", "none")
        drove(state, w, x["step"], 0)
        state.pop("slip", None)
    if state:
        best(gt5, state)
        cs.save(gt5, state, KIND)
        cs.write_races(gt5, KIND, state, w, lang)
    if on and state and not state["over"]:
        cr.switch(gt5, KIND, state["gen"], len(state["rounds"]), state["step"])
        cr.patient(cs.resting(gt5, KIND).unlink, cs.resting(gt5, KIND))
    elif not trouble:
        cs.off(gt5, KIND)
    r = show(gt5, w, state, lang)
    r["on"] = bool(on and state and not state["over"])
    if trouble:
        r.update(there=True, trouble=trouble.why, missing=trouble.missing)
    r.update(extra)
    return r


def text(r):
    out = [r["code"]] if "code" in r else []
    for c in ([r["idea"]] if "idea" in r else []) + r.get("list", []):
        out.append("%3s  %s: %s, %s%s" % (c["id"] or "", c["name"], c["car"]["name"] if c["car"] else c["whole"]["car"], ", ".join("%s (%d)" % (x["track"], x["laps"]) for x in c["races"]),
                                          "  not here: " + ", ".join(c["missing"]) if c["missing"] else ""))
    if "trouble" in r:
        out.append(cs.cannot(cs.Trouble(r["trouble"], r["missing"])).text)
    elif r.get("there"):
        out.append("")
        out.append("%s, %s" % (r["name"], "over" if r["over"] else "race %d of %d" % (r["next"]["step"], len(r["calendar"]))))
        out += ["%2d  %-16s %3d" % (i, x["name"] or "You", x["points"]) for i, x in enumerate(r["table"], 1)]
    return "\n".join(out) or "\n".join("%-22s %s" % (t["label"], t["name"]) for t in r.get("tracks", [])) or "No championship yet: idea, keep, open"


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=["show", "idea", "tracks", "keep", "open", "code", "export", "drop", "start", "again", "on", "off", "seen", "skip", "stop"])
    ap.add_argument("n", nargs="?", default="")
    ap.add_argument("file", nargs="?", default="")
    ap.add_argument("--id", type=int)
    ap.add_argument("--seed", type=int)
    return cs.run(ap, argv, act, text)


if __name__ == "__main__":
    sys.exit(main())
