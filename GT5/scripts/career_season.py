#!/usr/bin/env python3
r"""career_season.py: a racing career of its own: seasons, a table, teams, sponsors and rivals who remember the player.

    ..\venv\Scripts\python.exe scripts\career_season.py show
    ..\venv\Scripts\python.exe scripts\career_season.py start [--car 0|1|2] [--seed N] [--rivals auto|easy|normal|hard] [--length short|normal|long]
    ..\venv\Scripts\python.exe scripts\career_season.py on|off            the races are in the game or not; the career waits
    ..\venv\Scripts\python.exe scripts\career_season.py set [--rivals ...] [--length ...]
    ..\venv\Scripts\python.exe scripts\career_season.py buy N | sell ID | repair ID | ride ID | sign N | answer yes|no | skip | choose N
    ..\venv\Scripts\python.exe scripts\career_season.py claim YEAR        the car of a title, as a gift in the save
    ..\venv\Scripts\python.exe scripts\career_season.py seen              the last race's slip was read
    ..\venv\Scripts\python.exe scripts\career_season.py stop              puts this career away (career\season\old)

The rules are in career_season_rules.py, the cars, tracks and people in career_season_data.py, what is said in career_season_words.py.

In the game the next race stands behind the races of the first A-Spec event, as those of career_race.py do, and behind it the same track
alone, for practice. The car is lent: nothing has to be bought for it, and the garage and the save stay as they are. The game writes how
everybody came in to career\results.txt; the next call here reads it and goes on from there. Only claim writes into the save (save_edit.py:
it keeps a backup first).

GT5\career\season:  state.json (the career; .bak the one before), NN.xml and NNp.xml (the races and their practice), table.txt, say.txt.
"""
import argparse
import json
import random
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import career_race as cr                # noqa: E402
import career_season_rules as rules     # noqa: E402
import career_season_words as words     # noqa: E402
import race_maker as rm                 # noqa: E402
from career_season_data import CLASS_NAMES, CLASSES, DRIVERS, PLACES, SPONSORS, TEAMS, TRACKS  # noqa: E402

KIND = "season"
PRACTICE_LAPS = 20


# ------------------------------------------------------------------ this install
def world(gt5, title=None):
    import save_edit
    cr.text_of(Path(gt5) / "mods" / "car_facts.txt")                      # (waits while another program holds it: car_facts would take it for missing)
    facts = rm.car_facts(gt5)
    codes = {f["code"]: l for l, f in facts.items()}
    colours = {codes[c]: [n for n, _ in v] for c, v in (save_edit.car_colours(str(gt5)) or {}).items() if c in codes}
    tracks = [t["label"] for t in rm.tracks(gt5, title)[0] if t["grid"] >= 12 and (t["rain"] or TRACKS.get(t["label"], ("", "", ""))[2] != "wet")]
    w = rules.World(facts, tracks, colours)
    if len(w.pools["club"]) < 12 or not tracks:
        raise cr.Fail("The game has not written its list of cars yet: start it once", "cars")
    return w


# ------------------------------------------------------------------ the career's own file
class Trouble(Exception):
    """There is a career, but it can't go on here and now. why: "newer" (a later version of the port wrote it), "cars" (this game doesn't have
    all of its cars and tracks; missing: which), "unread" (its file is damaged, and so is the one before it)."""

    def __init__(self, why, missing=()):
        super().__init__(why)
        self.why, self.missing = why, list(missing)


def read(path):
    """The state in a file, None without the file. ValueError: it isn't one."""
    data = cr.patient(path.read_bytes, path)
    if data is None:
        return None
    try:
        state = json.loads(data.decode("utf-8"))
    except RecursionError:
        raise ValueError(path.name)
    if rules.newer(state):
        raise Trouble("newer")
    state = rules.upgrade(state)
    if state is None:
        raise ValueError(path.name)
    return state


def load(gt5, kind, w, work):
    """The career that is going on, None without one, Trouble when it can't go on. work(state): all that is done with it whatever the command is;
    a state it fails on is as damaged as one that is no JSON. Only when the one before it is whole does that one take its place, and the
    damaged one is kept beside it. In every other case the files stay as they are. w: None without a list of cars."""
    path = cr.folder(gt5) / kind / "state.json"
    there = False
    for f in (path, path.with_suffix(".bak")):
        try:
            state = read(f)
            if state is None:
                continue
            there = True
            gone = rules.lost(state, w) if w else ([], [])
            if any(gone) or not w:
                raise Trouble("cars", names(gt5, *gone))
            rules.prune(state, w)
            work(state)
        except (Trouble, cr.Fail):
            raise
        except Exception:
            there = True
            continue
        if f != path and path.exists():
            n = 1
            while path.with_name("state.unread-%d.json" % n).exists():
                n += 1
            cr.patient(lambda: path.replace(path.with_name("state.unread-%d.json" % n)), path)
        return state
    if there:
        raise Trouble("unread")
    return None


def names(gt5, cars, tracks):
    known = rm.car_names(gt5)
    import save_tracker
    return [known[l][0] if l in known else save_tracker.nice(l) for l in cars] + [rm.track_name(t) for t in tracks]


def save(gt5, state, kind=KIND):
    path = cr.folder(gt5) / kind / "state.json"
    new = (json.dumps(state, indent=1, ensure_ascii=False, sort_keys=True) + "\n").encode("utf-8")
    old = cr.patient(path.read_bytes, path)
    if old == new:
        return
    if old is not None:
        rm.write_file(path.with_suffix(".bak"), old)
    rm.write_file(path, new)


def resting(gt5, kind):
    """A career in trouble leaves the game's list; this file remembers that it was in it, for when it can go on."""
    return cr.folder(gt5) / kind / "resting"


def rest(gt5, kind):
    if kind in cr.kinds_on(gt5):
        rm.write_file(resting(gt5, kind), b"")
        cr.switch(gt5, kind)


def off(gt5, kind):
    """Out of the game's list, whatever the career's own files look like."""
    cr.switch(gt5, kind)
    cr.patient(resting(gt5, kind).unlink, resting(gt5, kind))


def is_on(gt5, kind):
    return kind in cr.kinds_on(gt5) or resting(gt5, kind).exists()


def new_number(gt5, kind=KIND):
    """The log knows the seasons apart by it (career_race.py: next_gen)."""
    return cr.next_gen(gt5, kind)


# ------------------------------------------------------------------ the races as the game reads them (also a championship's: career_cup.py)
def race_file(state, w, x, kind, practice=False):
    grid = rules.grid_of(state, x)
    mine = rules.drives(state, x)
    lines = cr.entry(True, mine["label"], colour=mine["colour"])
    if not practice:
        for e in grid:
            d = DRIVERS[e["d"]]
            skill = rules.skill(state, x["class"], e["d"])
            lines += cr.entry(False, e["car"], colour=e["colour"],
                              driver=(cr.short(d["name"]), int(rules.mid(skill + d["brakes"], 1, 100)), int(rules.mid(skill + d["corners"], 1, 100))))
    options = {} if practice or not x["long"] else {"fuel": True, "tyre_wear": True, "pit": True}
    text = cr.event("Practice" if practice else "Race %d" % x["step"], x["track"], PRACTICE_LAPS if practice else x["laps"], [e["car"] for e in grid],
                    1 if practice else len(grid) + 1, int(sum(rules.skill(state, x["class"], e["d"]) for e in grid) / len(grid)),
                    [0] if practice else rules.prizes(x), cr.mark(kind, state["gen"], x["step"], practice), time=x["time"], entries=lines,
                    grid=(0,) if practice else x["order"], race={"weather": "rain" if x["wet"] else "dry", "clock": x["clock"]}, options=options)
    return text


def race_files(kind, state, w, lang):
    """{name: text}: every race still to come, its practice, how the table stands and what is said: the game goes on alone from race to race."""
    codes, out = {l: c["code"] for l, c in w.cars.items()}, {}
    todo = [x for x in state["rounds"] if x["step"] >= state["step"] and "done" not in x] if not state["over"] else []
    rows = {r["d"]: r for r in rules.table(state)}
    entries = [rules.PLAYER] + [e["d"] for e in state["grid"]]
    line = lambda what, key: "%s %s\n" % (what, " ".join(str(rows[d][key]) for d in entries))
    table = "give %s\n" % " ".join(str(p) for p in state.get("points") or rules.POINTS) + line("have", "points") + line("wins", "wins") + line("best", "best")
    said = []
    for x in todo:
        out["%02d.xml" % x["step"]] = race_file(state, w, x, kind)
        out["%02dp.xml" % x["step"]] = race_file(state, w, x, kind, True)
        grid, counts = rules.grid_of(state, x), x["kind"] == "race"
        table += "race %d %d %d %s\n" % (x["step"], x["foil"], counts, " ".join(str(codes[l]) for l in [rules.drives(state, x)["label"]] + [e["car"] for e in grid]))
        d = DRIVERS[grid[x["foil"] - 1]["d"]]
        for when in ("start", "won", "beat", "lost") + (("champ", "theirs") if counts else ()):
            said.append("%d\t%s\t%s\t%s\n" % (x["step"], when, d["name"], words.says(x["why"] if when == "start" else when, d["voice"], x["line"], lang)))
        if counts:
            said.append("%d\ttable\t\t%s\n" % (x["step"], words.of(words.TABLE, lang)))
    out["table.txt"] = table
    out["say.txt"] = "".join(said)
    return out


def write_races(gt5, kind, state, w, lang):
    write_files(gt5, kind, race_files(kind, state, w, lang))


def write_files(gt5, kind, files):
    """What the game reads of a kind: these files and no other race."""
    top = cr.folder(gt5) / kind
    for name, text in files.items():
        data = text.encode("utf-8")
        if cr.patient((top / name).read_bytes, top / name) != data:
            rm.write_file(top / name, data)
    for f in top.glob("*.xml"):
        if f.stem.rstrip("p").isdigit() and f.name not in files:
            cr.patient(f.unlink, f)


def finished(gt5, kind, gen):
    """{race: its first finish} of the log."""
    out = {}
    for e in cr.entries(gt5):
        if e["kind"] == kind and e["gen"] == gen and e["end"] and not e["ai"]:
            out.setdefault(e["step"], e)
    return out


def follow(gt5, state, w):
    """What was driven since the last look. True: something was."""
    any_, log = False, finished(gt5, KIND, state["gen"])
    while not state["over"] and state["step"] in log:
        e = log[state["step"]]
        slip = rules.settle(state, w, e["step"], e["pos"] or 1, e["order"] or None, e["ms"], more=e["step"] + 1 in log)
        state["slip"], any_ = slip, True
    return any_


# ------------------------------------------------------------------ what the launcher shows
def car_row(w, c):
    f = w.cars.get(c["label"], {"name": c["label"], "power": 0, "weight": 0, "year": 0, "maker": ""})
    out = {"label": c["label"], "name": f["name"], "colour": c.get("colour", 0), "power": f["power"], "weight": f["weight"], "year": f["year"], "maker": f["maker"]}
    for k in ("id", "km", "cond", "races", "wins", "price", "again"):
        if k in c:
            out[k] = c[k]
    if c.get("yours"):
        out["yours"] = True
    return out


def news_line(w, lang, item):
    what, args = item[0], list(item[3:])
    for i, a in enumerate(args):
        if what in ("paid", "gone") and i == 0:
            args[i] = SPONSORS[a][0]
        elif what in ("paid", "loan", "tax") or (what == "met" and i == 1):
            args[i] = words.money(a, lang)
        elif what in ("met", "missed") or (what == "move" and i == 1):
            args[i] = TEAMS[a]["name"]
        elif isinstance(a, str):
            args[i] = w.cars[a]["name"] if a in w.cars else a
        elif a == rules.PLAYER:
            return words.of(words.CHAMPION, lang)
        else:
            args[i] = DRIVERS[a]["name"]
    return words.of(words.NEWS[what], lang, *args)


def wish_line(s, lang):
    a = s["arg"]
    return words.of(words.WISHES[s["wish"]], lang, DRIVERS[a]["name"] if s["wish"] == "beat" else rm.track_name(a) if s["wish"] == "track" else a)


def sponsor_row(s, lang):
    return {"name": SPONSORS[s["id"]][0], "wish": wish_line(s, lang), "need": s["need"], "have": s["have"], "pay": s["pay"]}


def seat_row(w, s):
    t = TEAMS[s["team"]]
    out = {"team": t["name"], "colour": t["colour"], "goal": s["goal"], "wage": s["wage"], "bonus": s["bonus"], "years": s["years"], "class": s["class"], "car": car_row(w, s["car"])}
    if s.get("takes") is not None:
        out["takes"] = DRIVERS[s["takes"]]["name"]
    return out


def race_row(state, w, x):
    out = {"step": x["step"], "kind": x["kind"], "class": x["class"], "track": rm.track_name(x["track"]), "track_label": x["track"], "laps": x["laps"], "wet": x["wet"], "night": x["night"],
           "dusk": x["clock"] > 1, "long": x["long"]}
    if "done" in x:
        out["pos"] = x["done"]["pos"]
    return out


def next_row(state, w, x, lang):
    grid = rules.grid_of(state, x)
    e = grid[x["foil"] - 1]
    d = DRIVERS[e["d"]]
    k, p = CLASSES[state["class"]], state["people"][e["d"]]
    out = race_row(state, w, x)
    out.update({"start": x["start"], "of": len(grid) + 1, "km": round(TRACKS.get(x["track"], (0,))[0] * x["laps"], 1), "prizes": rules.prizes(x)[:3], "car": car_row(w, rules.drives(state, x)),
                "who": {"n": e["d"] + 1, "name": d["name"], "says": words.says(x["why"], d["voice"], x["line"], lang), "why": x["why"], "car": car_row(w, {"label": e["car"], "colour": e["colour"]}),
                        "team": TEAMS[e["team"]]["name"] if e["team"] else "", "ahead": p["ahead"], "behind": p["behind"]}})
    if x["kind"] == "guest":
        out["team"] = TEAMS[x["team"]]["name"]
    elif not state["seat"]:
        out["costs"] = k["entry"] + k["service"]
    return out


def slip_row(state, w, lang):
    s = state.get("slip")
    x = next((x for x in state["rounds"] if s and x["step"] == s["step"] and "done" in x), None)
    if not x:
        return None
    n, when, line = s["words"]
    e = rules.grid_of(state, x)[n - 1]
    d = DRIVERS[e["d"]]
    return {"step": s["step"], "pos": s["pos"], "start": s["start"], "points": s["points"], "prize": s["prize"], "wage": s["wage"], "costs": s["entry"] + s["service"], "money": s["money"], "place": s["table"],
            "sponsors": [{"name": SPONSORS[i][0], "pay": p} for i, p in s["sponsors"]], "track": rm.track_name(x["track"]), "track_label": x["track"], "kind": x["kind"], "ms": x["done"]["ms"], "seen": bool(s.get("seen")),
            "who": {"n": e["d"] + 1, "name": d["name"], "says": words.says(when, d["voice"], line, lang)},
            "podium": [{"n": 0, "name": ""} if i == 0 else {"n": rules.grid_of(state, x)[i - 1]["d"] + 1, "name": DRIVERS[rules.grid_of(state, x)[i - 1]["d"]]["name"]} for i in x["done"]["order"][:3]]}


def table_rows(state, w, rows):
    """The table, the first first; n: 0 the player, else the driver's number."""
    at = {e["d"]: e for e in state["grid"]}
    out = [{"n": 0, "name": "", "points": x["points"], "wins": x["wins"], "last": x["last"], "team": "", "car": "", "heat": 0} for x in rows]
    for x, o in zip(rows, out):
        if x["d"] >= 0:
            e = at[x["d"]]
            o.update({"n": x["d"] + 1, "name": DRIVERS[x["d"]]["name"], "team": TEAMS[e["team"]]["name"] if e["team"] else "", "car": w.cars[e["car"]]["name"], "heat": state["people"][x["d"]]["heat"]})
    return out


def show(gt5, title, state, w, lang):
    if not state:
        seed = random.SystemRandom().randrange(1, 1 << 30)
        return {"there": False, "on": False, "seed": seed, "first": [car_row(w, c) for c in rules.first_cars(w, seed)] if w else [], "money": rules.FIRST_MONEY,
                "classes": {k: v[words.col(lang)] for k, v in CLASS_NAMES.items()}}
    import save_edit
    kind, col = state["class"], words.col(lang)
    rows = rules.table(state)
    r = {"there": True, "on": KIND in cr.kinds_on(gt5), "year": state["year"], "class": kind, "classes": {k: v[col] for k, v in CLASS_NAMES.items()}, "open": state["open"], "money": state["money"],
         "fame": state["fame"], "rivals": state["rivals"], "length": state["length"], "over": state["over"], "place": rules.place_of(rows, rules.PLAYER),
         "seat": seat_row(w, state["seat"]) if state["seat"] else None, "car": state["car"],
         "calendar": [race_row(state, w, x) for x in state["rounds"]], "next": None, "slip": slip_row(state, w, lang),
         "table": table_rows(state, w, rows),
         "cars": [dict(car_row(w, c), value=rules.sale(w, c), repair=rules.repair_cost(w, c), fits=rules.allowed(state, w, c["label"]), sells=rules.may_sell(state, w, c), drives=not state["seat"] and c["id"] == state["car"])
                  for c in state["cars"]],
         "market": [dict(car_row(w, c), fits=rules.allowed(state, w, c["label"])) for c in state["market"]], "sponsors": [sponsor_row(s, lang) for s in state["sponsors"]],
         "offers": [sponsor_row(s, lang) for s in state.get("offers", [])], "places": PLACES[kind], "news": [news_line(w, lang, n) for n in state["news"][:12]],
         "call": seat_row(w, state["call"]) if state["call"] else None, "choices": []}
    x = rules.current(state)
    if x:
        r["next"] = next_row(state, w, x, lang)
    for c in state["choices"]:
        if c["kind"] == "seat":
            r["choices"].append(dict(seat_row(w, c), kind="seat"))
        else:
            r["choices"].append({"kind": "own", "class": c["class"], "car": car_row(w, c.get("buy") or c["car"]), "price": c["buy"]["price"] if "buy" in c else 0})
    given = save_edit.prizes_in(gt5, title) if any(h["place"] == 1 for h in state["history"]) else ()
    r["history"] = [{"year": h["year"], "class": h["class"], "place": h["place"], "points": h["points"], "wins": h["wins"], "first": DRIVERS[h["first"]]["name"] if h["first"] >= 0 else "",
                     "car": car_row(w, {"label": h["car"]}) if h["car"] else None, "given": prize_name(state, h["year"]) in given} for h in state["history"]]
    return r


# ------------------------------------------------------------------ the commands
def prize_name(state, year):
    return "title:%d-%d" % (state["seed"], year)


def claim(gt5, title, state, w, year, force):
    """The car a title was won with, for the real garage; where no gift can hold it, one of its class that a gift can."""
    h = next((h for h in state["history"] if h["year"] == year and h["place"] == 1), None)
    if not h:
        raise cr.Fail("There is no title for that season", "none")
    can = {c["label"] for c in cr.car_list(gt5, title, prizes=True)}
    pool = [l for l in w.pools[h["class"]] if l in can]
    label = h["car"] if h["car"] in can else rules.draw(state, year, "gift").choice(pool) if pool else ""
    if not label:
        raise cr.Fail("There is no car to give", "none")
    return cr.give(gt5, title, label, force, prize_name(state, year))


def put_away(gt5, kind):
    """What there is of a career goes to career\\<kind>\\old as it is, and the files made from it go."""
    top, n = cr.folder(gt5) / kind, 1
    old = top / "old"
    old.mkdir(parents=True, exist_ok=True)
    while any(old.glob("%d.*" % n)):
        n += 1
    # (state.json last: stopped half-way, there is still a career to be put away)
    for f in [top / "state.bak"] + sorted(top.glob("state.unread-*.json")) + [top / "state.json"]:
        cr.patient(lambda: f.replace(old / ("%d%s" % (n, f.name[len("state"):]))), f)
    for f in [top / "table.txt", top / "say.txt"] + [f for f in top.glob("*.xml") if f.stem.rstrip("p").isdigit()]:
        cr.patient(f.unlink, f)


def is_there(gt5, kind):
    return any((cr.folder(gt5) / kind / ("state." + x)).exists() for x in ("json", "bak"))


def cannot(t):
    """The answer to a command that needs a career that can go on."""
    return cr.Fail({"newer": "A newer version of GT5 Recomp wrote this: it stays as it is", "cars": "Not in this game: " + ", ".join(t.missing), "unread": "Its file is damaged"}[t.why],
                   "newer" if t.why == "newer" else "none")


def number(a):
    if not a.n.isdigit():
        raise cr.Fail("%s needs a number" % a.what, "nothing")
    return int(a.n)


def act(a):
    gt5, title, lang = Path(a.gt5), a.title_id, cr.lang_of(a.lang)
    if a.what in ("off", "stop"):                                         # before anything else is looked at: the game's list is the player's own again
        off(gt5, KIND)
    extra, on, w, state = {}, is_on(gt5, KIND), None, None
    try:
        w = world(gt5, title)
    except Exception as e:
        if a.what != "stop" and getattr(e, "why", "") != "cars" or not is_there(gt5, KIND):
            raise

    def work(s):
        follow(gt5, s, w)
        race_files(KIND, s, w, lang)
        show(gt5, title, s, w, lang)
    try:
        state = load(gt5, KIND, w, work)
    except Trouble as t:
        if a.what not in ("show", "off", "stop"):
            raise cannot(t)
        if a.what != "stop" or t.why == "newer":
            rest(gt5, KIND)
            return {"there": True, "on": False, "trouble": t.why, "missing": t.missing}
    except cr.Fail:
        if a.what != "stop":
            raise
    if a.what == "stop":
        if not is_there(gt5, KIND):
            raise cr.Fail("There is no career yet", "none")
        if state:
            save(gt5, state)
        put_away(gt5, KIND)
        return show(gt5, title, None, w, lang)
    if a.what == "start":
        if state:
            raise cr.Fail("There is a career already: stop it first", "there")
        tid, version, _, _ = rm.game_info(gt5)
        if tid.startswith("BCAS") and version.startswith("02"):
            raise cr.Fail("Not on this release of the game: it can't be read who wins", "notgame")
        seed = a.seed or random.SystemRandom().randrange(1, 1 << 30)
        gen = new_number(gt5)
        state = rules.begin(w, seed, a.car or 0, a.rivals or "auto", a.length or "normal")
        state["gen"], on = gen, True
    elif not state:
        if a.what != "show":
            raise cr.Fail("There is no career yet", "none")
        if on:                                                            # its file was lost: its races leave the game too
            off(gt5, KIND)
        return show(gt5, title, None, w, lang)
    if a.what in ("on", "off"):
        on = a.what == "on"
    elif a.what == "set":
        state["rivals"], state["length"] = a.rivals or state["rivals"], a.length or state["length"]
        for x in state["rounds"]:
            if "done" not in x and x["track"] in TRACKS:
                x["laps"] = rules.laps(x["track"], x["class"], state["length"])
        rules.plan(state, w)
    elif a.what == "seen":
        if state.get("slip"):
            state["slip"]["seen"] = 1
    elif a.what in ("buy", "sell", "repair", "ride", "sign"):
        getattr(rules, a.what)(state, w, number(a))
    elif a.what == "answer":
        rules.answer(state, w, a.n == "yes")
    elif a.what == "skip":
        rules.sit_out(state, w)
        state.pop("slip", None)
    elif a.what == "choose":
        rules.choose(state, w, number(a))
        state["gen"] = new_number(gt5)
        state.pop("slip", None)
        on = True
    elif a.what == "claim":
        extra = claim(gt5, title, state, w, number(a), a.force)
    save(gt5, state)
    write_races(gt5, KIND, state, w, lang)
    if on and not state["over"]:
        cr.switch(gt5, KIND, state["gen"], state["rounds"][-1]["step"], state["step"])
        cr.patient(resting(gt5, KIND).unlink, resting(gt5, KIND))
    else:
        off(gt5, KIND)
    r = show(gt5, title, state, w, lang)
    r["on"] = on
    r.update(extra)
    return r


def text(r):
    """For somebody without the launcher."""
    if "trouble" in r:
        return cannot(Trouble(r["trouble"], r["missing"])).text
    if not r["there"]:
        return "No career yet. The first car:\n" + "\n".join("  %d  %s, %d km" % (i, c["name"], c["km"]) for i, c in enumerate(r["first"]))
    L = ["Season %d, %s, %d Cr." % (r["year"], r["classes"][r["class"]], r["money"])]
    if r["next"]:
        x = r["next"]
        L += ["Race %d: %s, %d laps, start from %d. %s: %s" % (x["step"], x["track"], x["laps"], x["start"], x["who"]["name"], x["who"]["says"])]
    L += ["  %2d. %-16s %3d" % (i, x["name"] or "YOU", x["points"]) for i, x in enumerate(r["table"], 1)]
    L += ["  choose %d: %s, %s" % (i, c["class"], c.get("team") or c["car"]["name"]) for i, c in enumerate(r["choices"])]
    return "\n".join(L + ["  " + n for n in r["news"][:5]])


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("what", choices=["show", "start", "on", "off", "set", "seen", "buy", "sell", "repair", "ride", "sign", "answer", "skip", "choose", "claim", "stop"])
    ap.add_argument("n", nargs="?", default="")
    ap.add_argument("--car", type=int)
    ap.add_argument("--seed", type=int)
    ap.add_argument("--rivals", choices=["auto", "easy", "normal", "hard"])
    ap.add_argument("--length", choices=sorted(rules.LENGTHS))
    return run(ap, argv, act, text)


def run(ap, argv, doing, saying):
    """What the season's and the championship's commands have in common."""
    ap.add_argument("--gt5", default=str(rm.ROOT))
    ap.add_argument("--title-id")
    ap.add_argument("--lang", default="en")
    ap.add_argument("--force", action="store_true")
    ap.add_argument("--json", action="store_true")
    a = ap.parse_args(argv)
    for s in (sys.stdout, sys.stderr):
        try:
            s.reconfigure(encoding="utf-8")
        except (AttributeError, ValueError):
            pass
    try:
        with cr.alone(a.gt5):
            r = doing(a)
    except (rm.Fail, rules.Fail) as e:
        print(json.dumps({"ok": False, "why": e.why, "text": e.text}) if a.json else e.text)
        return 1
    except Exception as e:       # never a bare traceback for the launcher: one line it can show
        t = "Something unexpected went wrong (%s: %s)" % (type(e).__name__, e)
        print(json.dumps({"ok": False, "why": "io" if isinstance(e, OSError) else "error", "text": t}) if a.json else t)
        return 1
    r["ok"] = True
    print(json.dumps(r, ensure_ascii=False) if a.json else saying(r))
    return 0


if __name__ == "__main__":
    sys.exit(main())
