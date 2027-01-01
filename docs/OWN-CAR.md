# Your own car

A new car in the dealership, with its own name, maker, price and figures. You buy, tune and race it like any other. No car of the
game is replaced.

It begins as a car of the game, the donor: whatever you leave out stays the donor's. It works on Windows 10 and 11, and on Linux where
SQLite (libsqlite3) is there.

**In the launcher:** **Mods** > **Your own car** > **New car**. Pick the donor, fill in what you like, start the game. The car is in the
dealership of its maker and in Arcade Mode.

## The folder

Each car is a folder in `GT5\mods`. `GT5\mods\example-car` is one to look at and copy: an invented car with a model of its own. Switch it on
in **Mods** > **Installed**.

| File | What it is |
|---|---|
| `car.txt` | The car's data, see below. The only file that has to be there. |
| `mod.json` | Its name in the launcher and its switch. A folder without one is on. |
| `thumb.png` | The small picture in the menus, 192 x 108 or larger. Without it, one is drawn from `body.glb`. |
| `badge.png` | The badge of a maker of your own, 384 x 216. Without it the badge is the maker's initials. |
| `body.glb` | A 3D model, see below |
| `files\` | Finished files in the game's own format, see below |

Changes count from the next start of the game.

## car.txt

One `name = value` on each line. A line with `#` at the start counts for nothing.

```
donor = _500_f_68
name = Wobbleton 42 Coupe '71
maker = Wobbleton Motor Works
price = 14200
power = 62
weight = x0.9
```

| Line | Value |
|---|---|
| `donor` | The car it begins as, by its label. `GT5\mods\car_facts.txt` lists all labels after the first start. Has to be there. |
| `name`, `short` | The name, and a shorter one for lists |
| `maker` | A maker of the game by its name, or one of your own. Without this line, the maker of `donor`. The game hides the cars of Polyphony, so such a car is sold at "Own Cars" |
| `country` | `JP` `US` `GB` `DE` `FR` `IT` `AU` `KR` `BE` `NL` `SE` `ES` |
| `year` | The year, for the list and for races that ask for one |
| `text` | The description in the dealership |
| `price` | Credits, up to 20,000,000 |
| `level` | The level a driver needs to buy it, 0 to 40 |
| `power`, `torque` | PS and kgfm. `hp`, `kW`, `Nm` and `lbft` behind the number work too. |
| `curve` | The engine's torque at each speed, in place of the two above: `1000:12.5, 3000:18, 6500:16.2` (rpm and kgfm; `Nm` at the end for Nm) |
| `rev_limit` | rpm |
| `weight` | kg, or `lb` behind the number |
| `front_weight` | Percent of the weight on the front wheels |
| `drag` | Cd, for example `0.31` |
| `wheelbase`, `track_front`, `track_rear` | Between the axles, and between the wheels of one axle: mm, or `m`, `cm`, `in` behind the number. Without them, as the wheels in `body.glb` stand, else as the donor's. |
| `length`, `width`, `height` | The same way. Without them, those of `body.glb`. |
| `gear1` to `gear8`, `final_drive` | Ratios |
| `gear_max_speed` | Where the gearbox's **Max Speed** setting ends, km/h |
| `engine`, `gearbox`, `drivetrain` | Another car's, by its label |
| `engine_sound` | Another car's sound by its label, or a number for a sound in `files\carsound\engine` |
| `dealer`, `arcade` | `0` leaves it out of the dealership or Arcade Mode |
| `id` | The car's own name inside the game. Without it, the folder's name. |

A number can also be `x1.2` or `+20`: the donor's figure times 1.2, or 20 more.

Keep the folder's name (or the `id`) once you have bought the car: your save knows it by that.

## A 3D model: body.glb

A glTF 2.0 file in one piece (`.glb`), as Blender exports it, with these rules:

- **Size:** in metres. Up is +Y, the front looks along +Z. In Blender that is Z up and the front along -Y, with the exporter's own settings.
- **Wheels:** leave the four in the file and call them `wheel`, `tyre` or `rim`. The car then stands on its own axles and tracks. The wheels to be seen are the
  donor's.
- **Without wheels in it:** the ground at height 0, the middle between the axles at the zero point. The wheels stand where the donor's stand, or where
  `car.txt` puts them.
- **At most** 30,000 triangles, 12 pictures (PNG, or JPEG) of up to 4096 x 4096, 64 MB. No compression, no shape keys.

The names of the materials say what they are:

| In the name | It becomes |
|---|---|
| `paint` | The paint, in the donor's colours and in any colour from GT Auto |
| `glass`, `window` | Window glass |
| `headlight`, `taillight`, `brakelight` | Lamps |
| `chrome`, or metallic | Mirrors |
| anything else | Smooth or matt, by its roughness, in its own colour or picture |

At the first start with a new `body.glb` the game makes its files from it while you play, and tells you when it is done. From the next start the car has
its body. If something is wrong with the file, the launcher shows the reason under **3D model**, and `GT5\owncars\<car>\why.txt` has it too.

The example car's model is drawn by a script. After its first start it is in `GT5\owncars\example_car\body\body.glb`, to look at in Blender.

There is no cabin yet: the cockpit view shows the donor's.

## Finished files: files\

Somebody may have made a car for the PS3 game already, as files in the game's own format. Put them into `files\` with the folders they have in the game,
unpacked:

- Files named after the donor count for your car, and the donor keeps its own: `files\car\race\<the donor's model number>` becomes your car's.
- Everything else is used as it is.

Never pass on files from the game.

## Sharing a car

In **Mods** > **Your own car**, the **...** on a car has **Share**: it writes a zip with the data, the pictures and `body.glb`. Whoever gets it adds it with
**Add file** on the same page. Pass a car with a `files\` folder on as a folder, for `GT5\mods`.

Only share what you made yourself, or what its maker lets you share.

## Your save

The save on disk never names an own car: there it is the donor, with a note of what it is in the port. So it stays an ordinary save of the game, for a PS3, an emulator and
the port without this mod. Switched off or removed, the car in your garage is the donor under your car's name. Switched on again, it is your car again, unless it was sold
or changed in the meantime.

Laps in an own car don't count for ranked times and shared ghosts. In LAN races, online parties and while ghosts are shared, own cars are left out.
