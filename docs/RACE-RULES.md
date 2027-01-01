# Race rules

A mod can say what happens in a race and when: who drives too slowly loses power, the last one is out, the leader carries ballast. Eight
come with the port: **Mods** > **Race rules**.

They work in Arcade, in A-Spec and in races from the race maker. Not in LAN races and online, in replays, in licence tests and special
events, or in the port's own career races. Asia 2.01 has no race rules.

**Your own:** type a name there and press **New**. A small example opens in your text editor. Save it and the game takes it at once, also in
the middle of a race. A mistake is shown on the screen with its line.

## The file

A set of rules is a folder in `GT5\mods`:

| File | What it is |
|---|---|
| `rules.txt` | The rules |
| `mod.json` | Its name in the launcher and its switch |
| `texts.txt` | Its words in other languages, see below. Optional. |

```
# Whoever drives too slowly loses power.
let armed = 0

show "Stay above (km/h)" 100 if armed

start
  say "Stay above 100 km/h"

when speed > 100
  armed = 1

when armed and speed < 100 for 2 s
  armed = 0
  power 20% for 6 s
  say "Too slow"
```

What stands below a line and further in belongs to it. Everything after `#` is a note.

## When

| Line | When what is below it happens |
|---|---|
| `start` | The race begins |
| `when speed > 100` | Each time this becomes true |
| `when speed < 100 for 2 s` | Each time it has been true for two seconds |
| `every 10 s` | Every ten seconds |
| `always` | All the time, about 60 times a second. `dt` is the time since the last one, in seconds. |

## What

| Line | What it does |
|---|---|
| `say "Too slow"` | Words in the middle of the screen, for four seconds. `say "Too slow" for 2 s` for two (1 to 20). |
| `power 50%` | The engine's power, 0 to 200 |
| `weight 200 kg` | More weight, or less: -300 to 1000 |
| `view 90` | The camera, turned by so many degrees: -180 to 180 |
| `mirror` | The picture mirrored, left and right swapped |
| `nohud` | No displays |
| `score = score + 1` | Changes a number of your own |
| `if place == 1` | What is below it only happens if this is true. `else` for the other case. |

With `for 5 s` behind it, an effect ends by itself. Without, it stays until the finish or until another line changes it; `mirror off` and
`nohud off` end those two. With several rules at once, power is multiplied and weight is added up.

## Numbers of your own

`let score = 0` begins anew in every race. `keep record = 0` stays from race to race (in `GT5\rules`). Both stand at the start of a line, before
anything uses them.

`say` and `show` take up to 160 characters.

`show "Score" score` puts a line over the race, four at most. `show "Best" time record` writes it as a time, `show "Score" score if lap > 1`
shows it only then.

Numbers also go into words: `say "{speed} km/h"`, `say "{score:1} points"` with one digit after the point (0 to 3), `say "{lap_time:time}"` as a time.

## Numbers of the race

| Name | What it is |
|---|---|
| `speed` | km/h |
| `rpm`, `gear` | Engine speed; the gear |
| `throttle`, `brake`, `handbrake` | 0 to 100 |
| `steer` | -100 (left) to 100 (right) |
| `boost`, `fuel` | Boost of the turbo; fuel in the tank |
| `side_g`, `front_g` | Forces on the driver, in g |
| `slide` | How far the car slides sideways, in degrees |
| `lap`, `laps` | This lap; laps of the race |
| `place`, `cars` | Position; cars in the race |
| `lap_time`, `last_lap`, `best_lap`, `race_time` | Seconds |
| `delta` | Seconds behind your best lap, less than 0 when ahead. 0 before there is one. |
| `lap_metres`, `metres` | Metres driven in this lap; in the race |
| `ahead`, `behind`, `nearest` | Metres to the car ahead, behind, to the nearest. 9999 when there is none close by. |
| `tyres` | The most worn tyre: 100 is new |
| `off_road`, `touched`, `finished` | 1 if so, else 0. `touched` is a hit. |

There are `+ - * /`, brackets, `< <= > >= == !=`, `and`, `or`, `not`, and `min(a, b)`, `max(a, b)`, `mod(a, b)`, `random(a, b)`, `abs(a)`, `round(a)`,
`floor(a)`, `sqrt(a)`. A unit may stand behind a number: `km/h`, `mph`, `m`, `s`, `kg`, `lb`, `rpm`, `%`. Miles and pounds are converted.

## Other languages

`texts.txt` has one line for each text: English as in `rules.txt`, then Chinese, Spanish, Portuguese, French, Italian, German and Russian, with `|` between
them. An empty place stays English. The mod's `title` and `description` can stand there too.

```
Too slow | 太慢了 | Demasiado lento | Devagar demais | Trop lent | Troppo lento | Zu langsam | Слишком медленно
```

## Sharing

**Mods** > **Race rules** > **...** > **Share** makes a zip, **Add file** takes one. Rules can only do what is listed here: they read no files, open no
pages and start no programs.
