"""career_season_rules.py: the rules of the racing career, without a file, without the game and without the launcher (career_season.py has those).

A career is one plain dict (what state.json holds). Every draw comes from the career's own number and from what it is for (draw() below), so a career
is another one for every player and the same one when it is repeated, whatever is asked first.

    begin()      the first small car, and the first season with it
    plan()       what the races still to come look like: who stands where, who says what
    settle()     a race was finished: points, money, the car, the people, the sponsors, and what happens until the next one
    sit_out()    a race without the player
    choose()     after the last race: one of the offers for the next season
    buy, sell, repair, ride, sign, answer: what can be done between two races

A race's entries are numbered: 0 the player, 1 to 11 the others, the same driver under the same number all season (state["grid"]).
"""
import math
import random
import re

from career_season_data import (CLASSES, DRIVERS, FIELD, GOALS, GUEST, LETTER, ORDER, PLACES, POINTS, PRIZES, SAME, SPONSORS, TEAMS, TRACKS, UP, WISHES)

VERSION = 1
PLAYER = -1                                          # the player in a table, where the others have their number in DRIVERS
RACER = re.compile(r"race car|rally|jgtc|super gt|touring car|lm limited|\blm\b|stealth|trophy|test car|chrome|le mans quattro|\brm\b|concept|group c|evolution 2", re.I)
TRACK_CAR = re.compile(r"race car|touring car|jgtc|super gt", re.I)      # one that belongs on a circuit
NOT_HERE = re.compile(r"rally|stealth|chrome|test car|road car|\brm\b", re.I)
LENGTHS = {"short": 0.6, "normal": 1.0, "long": 2.0}
FIXED = {"easy": -10.0, "normal": 0.0, "hard": 8.0}   # auto: suited to the player
FIRST_MONEY = 6000


class Fail(Exception):
    def __init__(self, text, why="error"):
        super().__init__(text)
        self.text, self.why = text, why


# ------------------------------------------------------------------ the cars and tracks of this install
class World:
    """cars: {label: {"name", "short", "maker", "year", "price", "power", "weight"}}; tracks: the labels the game can race on; colours: {label: [number]}."""

    def __init__(self, cars, tracks, colours=None):
        self.cars = {l: c for l, c in cars.items() if c["power"] > 0 and c["weight"] > 300 and not l.startswith("gt5_") and "kart" not in l}
        self.tracks, self.colours = set(tracks), colours or {}
        self.pools = {k: sorted((l for l in self.cars if self.fits(k, l)), key=lambda l: (self.strength(l), l)) for k in ORDER}

    def strength(self, label):
        c = self.cars[label]
        return c["power"] * 1000.0 / c["weight"]

    def fits(self, kind, label):
        """Whether a car may start in a class."""
        c = self.cars.get(label)
        if not c:
            return False
        k, s, name = CLASSES[kind], c["power"] * 1000.0 / c["weight"], c["name"]
        if not k["low"] <= s <= k["high"] or NOT_HERE.search(name):
            return False
        if kind == "club":
            return not RACER.search(name) and c["price"] <= 60000
        if kind == "touring":
            return bool(TRACK_CAR.search(name)) or (not RACER.search(name) and c["price"] <= 95000)
        if kind == "proto":
            return bool(TRACK_CAR.search(name)) and c["year"] >= 1985
        return bool(TRACK_CAR.search(name))

    def worth(self, kind, label):
        """What it costs here as good as new: the game's own prices span too much for a small purse."""
        lo, hi = CLASSES[kind]["car"]
        if kind in ("club", "touring") and not TRACK_CAR.search(self.cars[label]["name"]):
            return int(min(hi, max(lo * 1.4, self.cars[label]["price"])))
        k = CLASSES[kind]
        return int(lo + (hi - lo) * (self.strength(label) - k["low"]) / (k["high"] - k["low"]))

    def home(self, label):
        """The class a car belongs to: the first one it may start in."""
        return next((k for k in ORDER if self.fits(k, label)), "")


def price(world, car):
    """A used car: its worth, less for its distance and for its state."""
    new = world.worth(world.home(car["label"]) or "club", car["label"])
    return int(round(new * (0.40 + 0.60 * car["cond"] / 100.0) * (1 - 0.45 * min(car["km"], 200000) / 200000.0), -1 if new < 20000 else -2))


# ------------------------------------------------------------------ draws
def draw(state, *what):
    return random.Random("/".join(str(x) for x in (state["seed"],) + what))


def mid(v, lo, hi):
    return max(lo, min(hi, v))


def colour(world, label, r):
    c = world.colours.get(label)
    return r.choice(sorted(c)) if c else 0


# ------------------------------------------------------------------ the beginning
def first_cars(world, seed):
    """Three old small cars to choose from, of three makers."""
    r = draw({"seed": seed}, "first")
    old = [l for l in world.pools["club"] if world.strength(l) <= 98 and 0 < world.cars[l]["year"] <= 1999 and world.cars[l]["price"] <= 17000]
    old = old or world.pools["club"][:30]
    out, makers = [], set()
    for l in r.sample(old, len(old)):
        if world.cars[l]["maker"] in makers and len({world.cars[x]["maker"] for x in old}) >= 3:
            continue
        makers.add(world.cars[l]["maker"])
        out.append({"label": l, "colour": colour(world, l, r), "km": r.randrange(70, 190) * 1000 + r.randrange(1000), "cond": r.randrange(70, 88)})
        if len(out) == 3:
            break
    return out


def person(i):
    return {"form": 0.0, "talent": DRIVERS[i]["talent"], "heat": 0, "respect": 0, "met": 0, "ahead": 0, "behind": 0, "row": 0, "last": "", "team": "", "titles": 0, "talk": i, "moved": 0}


def begin(world, seed, first=0, rivals="auto", length="normal"):
    if not world.pools["club"] or not world.tracks:
        raise Fail("The game has not written its list of cars yet: start it once", "cars")
    cars = first_cars(world, seed)
    c = dict(cars[mid(first, 0, len(cars) - 1)], id=1, races=0, wins=0)
    state = {"version": VERSION, "seed": seed, "gen": 0, "rivals": rivals, "length": length, "year": 1, "class": "club", "open": ["club"], "money": FIRST_MONEY, "fame": 5,
             "level": -6.0, "places": [], "cars": [c], "car": 1, "next_car": 2, "seat": None, "people": [person(i) for i in range(len(DRIVERS))], "sold": [], "news": [],
             "history": [], "sponsors": [], "call": None, "over": False, "choices": [], "lately": []}
    season(state, world)
    return state


# ------------------------------------------------------------------ a season
def own_car(state):
    return next((c for c in state["cars"] if c["id"] == state["car"]), None)


def drives(state, rnd):
    """The car the player has in a race: the guest race's, the team's or their own."""
    return rnd["car"] if rnd["kind"] == "guest" else state["seat"]["car"] if state["seat"] else own_car(state)


def laps(track, kind, length):
    km = TRACKS[track][0]
    n = int(round(CLASSES[kind]["minutes"] * LENGTHS[length] * CLASSES[kind]["kmh"] / 60.0 / km))
    return mid(n, 1 if km > 10 or length == "short" else 2, 60)


def calendar(state, world, kind):
    """The tracks of a season: the last one is a great one, no place twice, rain once at most."""
    r, letter = draw(state, state["year"], "calendar"), LETTER[kind]
    may = [t for t in sorted(TRACKS) if t in world.tracks and letter in TRACKS[t][1].lower()] or [t for t in sorted(TRACKS) if t in world.tracks] or sorted(world.tracks)[:1]
    ends = [t for t in may if t in TRACKS and letter.upper() in TRACKS[t][1]] or may
    lately = state["lately"]
    last = r.choice([t for t in ends if t not in lately] or ends)
    n, out, wet, places = CLASSES[kind]["races"] - 1, [], False, {SAME.get(last, last)}
    rest = sorted(r.sample(may, len(may)), key=lambda t: t in lately)
    if state["year"] == 1 and kind == "club":                             # the very first race: a short, kind one
        rest.sort(key=lambda t: t not in ("autumn", "tsukuba", "deepforest"))
    for again in (False, True):
        for t in rest:
            rain = t in TRACKS and TRACKS[t][2] == "wet"
            if len(out) == n or (not again and (SAME.get(t, t) in places or (rain and wet) or t == last)):
                continue
            out.append(t)
            places.add(SAME.get(t, t))
            wet = wet or rain
    while len(out) < n:                                                   # (a release with hardly any track)
        out.append(r.choice(may))
    head, tail = (out[:1], out[1:]) if state["year"] == 1 and kind == "club" else ([], out)
    r.shuffle(tail)
    return head + tail + [last]


def centre(state, world, kind):
    """What the field is built around: half the class, half the player's car."""
    k, seat = CLASSES[kind], state["seat"]
    been = sum(1 for h in state["history"] if h["class"] == kind)
    want = k["mid"] * (0.97 + 0.03 * min(been, 4))
    mine = seat["car"] if seat else own_car(state)
    if mine and world.fits(kind, mine["label"]):
        want = math.sqrt(want * world.strength(mine["label"]))
    return mid(want * (1 + 0.006 * level(state)), k["low"] * 1.02, k["high"] * 0.97)


def allowed(state, world, label):
    """Whether a car may start this season: one of the class that doesn't leave the field standing."""
    return world.fits(state["class"], label) and world.strength(label) <= state["most"]


def level(state):
    return FIXED.get(state["rivals"], state["level"])


def likes(d, car):
    p, (a, b) = DRIVERS[d], DRIVERS[d]["years"]
    return not p["makers"] or (car["maker"] in p["makers"] and (not b or a <= car["year"] <= b))


def pick_car(world, kind, want, r, taken, liked=None):
    """A car of a class about as strong as `want`; one that is liked, and that nobody has yet, where there is one."""
    pool = world.pools[kind]
    near = [l for l in pool if want / 1.06 <= world.strength(l) <= want * 1.06]
    if len(near) < 6:
        near = sorted(pool, key=lambda l: abs(world.strength(l) - want))[:6]
    free = [l for l in near if l not in taken] or near
    fond = [l for l in free if liked and liked(world.cars[l])]
    return r.choice(fond or free)


def share(state, d, team):
    """What a driver's car is worth against the middle of the field: talent finds money, and so does a team."""
    return 1 + 0.055 * state["people"][d]["talent"] + (0.012 * (TEAMS[team]["rank"] - 1) if team else -0.006)


def entry(state, world, kind, d, want, r, taken, team=""):
    t = TEAMS.get(team)
    s = want * (share(state, d, team) + r.gauss(0, 0.016))
    liked = (lambda c: c["maker"] in t["makers"]) if t and t["makers"] else (lambda c: likes(d, c))
    label = pick_car(world, kind, s, r, taken, liked)
    taken.add(label)
    return {"d": d, "car": label, "colour": colour(world, label, r), "team": team}


def field(state, kind):
    """The eleven of a season: those who know the player best come along, the rest as their talent suits the class."""
    r, people, before = draw(state, state["year"], "field"), state["people"], {e["d"] for e in state.get("grid", [])}
    same = bool(state["history"]) and state["history"][-1]["class"] == kind
    rank = []
    for d in range(len(DRIVERS)):
        w = people[d]["heat"] * (1.0 if d in before else 0.35) + r.uniform(0, 26) + (22 if d in before and same else 0) + ORDER.index(kind) * people[d]["talent"] * 9
        rank.append((-w, d))
    return sorted(d for _, d in sorted(rank)[:FIELD - 1])


def seats(state, kind, who):
    """The teams of a class and who of the field drives for them, the best for the best; the player's own team has a seat less."""
    r = draw(state, state["year"], "seats")
    teams = [t for t in sorted(TEAMS, key=lambda t: (-TEAMS[t]["rank"], t)) if kind in TEAMS[t]["classes"]]
    free = [t for t in teams for _ in range(2 if TEAMS[t]["rank"] < 3 else 1)][:8]
    if state["seat"] and state["seat"]["team"] in free:
        free.remove(state["seat"]["team"])
    out, left = {}, sorted(who, key=lambda d: -(state["people"][d]["talent"] + r.gauss(0, 0.35)))
    for d in list(left):                                                  # who had a good place stays there, as a rule
        t = state["people"][d]["team"]
        if t in free and r.random() < 0.7:
            out[d] = t
            free.remove(t)
            left.remove(d)
    for d, t in zip(left, free):
        out[d] = t
    return out


def season(state, world):
    """A new season in state["class"], with state["seat"] or the player's own car."""
    state["base"] = level(state)
    state["most"] = round(centre(state, world, state["class"]) * 1.25, 1)
    kind, year = state["class"], state["year"]
    k, r, want = CLASSES[kind], draw(state, year, "grid"), centre(state, world, kind)
    who, old, taken = field(state, kind), {e["d"]: e for e in state.get("grid", [])}, set()
    mine = state["seat"]["car"] if state["seat"] else own_car(state)
    if mine:
        taken.add(mine["label"])
    where = seats(state, kind, who)
    grid = []
    for d in who:
        p, team, was = state["people"][d], where.get(d, ""), state["people"][d]["team"]
        e = entry(state, world, kind, d, want, r, taken, team)
        o = old.get(d)
        if o and o["team"] == team and world.fits(kind, o["car"]) and 0.95 < world.strength(o["car"]) / world.strength(e["car"]) < 1.06 and r.random() < 0.7:
            e.update({"car": o["car"], "colour": o["colour"]})               # known by the car, too
            if o.get("old"):
                e["old"] = o["old"]
        p["team"] = team
        p.pop("new", None)
        if was and team and was != team:
            p["new"] = 1                                                    # the race it is news at
        grid.append(e)
    for c in state["sold"]:
        if c["where"] != "away" and not any(e.get("old") == c["id"] for e in grid):
            c["where"], c["at"] = "away", [year, 0]
    tracks = calendar(state, world, kind)
    state["lately"] = tracks
    rounds, step = [], 1
    for i, t in enumerate(tracks):
        if i == (len(tracks) + 1) // 2:
            rounds.append(guest(state, world, kind, step, who))
            step += 1
        rounds.append(race(state, kind, t, step, k["prize"]))
        step += 1
    state.update({"grid": grid, "rounds": rounds, "step": 1, "over": False, "choices": [], "call": None, "called": False, "sponsors": [], "week": 0})
    for d in who:                                                         # the players' eyes: who is new, who changed
        if state["people"][d].get("new") and state["people"][d]["met"]:
            tell(state, "move", d, state["people"][d]["team"])
    market(state, world)
    offers(state, world)
    plan(state, world)


def race(state, kind, track, step, win):
    extra = TRACKS[track][2] if track in TRACKS else ""
    dusk = extra == "dusk"
    return {"step": step, "kind": "race", "class": kind, "track": track, "laps": laps(track, kind, state["length"]) if track in TRACKS else 3, "wet": extra == "wet",
            "night": extra == "night", "time": "17:00" if dusk else "12:00", "clock": 15 if dusk else 1, "long": kind == "endurance", "prize": win}


def guest(state, world, kind, step, who):
    """The race in the middle: a team lends a car of another class. No points, good money, other people."""
    r, other = draw(state, state["year"], "guest"), GUEST[kind]
    tracks = [t for t in sorted(TRACKS) if t in world.tracks and LETTER[other] in TRACKS[t][1].lower() and TRACKS[t][2] != "wet" and TRACKS[t][0] < 7] or sorted(world.tracks)
    rnd = race(state, other, r.choice(tracks), step, 2 * CLASSES[kind]["prize"])
    want, taken = CLASSES[other]["mid"], set()
    teams = [t for t in sorted(TEAMS) if other in TEAMS[t]["classes"]]
    team = r.choice(teams)
    car = pick_car(world, other, want * 1.02, r, taken, (lambda c: c["maker"] in TEAMS[team]["makers"]) if TEAMS[team]["makers"] else None)
    taken.add(car)
    others = [d for d in range(len(DRIVERS)) if d not in who]
    others = sorted(r.sample(others, min(FIELD - 1, len(others))))
    rnd.update({"kind": "guest", "team": team, "car": {"label": car, "colour": colour(world, car, r)}, "grid": [entry(state, world, other, d, want, r, taken) for d in others]})
    return rnd


def grid_of(state, rnd):
    return rnd["grid"] if rnd["kind"] == "guest" else state["grid"]


def tell(state, what, *args):
    """What happened, newest first."""
    state["news"].insert(0, [what, state["year"], state.get("step", 1)] + list(args))
    del state["news"][24:]


# ------------------------------------------------------------------ the races to come
def skill(state, kind, d):
    """What the cars were chosen for (base) is in the cars; what was learned since is in the drivers."""
    p = state["people"][d]
    return mid(CLASSES[kind]["skill"] + 7 * p["talent"] + 5 * p["form"] + 0.02 * p["heat"] + 0.7 * level(state) + level(state) - state["base"], 45, 100)


def pace(state, world, kind, e):
    """How fast a driver with a car is: a car a tenth stronger is worth about sixteen points of skill."""
    return 0.25 * math.log(world.strength(e["car"])) + 0.0015 * skill(state, kind, e["d"])


def start_place(state, rnd, r):
    """Where the player starts: about where they finish of late, a little further back; a worn car costs places."""
    late = state["places"][-3:]
    at = 4.5 + 0.55 * ((sum(late) / len(late) if late else 7) - 1) + r.uniform(-1, 1)
    if rnd["kind"] == "guest":
        return mid(int(round(at + 2)), 3, FIELD)
    car = own_car(state) if not state["seat"] else None
    if car:
        at += 3 if car["cond"] < 40 else 2 if car["cond"] < 58 else 1 if car["cond"] < 72 else 0
    return mid(int(round(at)), 1, FIELD)


def left(state):
    """The races that still count for the table."""
    return [x for x in state["rounds"] if x["step"] >= state["step"] and x["kind"] == "race" and "done" not in x]


def table(state):
    """[{"d", "points", "wins", "last"}], the first first. last: the place in the race before."""
    rows, give = {PLAYER: {"d": PLAYER, "points": 0, "wins": 0, "best": 99, "last": 0}}, state.get("points") or POINTS
    for e in state["grid"]:
        rows[e["d"]] = {"d": e["d"], "points": 0, "wins": 0, "best": 99, "last": 0}
    for x in state["rounds"]:
        if x["kind"] != "race" or "done" not in x:
            continue
        for row in rows.values():
            row["last"] = 0
        for place, n in enumerate(x["done"]["order"], 1):
            row = rows[PLAYER if n == 0 else state["grid"][n - 1]["d"]]
            row["points"] += give[place - 1] if place <= len(give) else 0
            row["wins"] += place == 1
            row["best"], row["last"] = min(row["best"], place), place
    return sorted(rows.values(), key=lambda x: (-x["points"], -x["wins"], x["best"], x["d"] if x["d"] != PLAYER else 0))


def place_of(rows, d):
    return next(i for i, x in enumerate(rows, 1) if x["d"] == d)


def foil(state, rnd, r):
    """Who speaks before a race, and about what: (number of the entry, the reason)."""
    if rnd["kind"] == "guest":
        n = r.randrange(len(rnd["grid"])) + 1
        return n, "guest"
    win = (state.get("points") or POINTS)[0]                              # (a championship has its own)
    rows, togo, before = table(state), len([x for x in left(state) if x["step"] >= rnd["step"]]), next((x for x in reversed(state["rounds"]) if "done" in x and x["kind"] == "race"), None)
    me = next(x for x in rows if x["d"] == PLAYER)
    best, n = None, 0
    for i, e in enumerate(state["grid"], 1):
        p, row, why, w = state["people"][e["d"]], next(x for x in rows if x["d"] == e["d"]), "", 0
        gap, near_top = abs(row["points"] - me["points"]), max(place_of(rows, e["d"]), place_of(rows, PLAYER)) <= 3
        if togo == 1 and near_top and gap <= win - 1 and rows[0]["points"] - min(row["points"], me["points"]) <= win - 1:
            why, w = "last", 100 - gap
        elif p.get("seat"):
            why, w = "seat", 90
        elif p.get("hit"):
            why, w = "hit", 60 + p["hit"]
        elif e.get("old") and not p.get("said_old"):
            why, w = "oldcar", 85
        elif 1 < togo <= 3 and near_top and gap <= 0.6 * win * togo:
            why, w = "title", 70 - gap
        elif p.get("new") and p["met"] and rnd["step"] - p["new"] <= 1:
            why, w = "newteam", 55
        elif rnd["wet"]:
            why, w = "rain", 40
        elif not p["met"]:
            why, w = "first", 34
        elif p["row"] >= 3:
            why, w = "streak", 32
        elif p["last"] and before:
            why, w = p["last"], 30
        else:
            why, w = "cold", 20
        w += 0.35 * p["heat"] + r.uniform(0, 14) - (24 if before and before.get("foil") == i else 0)
        if best is None or w > best:
            best, n, reason = w, i, why
    return n, reason


def plan(state, world):
    """Fills in the races still to come. Called after every change; what has been driven stays as it was."""
    if state["over"]:
        return
    for x in state["rounds"]:
        if x["step"] < state["step"] or "done" in x:
            continue
        r = draw(state, state["year"], "start", x["step"])
        grid = grid_of(state, x)
        order = sorted(range(1, len(grid) + 1), key=lambda i: -(pace(state, world, x["class"], grid[i - 1]) + r.gauss(0, 0.005)))
        at = start_place(state, x, r)
        order.insert(at - 1, 0)
        n, why = foil(state, x, draw(state, state["year"], "foil", x["step"]))
        x.update({"start": at, "order": order, "foil": n, "why": why, "line": state["people"][grid[n - 1]["d"]]["talk"]})


# ------------------------------------------------------------------ a race was driven
def simulate(state, world, rnd, pos):
    """The others in the order they come in, the player at `pos` (0: not there)."""
    r, grid = draw(state, state["year"], "race", rnd["step"]), grid_of(state, rnd)
    order = sorted(range(1, len(grid) + 1), key=lambda i: -(pace(state, world, rnd["class"], grid[i - 1]) + r.gauss(0, 0.007)))
    if pos:
        order.insert(mid(pos, 1, len(order) + 1) - 1, 0)
    return order


def prizes(rnd):
    """What each place of a race pays."""
    return [int(round(rnd["prize"] * p, -1)) for p in PRIZES]


def whole(order, rnd, state):
    """The order the game wrote down, if it is one of these entries."""
    n = len(grid_of(state, rnd)) + 1
    return isinstance(order, list) and sorted(order) == list(range(n))


def current(state):
    return next((x for x in state["rounds"] if x["step"] == state["step"]), None) if not state["over"] else None


def settle(state, world, step, pos, order=None, ms=0, hits=0, more=False):
    """The race `step` was finished on `pos`. Returns what it brought. more: the next one was driven too, as it was planned before this one."""
    x = current(state)
    if x is None or x["step"] != step:
        raise Fail("This race is not the next one", "order")
    if whole(order, x, state):
        pos = order.index(0) + 1
    else:
        pos = mid(pos, 1, len(grid_of(state, x)) + 1)
        order = simulate(state, world, x, pos)
    car = drives(state, x)
    x["done"] = {"pos": pos, "order": order, "ms": ms, "drove": car["label"], "start": x["start"]}
    slip = {"step": step, "pos": pos, "start": x["start"], "prize": 0, "entry": 0, "service": 0, "wage": 0, "sponsors": [], "points": 0, "kind": x["kind"]}
    slip["prize"] = prizes(x)[pos - 1]
    k = CLASSES[state["class"]]
    if x["kind"] == "race":
        slip["points"] = POINTS[pos - 1]
        state["places"].append(pos)
        del state["places"][:-6]
        if state["seat"]:
            slip["prize"], slip["wage"] = int(round(slip["prize"] * 0.2, -1)), state["seat"]["wage"]
        else:
            slip["entry"], slip["service"] = k["entry"], int(round(k["service"] * (1 + 0.06 * min(hits, 12)), -1))
            car["cond"] = max(5, car["cond"] - int(round(k["worn"] * LENGTHS[state["length"]] ** 0.5)) - min(hits, 12) // 2)
            km = TRACKS.get(x["track"], (4,))[0] * x["laps"]
            car["km"] += int(km + 0.5)
            car["races"] += 1
            car["wins"] += pos == 1
        remember(state, x, hits)
        slip["sponsors"] = wished(state, world, x)
        learn(state, pos)
    else:
        for n, e in enumerate(x["grid"], 1):
            state["people"][e["d"]]["met"] += 1
    state["people"][grid_of(state, x)[x["foil"] - 1]["d"]]["talk"] += 1
    before = state["money"]
    state["money"] += slip["prize"] + slip["wage"] - slip["entry"] - slip["service"] + sum(p for _, p in slip["sponsors"])
    if state["money"] < 0 <= before:
        tell(state, "loan", -state["money"])
    slip["money"] = state["money"]
    slip["table"] = place_of(table(state), PLAYER)
    x["done"]["slip"] = slip
    onward(state, world, not more)
    slip["words"] = after(state, x)
    return slip


def sit_out(state, world):
    """The next race without the player."""
    x = current(state)
    if x is None:
        raise Fail("There is no race left", "none")
    if x["kind"] == "race":
        x["done"] = {"pos": 0, "order": simulate(state, world, x, 0), "ms": 0, "drove": "", "start": 0}
        for s in state["sponsors"]:
            if s["wish"] == "row":
                s["have"] = 0
    else:
        x["done"] = {"pos": 0, "order": [], "ms": 0, "drove": "", "start": 0}
    onward(state, world)


def learn(state, pos):
    """How strong the others are, when it is to suit the player: around the third place."""
    quick = 1.5 if state["year"] == 1 and pos > 5 else 1.0                 # nobody knows the player yet
    state["level"] = round(mid(state["level"] + quick * mid((3.4 - pos) * 0.95, -5.0, 2.6), -34.0, 24.0), 2)


def remember(state, x, hits):
    """What the eleven think of it."""
    order, r = x["done"]["order"], draw(state, state["year"], "mood", x["step"])
    me = order.index(0)
    for i, e in enumerate(state["grid"], 1):
        p, at = state["people"][e["d"]], order.index(i)
        near = abs(at - me)
        p["heat"] = mid(p["heat"] + (9 if near == 1 else 4 if near == 2 else -2), 0, 100)
        p["met"] += 1
        if at < me:
            p["ahead"], p["row"], p["last"] = p["ahead"] + 1, 0, "ahead"
        else:
            p["behind"], p["row"], p["last"] = p["behind"] + 1, p["row"] + 1, "behind"
            p["respect"] = mid(p["respect"] + 2, -100, 100)
        p["form"] = round(mid(0.7 * p["form"] + r.gauss(0, 0.22) + (0.1 if p["heat"] > 50 and at > me else 0), -1, 1), 3)
        for once in ("seat", "new", "hit"):                             # said once
            if x["foil"] == i or once == "hit":
                p.pop(once, None)
        if x["foil"] == i and x["why"] == "oldcar":
            p["said_old"] = 1
    if hits >= 2:                                                         # the one behind or in front of the player remembers a touch
        i = order[me + 1] if me + 1 < len(order) else order[me - 1]
        p = state["people"][state["grid"][i - 1]["d"]]
        p["hit"], p["respect"], p["heat"] = min(hits, 10), mid(p["respect"] - 4 * min(hits, 6), -100, 100), mid(p["heat"] + 12, 0, 100)


def after(state, x):
    """What the driver of the day says after the race: (entry, when, line)."""
    order, n, pos = x["done"]["order"], x["foil"], x["done"]["pos"]
    if x["kind"] == "race" and not left(state):
        rows = table(state)
        if rows[0]["d"] == PLAYER:
            return n, "champ", x["line"]
        if rows[0]["d"] == state["grid"][n - 1]["d"]:
            return n, "theirs", x["line"]
    return n, "won" if pos == 1 else "beat" if order.index(0) < order.index(n) else "lost", x["line"]


# ------------------------------------------------------------------ between two races
def onward(state, world, replan=True):
    state["step"] += 1
    state["week"] += 1
    if not left(state) and state["step"] > state["rounds"][-1]["step"]:
        finish(state, world)
        return
    happen(state, world)
    market(state, world)
    offers(state, world)
    if replan:
        plan(state, world)


def happen(state, world):
    """The people go on living: somebody changes teams, a car that was sold turns up again, a team calls."""
    r, kind = draw(state, state["year"], "week", state["step"]), state["class"]
    state["call"] = None
    rows, half = table(state), state["rounds"][len(state["rounds"]) // 2]["step"]
    if state["step"] == half + 1:
        # In the middle of the season one of those the player fights with goes to another team, with a better car.
        still = [e for e in state["grid"] if state["people"][e["d"]]["moved"] < state["year"] - 1] or state["grid"]
        close = sorted(still, key=lambda e: (-state["people"][e["d"]]["heat"] - (15 if place_of(rows, e["d"]) <= 5 else 0) - r.uniform(0, 20), e["d"]))[0]
        teams = [t for t in sorted(TEAMS) if kind in TEAMS[t]["classes"] and t != close["team"] and not (state["seat"] and state["seat"]["team"] == t)]
        if teams:
            team = max(r.sample(teams, min(3, len(teams))), key=lambda t: (TEAMS[t]["rank"], t))
            new = entry(state, world, kind, close["d"], world.strength(close["car"]) / share(state, close["d"], close["team"]) * 1.012, r, {e["car"] for e in state["grid"]}, team)
            close.update({"car": new["car"], "colour": new["colour"], "team": team})
            release(state, close)
            state["people"][close["d"]].update({"team": team, "new": state["step"], "moved": state["year"]})
            tell(state, "move", close["d"], team)
    elif state["step"] > 2 and r.random() < 0.16:
        e = r.choice([e for e in state["grid"] if not e["team"]] or state["grid"])
        new = entry(state, world, kind, e["d"], world.strength(e["car"]) / share(state, e["d"], e["team"]) * 1.02, r, {x["car"] for x in state["grid"]}, e["team"])
        if new["car"] != e["car"]:
            e.update({"car": new["car"], "colour": new["colour"]})
            release(state, e)
            tell(state, "newcar", e["d"], e["car"])
    for c in state["sold"]:
        if c["where"] == "away" and (c["at"][0] < state["year"] or state["step"] - c["at"][1] >= 2) and r.random() < 0.3:
            buyers = [e for e in state["grid"] if not e["team"] and not e.get("old") and world.fits(kind, c["label"])
                      and 0.86 < world.strength(c["label"]) / world.strength(e["car"]) < 1.16]
            c["km"] += r.randrange(900, 9000)
            c["cond"] = mid(c["cond"] + r.randrange(-10, 16), 35, 92)
            if buyers and r.random() < 0.6:
                e = max(buyers, key=lambda e: (state["people"][e["d"]]["heat"], e["d"]))
                e.update({"car": c["label"], "colour": c["colour"], "old": c["id"]})
                state["people"][e["d"]].pop("said_old", None)
                c["where"] = "driver"
                tell(state, "bought", e["d"], c["label"])
            else:
                c["where"] = "market"
                tell(state, "back", c["label"])
            break
    done = [x for x in state["rounds"] if x["kind"] == "race" and "done" in x]
    if not state["seat"] and not state["called"] and len(done) >= 3 and len(left(state)) >= 2 and place_of(rows, PLAYER) <= 4 and r.random() < 0.7:
        state["called"] = True
        team = r.choice([t for t in sorted(TEAMS) if kind in TEAMS[t]["classes"] and TEAMS[t]["rank"] == (3 if place_of(rows, PLAYER) == 1 and kind != "club" else 2)] or ["halden"])
        state["call"] = seat(state, world, kind, team, r)


def release(state, e):
    """The car a driver had from the player goes its own way again."""
    i = e.pop("old", None)
    for c in state["sold"]:
        if c["id"] == i:
            c["where"], c["at"] = "away", [state["year"], state["step"]]


def market(state, world):
    """Six used cars, other ones after every race."""
    r, kind = draw(state, state["year"], "market", state["step"]), state["class"]
    also = [k for k in state["open"] if k != kind and world.pools[k]] or [kind]
    out, taken = [], set()
    for i in range(6):
        k = kind if i < 4 or kind == "club" else also[-1]
        if not world.pools[k]:
            continue
        label = r.choice([l for l in world.pools[k] if l not in taken and (k != kind or allowed(state, world, l))] or world.pools[k])
        taken.add(label)
        age = max(0, 2010 - (world.cars[label]["year"] or 2000))
        km = int(min(190000, (900 + 5200 * min(age, 26)) * r.uniform(0.5, 1.5))) if k in ("club", "touring") and not TRACK_CAR.search(world.cars[label]["name"]) else r.randrange(700, 16000)
        out.append({"label": label, "colour": colour(world, label, r), "km": km, "cond": r.randrange(48, 97)})
    for c in state["sold"]:
        if c["where"] == "market":
            out[-1] = {"label": c["label"], "colour": c["colour"], "km": c["km"], "cond": c["cond"], "yours": c["id"]}
            break
    for c in out:
        c["price"] = price(world, c)
    state["market"] = sorted(out, key=lambda c: (c["price"], c["label"]))


# ------------------------------------------------------------------ what the player does
def buy(state, world, n):
    if not 0 <= n < len(state["market"]):
        raise Fail("There is no such car", "none")
    c = state["market"][n]
    if c["price"] > state["money"]:
        raise Fail("Not enough money", "money")
    if len(state["cars"]) >= 12:
        raise Fail("The garage is full", "full")
    state["money"] -= c["price"]
    del state["market"][n]
    if c.get("yours"):
        state["sold"] = [x for x in state["sold"] if x["id"] != c["yours"]]
    add_car(state, world, c)


def add_car(state, world, c):
    new = {"id": state["next_car"], "label": c["label"], "colour": c["colour"], "km": c["km"], "cond": c["cond"], "races": 0, "wins": 0}
    if c.get("yours"):
        new["again"] = 1
    state["next_car"] += 1
    state["cars"].append(new)
    if not state["seat"] and not state["over"] and allowed(state, world, c["label"]):
        state["car"] = new["id"]
    plan(state, world)
    return new


def find(state, i):
    c = next((c for c in state["cars"] if c["id"] == i), None)
    if c is None:
        raise Fail("There is no such car", "none")
    return c


def sale(world, c):
    return int(round(price(world, c) * 0.82, -1))


def may_sell(state, world, c):
    """The car the season is driven with stays, unless there is another one for it."""
    return bool(state["seat"]) or state["over"] or any(o["id"] != c["id"] and allowed(state, world, o["label"]) for o in state["cars"])


def sell(state, world, i):
    c = find(state, i)
    if not may_sell(state, world, c):
        raise Fail("This car is needed for the season", "needed")
    state["money"] += sale(world, c)
    state["cars"].remove(c)
    state["sold"].append({"id": c["id"], "label": c["label"], "colour": c["colour"], "km": c["km"], "cond": c["cond"], "where": "away", "at": [state["year"], state["step"]]})
    del state["sold"][:-8]
    if state["car"] == i:
        other = [o for o in state["cars"] if allowed(state, world, o["label"])]
        state["car"] = max(other, key=lambda o: (world.strength(o["label"]), o["id"]))["id"] if other else 0
    if state["over"]:
        state["choices"] = choices(state, world)
    plan(state, world)


def repair_cost(world, c):
    return int(round((100 - c["cond"]) * world.worth(world.home(c["label"]) or "club", c["label"]) * 0.0016, -1))


def repair(state, world, i):
    c = find(state, i)
    cost = repair_cost(world, c)
    if cost > state["money"]:
        raise Fail("Not enough money", "money")
    state["money"] -= cost
    c["cond"] = 100
    plan(state, world)


def ride(state, world, i):
    c = find(state, i)
    if not allowed(state, world, c["label"]):
        raise Fail("This car can't start in this season", "class")
    state["car"] = c["id"]
    plan(state, world)


# ------------------------------------------------------------------ the sponsors
def offers(state, world):
    """Three sponsors who would like to, as long as there is a place for one."""
    state["offers"] = []
    togo, kind = left(state), state["class"]
    if len(state["sponsors"]) >= PLACES[kind] or not togo:
        return
    r = draw(state, state["year"], "sponsor", state["step"])
    late = state["places"][-4:]
    usual, m, rows = sum(late) / len(late) if late else 7, len(togo), table(state)
    wishes = ["six", "beat", "gain"] + (["podium", "track"] if usual <= 8 else []) + (["win"] if usual <= 4 else []) + (["row"] if m >= 3 else []) + (["table"] if m >= 3 else [])
    wishes += ["rain"] if any(x["wet"] for x in togo) else []
    wishes += ["old"] if kind == "club" and m >= 2 and not state["seat"] else []
    have = {s["wish"] for s in state["sponsors"]}
    names = [n for n in sorted(SPONSORS) if n not in {s["id"] for s in state["sponsors"]}]
    win = CLASSES[kind]["prize"]
    wishes = [w for w in wishes if w not in have]
    for wish, name in zip(r.sample(wishes, min(3, len(wishes))), r.sample(names, 3)):
        need, arg = 1, None
        if wish == "podium":
            need = mid(round(m * 0.4), 1, 3)
        elif wish == "six":
            need = mid(round(m * 0.55), 1, 4)
        elif wish == "row":
            need = 3
        elif wish == "beat":
            me = place_of(rows, PLAYER)
            arg = r.choice([x["d"] for i, x in enumerate(rows, 1) if x["d"] != PLAYER and (abs(i - me) <= 3 or state["people"][x["d"]]["heat"] > 40)])
            need = mid(round(m * 0.5), 1, 3)
        elif wish == "track":
            arg = r.choice(togo)["track"]
        elif wish == "gain":
            arg = r.choice((3, 4, 5))
        elif wish == "old":
            arg, need = r.choice((1980, 1990)), 2
        elif wish == "table":
            arg = mid(int(usual) - 1, 3, 8)
        pay = win * WISHES[wish] * (0.5 + 0.25 * need) * r.uniform(0.85, 1.2) * (1 + state["fame"] / 250.0)
        state["offers"].append({"id": name, "wish": wish, "arg": arg, "need": need, "have": 0, "pay": int(round(pay, -2 if pay > 5000 else -1))})


def sign(state, world, n):
    if not 0 <= n < len(state["offers"]) or len(state["sponsors"]) >= PLACES[state["class"]]:
        raise Fail("There is no such offer", "none")
    state["sponsors"].append(state["offers"][n])
    offers(state, world)


def wished(state, world, x):
    """What the race did for the sponsors; those whose wish is met pay and are done."""
    done, pos, out = x["done"], x["done"]["pos"], []
    order = done["order"]
    for s in list(state["sponsors"]):
        w, hit = s["wish"], False
        if w == "podium":
            hit = pos <= 3
        elif w == "win":
            hit = pos == 1
        elif w == "six":
            hit = pos <= 6
        elif w == "row":
            hit = pos <= 6
            if not hit:
                s["have"] = 0
        elif w == "beat":
            i = next((i for i, e in enumerate(state["grid"], 1) if e["d"] == s["arg"]), 0)
            hit = bool(i) and order.index(0) < order.index(i)
        elif w == "track":
            hit = pos <= 3 and x["track"] == s["arg"]
        elif w == "gain":
            hit = done["start"] - pos >= s["arg"]
        elif w == "old":
            hit = 0 < world.cars.get(done["drove"], {}).get("year", 0) < s["arg"]
        elif w == "rain":
            hit = x["wet"] and pos <= 6
        elif w == "table":
            hit = not left(state) and place_of(table(state), PLAYER) <= s["arg"]
        s["have"] += bool(hit)
        if s["have"] >= s["need"]:
            state["sponsors"].remove(s)
            out.append([s["id"], s["pay"]])
            tell(state, "paid", s["id"], s["pay"])
    return out


# ------------------------------------------------------------------ the teams
def seat(state, world, kind, team, r, years=0):
    t, k = TEAMS[team], CLASSES[kind]
    goal = GOALS[t["rank"]][min(years, 2)]
    been = sum(1 for h in state["history"] if h["class"] == kind)
    want = k["mid"] * (1 + 0.03 * min(been, 3)) * (0.985 + 0.02 * t["rank"])
    label = pick_car(world, kind, want, r, {e["car"] for e in state["grid"]} if kind == state["class"] else set(), (lambda c: c["maker"] in t["makers"]) if t["makers"] else None)
    wage = int(round(k["wage"] * (0.7 + 0.2 * t["rank"] + 0.1 * min(years, 3)), -2))
    out = {"team": team, "goal": goal, "wage": wage, "bonus": int(round(k["prize"] * (0.35 + 0.35 * t["rank"]), -2)), "years": years, "class": kind,
           "car": {"label": label, "colour": colour(world, label, r)}}
    if kind == state["class"]:                                           # somebody of the field has to go for it
        there = [e for e in state["grid"] if e["team"] == team]
        if there:
            rows = table(state)
            out["takes"] = max(there, key=lambda e: place_of(rows, e["d"]))["d"]
    return out


def take_seat(state, s):
    """The player is in; who sat there looks for another place and doesn't forget it."""
    d = s.pop("takes", None)
    state["seat"] = s
    if d is not None:
        p = state["people"][d]
        p.update({"seat": 1, "team": "", "heat": mid(p["heat"] + 25, 0, 100), "respect": mid(p["respect"] - 15, -100, 100)})
        for e in state["grid"]:
            if e["d"] == d:
                e["team"] = ""
        tell(state, "taken", d)


def answer(state, world, yes):
    """A team called in the middle of the season."""
    if not state["call"]:
        raise Fail("Nobody has called", "none")
    s, state["call"] = state["call"], None
    if yes:
        take_seat(state, s)
        offers(state, world)
    plan(state, world)


# ------------------------------------------------------------------ after the last race
def finish(state, world):
    rows, kind, r = table(state), state["class"], draw(state, state["year"], "end")
    me, first = place_of(rows, PLAYER), rows[0]["d"]
    state["over"], state["call"], state["offers"] = True, None, []
    tell(state, "title", first)
    won = {"year": state["year"], "class": kind, "place": me, "points": next(x["points"] for x in rows if x["d"] == PLAYER), "wins": next(x["wins"] for x in rows if x["d"] == PLAYER),
           "team": state["seat"]["team"] if state["seat"] else "", "first": first,
           "car": (state["seat"]["car"] if state["seat"] else own_car(state) or {"label": ""})["label"]}
    state["history"].append(won)
    if first != PLAYER:
        state["people"][first]["titles"] += 1
    for s in state["sponsors"]:
        tell(state, "gone", s["id"])
    state["sponsors"] = []
    if state["seat"]:
        s = state["seat"]
        s["met"] = me <= s["goal"]
        if s["met"]:
            state["money"] += s["bonus"]
            tell(state, "met", s["team"], s["bonus"])
        else:
            tell(state, "missed", s["team"])
    state["fame"] = mid(state["fame"] + (7 - me) * (3 + ORDER.index(kind)), 0, 100)
    again = sum(1 for h in state["history"] if h["class"] == kind)
    for k in UP[kind]:
        if k not in state["open"] and (me <= 5 or again >= 2) and not (kind == "gt" and k == "proto" and me > 3 and again < 2):
            state["open"].append(k)
    if state["money"] < 0:                                                # the club forgets half of what is owed
        state["money"] = int(state["money"] / 2)
    enough = CLASSES[state["open"][-1]]["car"][1]                         # more than the dearest car: half of the rest is tax
    if state["money"] > enough * 1.1:
        tax = int(round((state["money"] - enough) / 2, -2))
        state["money"] -= tax
        tell(state, "tax", tax)
    for p in state["people"]:                                             # a winter
        p["heat"], p["form"] = int(p["heat"] * 0.8), round(r.gauss(0, 0.25), 3)
        p["talent"] = round(mid(p["talent"] + r.gauss(0, 0.06), -1, 1), 3)
        p.pop("hit", None)
    for c in state["cars"]:
        if c["cond"] < 25:
            c["cond"] = 45
            tell(state, "patch")
    state["choices"] = choices(state, world)


def choices(state, world):
    """The offers for the next season, the highest class first. There is always one that costs nothing."""
    r, here = draw(state, state["year"], "choices"), state["class"]
    me, was = state["history"][-1]["place"], state["seat"]
    higher = [k for k in ORDER if k in state["open"] and ORDER.index(k) > ORDER.index(here)]
    out = []

    def team(kind, rank, but=()):
        may = [t for t in sorted(TEAMS) if kind in TEAMS[t]["classes"] and t not in but]
        near = sorted(may, key=lambda t: (abs(TEAMS[t]["rank"] - rank), t))
        best = [t for t in near if abs(TEAMS[t]["rank"] - rank) == abs(TEAMS[near[0]]["rank"] - rank)] if near else []
        return r.choice(best) if best else None
    rank = 1 + (me <= 3) + (state["fame"] >= 60)
    if higher and world.pools[higher[0]]:
        t = team(higher[0], max(1, rank - 1) if state["fame"] < 80 else rank)
        if t:
            out.append(dict(seat(state, world, higher[0], t, r), kind="seat"))
    stays = was and was.get("met")
    if stays:
        out.append(dict(seat(state, world, here, was["team"], r, was["years"] + 1), kind="seat"))
        out[-1].pop("takes", None)
    elif me <= 8 or not higher:
        t = team(here, rank if me <= 8 else 1, (was["team"],) if was else ())
        if t:
            out.append(dict(seat(state, world, here, t, r), kind="seat"))
    for k in (higher[:1] or []) + [here] + [k for k in ORDER if k in state["open"] and k != here and k not in higher[:1]]:
        own = [c for c in state["cars"] if world.fits(k, c["label"])]
        if len(out) >= 4 or not world.pools[k]:
            break
        if own:
            best = max(own, key=lambda c: (world.strength(c["label"]) * (0.7 + 0.3 * c["cond"] / 100), c["id"]))
            out.append({"kind": "own", "class": k, "car": {"id": best["id"], "label": best["label"], "colour": best["colour"]}})
        else:
            may = []
            for l in world.pools[k]:
                c = {"label": l, "colour": colour(world, l, r), "km": r.randrange(2000, 60000), "cond": r.randrange(60, 92)}
                c["price"] = price(world, c)
                if c["price"] <= state["money"] * 0.85:
                    may.append(c)
            if may:
                best = max(r.sample(may, min(6, len(may))), key=lambda c: (world.strength(c["label"]), c["label"]))
                out.append({"kind": "own", "class": k, "buy": best})
    if not any(c["kind"] == "seat" for c in out):
        out.append(dict(seat(state, world, here, team(here, 1), r), kind="seat"))
    return sorted(out, key=lambda c: -ORDER.index(c["class"]))[:4] if any(c["kind"] == "seat" for c in sorted(out, key=lambda c: -ORDER.index(c["class"]))[:4]) else out[:4]


def choose(state, world, n):
    if not state["over"] or not 0 <= n < len(state["choices"]):
        raise Fail("There is no such offer", "none")
    c = state["choices"][n]
    if c["kind"] == "own" and "buy" in c and c["buy"]["price"] > state["money"]:
        raise Fail("Not enough money", "money")
    been = state["class"]
    state["seat"] = None
    if c["kind"] == "seat":
        take_seat(state, {k: v for k, v in c.items() if k != "kind"})
    elif "buy" in c:
        state["money"] -= c["buy"]["price"]
        state["car"] = add_car(state, world, c["buy"])["id"]
    else:
        state["car"] = c["car"]["id"]
    before = {e["d"] for e in state["grid"]}
    state["year"] += 1
    state["class"], state["step"] = c["class"], 1
    season(state, world)
    if c["class"] != been:
        for e in state["grid"]:
            if e["d"] in before and state["people"][e["d"]]["heat"] >= 25:
                tell(state, "up", e["d"])


# ------------------------------------------------------------------ another game than the one it was begun with
def lost(state, world):
    """The cars and tracks still needed that this install doesn't have: another release of the game, a car of a mod that was taken out."""
    cars = [e["car"] for e in state["grid"]] + [c["label"] for c in state["cars"]]
    cars += [x[k]["label"] for x in [state["seat"], state["call"]] + state["choices"] if x for k in ("car", "buy") if k in x]
    for x in state["rounds"]:
        if x["kind"] == "guest":
            cars += [x["car"]["label"]] + [e["car"] for e in x["grid"]]
    tracks = [x["track"] for x in state["rounds"] if "done" not in x]
    return sorted({l for l in cars if l not in world.cars}), sorted({t for t in tracks if t not in world.tracks})


def prune(state, world):
    """Used cars that aren't in this game leave the market: nobody has paid for them."""
    for k in ("market", "sold"):
        if any(c["label"] not in world.cars for c in state.get(k, [])):
            state[k] = [c for c in state[k] if c["label"] in world.cars]


# ------------------------------------------------------------------ older careers
def newer(state):
    """Written by a later version of the port: it can hold what this one doesn't know."""
    return isinstance(state, dict) and isinstance(state.get("version"), int) and state["version"] > VERSION


SHAPE = (((list,), "cars choices grid history lately news offers open people places rounds sold sponsors"), ((int,), "car gen next_car seed step week year"),
         ((int, float), "base fame level money most"), ((str,), "class length rivals"), ((dict, type(None)), "call seat"), ((bool,), "over"))


def upgrade(state):
    """A career of an older version as this one has it; None: it can't be read."""
    if not isinstance(state, dict) or not isinstance(state.get("version"), int) or not 1 <= state["version"] <= VERSION:
        return None
    for kinds, keys in SHAPE:
        if any(type(state.get(k)) not in kinds for k in keys.split()):
            return None
    if "cup" not in state and (type(state.get("market")) is not list or "called" not in state):
        return None
    n = len(state["rounds"])
    if not n or [x.get("step") if isinstance(x, dict) else 0 for x in state["rounds"]] != list(range(1, n + 1)) or not 1 <= state["step"] <= n + 1 or not 0 < state["gen"] <= 0xFFF:
        return None
    return state if state["class"] in CLASSES and state["length"] in LENGTHS and state["rivals"] in ("auto", "easy", "normal", "hard") and len(state["people"]) == len(DRIVERS) else None
