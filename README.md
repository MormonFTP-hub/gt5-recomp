<p align="center">
  <img src="docs/banner.png" alt="GT5 Recomp: Gran Turismo 5, PS3 to PC static recompilation" width="100%">
</p>

<p align="center">
  <a href="https://github.com/MormonFTP-hub/gt5-recomp/releases"><img src="https://img.shields.io/github/v/release/MormonFTP-hub/gt5-recomp?style=for-the-badge&color=34C759&label=version" alt="Newest version"></a>
  <img src="https://img.shields.io/badge/Windows_x64-Direct3D_12_/_Vulkan-5CC8FF?style=for-the-badge" alt="Windows x64, Direct3D 12 or Vulkan">
  <img src="https://img.shields.io/badge/Linux_x64-Vulkan-5CC8FF?style=for-the-badge" alt="Linux x64, Vulkan">
  <img src="https://img.shields.io/badge/license-MIT-E8312F?style=for-the-badge" alt="MIT license">
  <a href="https://discord.gg/9cVPS7r5Ha"><img src="https://img.shields.io/badge/Discord-join_the_Workshop-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Discord: join the Workshop"></a>
</p>
<p align="center">
  <a href="#install"><b>Install</b></a> ·
  <a href="#launcher"><b>Launcher</b></a> ·
  <a href="#updating"><b>Updating</b></a> ·
  <a href="#faq"><b>FAQ</b></a> ·
  <a href="CHANGELOG.md"><b>Changelog</b></a> ·
  <a href="STATUS.md"><b>Status</b></a> ·
  <a href="MODDING.md"><b>Modding</b></a> ·
  <a href="https://discord.gg/9cVPS7r5Ha"><b>Discord</b></a>
</p>
<p align="center">
  <a href="https://discord.gg/9cVPS7r5Ha"><img src="docs/discord.png" width="100%" alt="Join MormonFTP's Workshop on Discord: install help, test reports, new releases and racing talk"></a>
</p>

# GT5 Recomp

An unofficial PC port of **Gran Turismo 5** (PS3), made by static recompilation. The game's PowerPC and
SPU code is translated to C++ and compiled for x64; the PS3's graphics, sound, input and system calls are
reimplemented (Direct3D 12 or Vulkan for the RSX). It runs on Windows, and a native [Linux build](#linux)
is available.

It is built on [ps3recomp](https://github.com/sp00nznet/ps3recomp) and borrows from the
[GT5 Prologue port](https://github.com/sp00nznet/GT5P), both by Ned Heller (sp00nznet).

**You need your own GT5 disc.** Nothing from the game is in this repository: the installer builds the game
on your PC from your own dump. The Europe (BCES00569), North America (BCUS98114) and Asia (BCAS20108)
releases run, on the disc version 1.00 or with game updates up to 2.17. See
[Which copy of GT5](#which-copy-of-gt5).

## Contents

- **Getting started:** [Install](#install) · [The launcher](#launcher) · [Updating](#updating) · [Controls](#controls) · [LAN play](#lan-play) · [Ghost laps](#ghost-laps) · [Linux](#linux)
- **Help:** [Current state](#current-state) · [Feedback](#feedback) · [FAQ](#faq)
- **By hand:** [Requirements](#requirements) · [Which copy of GT5](#which-copy-of-gt5) · [Game updates](#game-updates) · [Setup](#setup) · [Switches](#switches)
- **About:** [What this repository contains](#repo-contents) · [Modding](#modding) · [Credits](#credits) · [License](#license)
- **More pages:** [Version history](VERSIONS.md) · [Changelog](CHANGELOG.md) · [Status](STATUS.md) · [Modding guide](MODDING.md) · [Contributing](CONTRIBUTING.md)

<a id="install"></a>

## Install

On Windows 10 or 11:

1. Download **[GT5-Installer.bat](https://github.com/MormonFTP-hub/gt5-recomp/releases/latest/download/GT5-Installer.bat)**
   and double-click it. If Windows warns about a downloaded file, choose **More info**, then **Run anyway**.
2. Pick your GT5 game (the folder of your disc dump with `PS3_GAME` in it, or an `.iso`) and press **Install**.

The installer downloads this code and puts everything it needs in the install folder: Git (only if the
PC has none), Python and the compiler tools (about 1.5 GB). Nothing is installed into Windows, and Visual
Studio is not installed or changed. It unlocks your game's executable with the port's own tool (no RPCS3,
no PS3 system software file), builds the game (about an hour the first time), adds AMD FSR and, on an
NVIDIA RTX card, NVIDIA DLSS, and puts **Gran Turismo 5 (PC)** on your desktop. Nothing from the game is
uploaded. The line next to **Install** names the third-party licences that apply (Microsoft's C++
libraries, NVIDIA DLSS); pressing Install accepts them.

To do it by hand, see [Setup](#setup). For Linux, see [Linux](#linux).

<a id="launcher"></a>

## The launcher

<p align="center">
  <img src="docs/launcher.png" alt="The GT5 launcher: Display settings, with a big Play button" width="80%">
</p>

The desktop shortcut (or `GT5Launcher.exe` in the install folder) opens the launcher: all settings in one
window, then **Play**.

- **Display:** renderer, resolution (up to 5K), anti-aliasing (SMAA and AMD FSR on any card, NVIDIA DLSS
  on RTX cards), shadows, frame generation, borderless full screen or a window, the monitor it opens on
  (with two or more), screen shape (ultrawide), frame rate (60 or 30) and
  [asynchronous shader loading](#shaders).
- **Detail:** for [slow PCs](#slow-pc): one setting from Original down to 1999, and each part of it on its own
  (cars in a race, car and track detail, shadows, reflections, mirror, spectators, resolution, textures).
- **Controls:** trigger layout, steering wheel, force feedback, [mouse steering](#mouse-steering),
  [keyboard keys](#keyboard-keys).
- **Game:** [cockpit and outside camera](#cockpit-view), [player name](#player-name), language, volume,
  speakers ([stereo, 5.1 or 7.1](#surround)).
- **Mods:** the mods in `GT5\mods` with their settings and their order ([install one from a zip, find one
  other players have shared, or share yours](#sharing-mods)), [save backups](#save-backups) (with
  [credits and levels](#save-edit) and [garage and gifts](#garage-edit)), [RPCS3's community patches](#rpcs3-patches), the
  [Master Mod](#game-mods) and other mods for the game's files (with the Master Mod's Debug Cam add-on as a
  tick), texture packs, **Car stats** (a car's weight, power, torque, rev limit, drag, weight split and
  price; [MODDING.md](MODDING.md) has the details), **Events** (prize money, experience and laps for every
  event of the career), mods that bring their own copy of a file of the game
  (a `files` folder in the mod; [MODDING.md](MODDING.md#3-game-code-mods-gt5mods)), and [Course Maker tracks](#course-maker-tracks) to export and import.
- **LAN play:** [racing other PCs on your network](#lan-play).
- **Updates:** your version, your channel's release and what changed. **Update now** installs it; the
  [update channel](#update-channels) and **Back to** the version before are on the same page.
- **Help:** **Save logs for a report** (one `.zip` on the desktop, with your Windows user name, PC name and
  folders removed), the shader cache, game updates, DLC and the Master Mod.

The same settings are in the game's own menu: **F1**, or hold **Select + Start** on a controller. Both write
`GT5\settings.bat`, which `play.bat` reads, so `play.bat` still works. The launcher is compiled on your PC
from [`launcher/GT5Launcher.cs`](launcher/GT5Launcher.cs) each time the game is built.

The launcher and the F1 menu are in English, Spanish, Portuguese (Brazil), French, Italian, German and Chinese. They start in
your Windows language when it is one of these; **Game > Launcher language** changes it. The game's own text
follows **Game language** and comes from your disc. The translations are in
[`GT5/lang`](GT5/lang); corrections are welcome.

<a id="launcher-sofa"></a>

**Basics, search, controller and big screen.** The **Basics** page at the top of the page list has the main
settings in one place: Detail, renderer, resolution, game and launcher language, trigger layout and button
symbols. They are the same settings as on their own pages, so a change in one place shows in the other. A new
install shows only **Basics** and **Advanced** in the page list; **Advanced** (or **Show every page** on
Basics) brings back every other page, and that choice is kept (`GT5_LAUNCHER_SIMPLE=1` is the short list).
The search box at the top right finds any setting on any page by its name, its help text, its choices or its
switch name (such as `LD_RES_TARGET`), in the launcher's language; pick a result to go to it.

The launcher also works with a controller or with the keyboard alone:

| Controller | Keyboard | Does |
|---|---|---|
| D-pad or left stick | Arrow keys | Move |
| A | Enter | Change or open the setting, press the button |
| B | Esc | Back (from a page to the page list) |
| LB / RB | Page Up / Page Down | The page before / after |
| Start | Ctrl+Enter | Play |
| Y | Ctrl+F | Search |
| View | F11 | Big-screen layout on or off |

A blue outline shows where you are, and a line of button hints appears above the Play bar. The mouse works as
before; a click puts the outline away. The controller (any XInput controller, such as an Xbox pad) is read only
while the launcher is the window in front and the game isn't running. If the keys or a controller get in the
way, the line `set "GT5_LAUNCHER_NAV=0"` in `GT5\settings.bat` turns both off: the keys then work as they did
before, and Basics and the search box stay.

The **big-screen layout** fills the whole screen with larger text, for a TV or a small handheld screen. Turn it
on with **Basics > Big-screen layout**, with **F11**, or with `GT5_LAUNCHER_BIG=1` in `GT5\settings.bat`.
The launcher offers it once on a screen of 1280 x 800 or smaller, or at the first controller press; it is never
turned on without asking. In the big-screen layout, **B** in the page list asks whether to close the launcher.

<a id="updating"></a>

## Updating

Releases are numbered (v0.1.0, v0.1.1, ...) and listed on the
[Releases page](https://github.com/MormonFTP-hub/gt5-recomp/releases). To be told about new ones, click
**Watch** > **Custom** > **Releases** at the top of this page.

- **Launcher:** the **Updates** page shows a new version when there is one. **Update now** installs it and
  opens the launcher again. If it stops, the reason is in `GT5\logs\update.log`.
- **Or** double-click `Update.bat`, or run in the install folder:

```
powershell -ExecutionPolicy Bypass -File update.ps1
```

An update downloads the new version, regenerates the game code only when needed, and rebuilds what
changed. Your saves (`GT5\gamedata`), game update data (`GT5\hdd0`), game files, shader cache and
settings are kept. The build you had before is kept (`GT5\build\gt5.previous.exe`, its plug-ins in
`.gt5\previous`), so [going back](#going-back) to it takes seconds. If a file you edited clashes with the
new version, your copy is saved in `backups\`. Several versions behind is fine: it goes straight to the
newest release of your [update channel](#update-channels).

| Command | What it does |
|---|---|
| `update.ps1 -List` | List every version; marks yours, the newest and each channel's. |
| `update.ps1 -Back` | Back to the version you had before the last update (also `Update.bat -Back`). |
| `update.ps1 -Channel weekly` | Follow the Weekly channel (or `stable`, `test`) and go to its release now. |
| `update.ps1 -Version v0.1.0` | Go back (or forward) to that version. |
| `update.ps1 -Test` | The current [test build](#test-builds). A plain update goes back. |
| `update.ps1 -Dev` | The newest changes, before they're released. |
| `update.ps1 -NoBuild` | Switch versions without building; build later with `GT5\scripts\build.cmd gt5`. |
| `update.ps1 -Force` | Regenerate and rebuild everything. |

No `update.ps1` in your folder (set up before v0.1.0)? Run `git pull` first (if it complains about local
changes, `git stash`, `git pull`, `git stash pop`). A ZIP download can't update: clone the repository as in
[Setup](#setup) and move `GT5\input`, `GT5\vfs`, `GT5\gamedata` and `GT5\hdd0` over from the old copy.

<a id="update-channels"></a>

### Update channels

Each install follows one channel, chosen on the launcher's **Updates** page or with `update.ps1 -Channel`:

| Channel | What Update now gives |
|---|---|
| Newest (`test`) | Every release on the day it comes out. |
| Weekly (`weekly`) | A release players have had for a few days without a new freeze or crash; it moves about once a week. |
| Stable (`stable`) | A release that has been on Weekly for a week without new problems. |

Installs set up before the channels existed are on Newest, so they update as before. New installs start on
Weekly. A channel that is behind the version you have leaves you on it until the channel passes it;
choosing that channel on the Updates page asks whether to go to its release now. If a release is taken back,
the next update on any channel goes to the one before it. The choice is kept in `.gt5\channel.txt`. Which
release each channel gives is in [channels.json](channels.json).

<a id="going-back"></a>

### Going back

**Back to vX** on the **Updates** page (or `update.ps1 -Back`) returns to the version you had before the
last update. While the build of that version still fits (the same game executable and the same game-code
mods) it is put back in a few seconds; otherwise it is built again, which takes as long as an update. Saves
and settings are not touched. **Update now** brings the newer version back at any time, just as quickly. To
go further back, use `update.ps1 -Version`.

<a id="test-builds"></a>

### Test builds

Changes that are still being tried go into a numbered **test build** first. Releases and **Update now**
never install one; you only get it if you ask.

- **Try it:** launcher > **Updates** > **Try test build N** (greyed when there is none), or
  `update.ps1 -Test`.
- **Go back:** **Back to the release** on the same page, or a plain `update.ps1`. Saves and settings stay.
- **Notes:** the **Test build N** tab on the Updates page, the pre-release on the
  [Releases page](https://github.com/MormonFTP-hub/gt5-recomp/releases) (tag `test-build-N`), and the
  Discord's **#gt5-test-builds** channel. [Discussion #49](https://github.com/MormonFTP-hub/gt5-recomp/discussions/49)
  has the overview. Please say "test build N" when you report something.

<a id="controls"></a>

## Controls

DualSense, DualShock 4 (USB or Bluetooth), Xbox and other XInput pads and the keyboard all work, together
or alone. Steering wheels and [mouse steering](#mouse-steering) work too.

**Pad:** the buttons are GT5's own, as on a PS3 pad (Cross / A accelerates, Square / X brakes, R2 / L2
shift); change them in the game's options. The in-game menu's Controls page has:

- **Triggers:** *Throttle and brake* makes the right and left triggers analog throttle and brake while
  driving, with the bumpers shifting. It follows your button assignment in the game. Menus and replays
  keep the PS3 layout.
- **Button symbols:** PlayStation (the game's own), Xbox, Keyboard (your bound keys) or Automatic.

**Keyboard defaults:** Z = Cross, X = Circle, A = Square, S = Triangle, Q / W = L1 / R1, 1 / 2 = L2 / R2,
arrow keys = d-pad, Enter = Start, Tab = Select. Esc quits after asking (`PS3_ESC_CONFIRM=0` quits at once).

| Button | GT5's default action | Default key |
|---|---|---|
| Cross | Accelerate (OK in menus) | Z |
| Square | Brake | A |
| R2 / L2 | Shift up / down | 2 / 1 |
| Circle | Handbrake (Back in menus) | X |
| Triangle | Reverse | S |
| L1 | Look back | Q |
| R1 | Headlights (flash, high/low beam) | W |
| L3 / R3 | Horn / Wipers | none |
| Select / Start | Change view / Pause | Tab / Enter |
| D-pad up | Ghost | Up |
| D-pad left / right | Steering | Left / Right |
| Right stick up / down | Accelerate / Brake | none |

The actions are GT5's own setting (**Options > Hardware > Change Button Assignments**). Left View, Right
View and the separate light controls have no button by default: assign them to a free button there
(d-pad down, left stick up/down, right stick left/right), then bind a key to that button.

<a id="keyboard-keys"></a>

### Your own keys

Launcher > **Controls** > **Keyboard keys**: click a row and press a key (Esc cancels), right-click to add
a second key, **×** to clear, **Reset to defaults** to start over. Or in `GT5\settings.bat`:

```bat
set "PS3_KEYS=cross:W,square:Space,l2:Q,r2:E,circle:LAlt"
```

`button:key` pairs separated by commas; `cross:W/Up` gives two keys, `l1:none` none. A key you bind stops
doing its old job. On Linux, put `export PS3_KEYS="..."` in `GT5/settings.sh`.

- **Buttons:** `cross` `circle` `square` `triangle` `l1` `r1` `l2` `r2` `l3` `r3` `start` `select`, the d-pad
  `up` `down` `left` `right`, and full stick pushes `lstick_up` `lstick_down` `lstick_left` `lstick_right`
  `rstick_up` `rstick_down` `rstick_left` `rstick_right`.
- **Keys:** `A`-`Z`, `0`-`9`, `F1`-`F24`, `Num0`-`Num9`, `Space` `Enter` `Tab` `Backspace` `CapsLock`
  `LShift` `RShift` `LCtrl` `RCtrl` `LAlt` `RAlt` `Up` `Down` `Left` `Right` `Insert` `Delete` `Home` `End`
  `PageUp` `PageDown` `NumPlus` `NumMinus` `NumMultiply` `NumDivide` `NumDecimal` `Comma` `Period` `Slash`
  `Semicolon` `Apostrophe` `LBracket` `RBracket` `Backslash` `Minus` `Equals` `Grave` `IntlBackslash`
  `Mouse4` `Mouse5`, any case. Esc stays the quit key. Unknown names are skipped with a `[keys]` line in
  `logs\play.err`.

<a id="mouse-steering"></a>

### Mouse steering

Off by default. Turn on *Steer with the mouse* on the launcher's Controls page (or `PS3_MOUSE_STEER=1`).
In races, move the mouse to steer: **left button throttle, right button brake, middle button straightens
the wheel**. The cursor is hidden and kept in the window while you steer; Alt+Tab frees it. At the menus
the mouse clicks OK (left) and Back (right) and the wheel scrolls (`PS3_MOUSE_MENU=0` turns that off). The
keyboard and pads keep working. The game sees an emulated steering wheel, so a real wheel isn't used at
the same time.

| Setting | Default | What it does |
|---|---|---|
| Mouse steering speed, `PS3_MOUSE_STEER_SENS` | 100 | Percent (1-1000). At 100, about a 1080p screen's width of movement goes from straight to full lock. Windows' pointer speed doesn't affect it. |
| Wheel straightens by itself, `PS3_MOUSE_STEER_CENTER` | off | When the mouse stops, the wheel returns to centre at this percent of full lock per second (the launcher's Slowly / Medium / Quickly = 50 / 100 / 200). |

<a id="stick-steering"></a>

### Stick steering without delay

GT5 eases a controller's steering in: from straight to full lock takes it a second or more, however fast
the stick moves. A steering wheel it follows at once. Turn on *Steer with the stick, without delay* on the
launcher's Controls page (or `PS3_PAD_STEER=1`) and in races the first controller's left stick turns an
emulated wheel instead, so the car steers as fast as the stick moves. The stick's dead zone and range
(`PAD_STICK_DEADZONE`, `PAD_STICK_RANGE`) still apply, and throttle, brake and the buttons work as before
(`PAD_TRIGGERS=drive` puts analog throttle and brake on the triggers). At the menus and on the pause screen
the stick works as it always did. Mouse steering wins when both are on, and a real wheel isn't used at the
same time.

| Setting | Default | What it does |
|---|---|---|
| Stick steering lock, `PS3_PAD_STEER_LOCK` | 100 | Percent (10-100): how far the wheel turns with the stick pushed all the way. Lower is gentler, but never reaches full lock. |

<a id="input-profiles"></a>

### Profiles for a wheel or controller

A profile changes one device: which of its buttons gives each PS3 button, which axis steers and which is
each pedal, and how its sticks, pedals or rim respond. Make one on the launcher's Controls page under
**Profiles for a wheel or controller**: pick the device, click a row and press the button, tick a row under
*Response* to give it a curve of its own, then **Save profile**. Nothing changes until you save. The game
reads profiles when it starts; the F1 menu's wheel page shows the one in use. Without a profile everything
works as before.

Profiles are small text files in `GT5\controls` that you can share. A wheel's:

```
device = wheel 046d:c24f
name = My G29
throttle = rz
brake = y inverted
button cross = 3
button l2 = none
curve brake = deadzone 5 end 10 linearity 1.5 max 100
watch = reopen
```

- `device = wheel` or `device = pad` alone is for every wheel or every controller; with `vid:pid` it is for
  that model only, and a model's own profile wins.
- Wheel buttons are the wheel's own numbers (`s2`: button 2 of a separate shifter, `none`: no button); a
  controller's are PS3 names (`button cross = circle` gives Cross from the Circle button).
- `curve <steer|throttle|brake|clutch|left stick|right stick|left trigger|right trigger>`: `deadzone` and
  `end` in percent of the travel, `linearity` (above 1 gentler at first), `start` (the least a stick or the
  rim gives once it moves), `max` (the most it gives).
- `watch = reopen`: a wheel whose reading stops changing for 20 seconds in a race is closed and opened again.
- The keyboard and `PS3_WHEEL_PEDALS`, `PS3_WHEEL_BUTTONS`, `PS3_WHEEL_STEER` and the F1 wheel page keep
  working; the switches and the F1 rows win over a profile. A line that can't be read is skipped with an
  `[input]` line in `logs\play.err`.

**A wheel the game doesn't know:** add `set "PS3_INPUT_LEARN=1"` to `GT5\settings.bat`, start the game and
do what the first `[input-learn]` line in `logs\play.err` asks (each button once, each pedal once). After 30
seconds the log has draft profile lines to copy into a file in `GT5\controls`.

<a id="lan-play"></a>

## LAN play

Two or more PCs on the same network race each other in the game's **LAN Battle**. Every PC needs the game
at update 2.11 with the [Master Mod](#game-mods) (the same Master Mod version on each) and a car in the
garage: without one the game closes when you create a room.

1. Launcher > **LAN play**: tick **Play on a local network**, type your name, and pick **This PC**: the
   network the other PCs are on. The page is greyed until the game is at 2.11 with the Master Mod.
2. **Play**. Windows may ask once whether the game may use the network: allow it.
3. **To host:** **Online Race** > **LAN Battle** > **Create New**, set up the race, **OK**. When everyone is
   in, each player picks **Go to Track**, and the host **Start Race**.
4. **To join:** **Online Race** > **LAN Battle**, pick the room (**Triangle** refreshes the list), **Yes**.
5. **To leave a race:** **Start** > **Exit**. You go back to the room.

The others see your name with the last number of this PC's address, for example `Jess-23`: letters A-Z,
digits, `-` and `_` (other characters are left out).

If a room doesn't show up (another network, a VPN, some Wi-Fi networks, a PC on Linux), type the host's
address in **Other PCs** on the joining PC: the address the host's launcher shows under **This PC**. Several
addresses go with commas between them.

**LAN password** (optional, same page): with one, what the game sends on the network is encrypted, and only
PCs with the same password see each other's rooms and can join. Every PC types the same one: letters,
digits, spaces, `-` and `_`. Without it the game talks as a PS3 does, in the clear. If rooms stopped showing
up, check that everyone has the same password, or none. The room connection is encrypted but not protected
against someone changing packets on the way; the race traffic is.

Not available: voice chat, text chat, rankings and the other online services, and play over the internet
without a VPN that puts the PCs on one network (ZeroTier has worked for two players racing between Asia and
the US: join the same ZeroTier network, then pick its address under **This PC**). The game sends nothing to
the internet during LAN play.

**Online parties (test version, off unless you turn it on):** LAN play over the internet without a VPN. Tick
**Online parties (test version)** at the bottom of the **LAN play** page, then open the **Online parties**
page: join a party from the list or with its code, or open one and share its code (**Copy invite**). In a
party, **Play** starts the game in it; then **Online Race** > **LAN Battle** as above, with the party's host
making the room. The page shows each player's ping and which player would make the best host. The party list
only brings players together; GT5Link.exe sends the game's traffic straight between the party's PCs,
encrypted. Not yet tried between two real PCs: say on Discord how it went.

The list of open parties updates by itself every 5 seconds while the page is open: name, host, the drivers in
it, players, game version (other versions greyed), region, note, a lock for a password, and **Join**. When you
open a party, pick **Public (listed)** or **Private (code only)** (a private party is in no list; others join
with its code). **Show my name in public lists** (for joining too) can be unticked: you then show as "Hidden
driver" in public lists, while the party's own members still see your name. In a party, each player shows how
it is reached: direct, through another member, or through the lobby relay when there is no direct way (the
relay only passes the encrypted traffic on), or a plain sentence when it can't be reached yet.

Without the launcher, in `settings.bat`: `set "GT5_LAN=1"`, `set "GT5_LAN_IP=<this PC's address>"`,
`set "GT5_LAN_ID=Jess-23"` (your name in the room; without it, `Player-` and the address's last number)
and, if needed, `set "GT5_LAN_PEERS=<other addresses>"` and `set "GT5_LAN_PASSWORD=<the password>"`. On
Linux the same as `export` lines in `GT5/settings.sh`; there, without `GT5_LAN_ID`, the name comes from
`PS3_USER_NAME`.

<a id="ghost-laps"></a>

## Ghost laps

Share a Time Trial ghost lap with a short code, and race other players' ghosts. Off unless you turn it on.

1. In the game, save a ghost: drive a lap in **Arcade** > **Time Trial**, then **Start** > **Exit** opens the
   Time Trial menu, where the ghost of your best lap can be saved.
2. Launcher > **Mods** > **Ghost laps**: tick **Ghost sharing**, then **Ghosts...**. The window lists the
   ghosts in your save (track, car, lap time).
3. **Share this ghost** gives a 6-letter code; **Copy for Discord** copies a ready line to paste.
4. To add someone's ghost, type or paste their code and press **Add the ghost**. In the game, **Time Trial** on
   that track, **Start** > **Exit**, then **Load Ghost Replay**.

Things to know:

- A ghost only loads in the same game version it was driven on: 1.xx ghosts in 1.xx games, 2.xx in 2.xx.
  The car must be in your game too (DLC cars need the DLC).
- Close the game before adding a ghost: the game keeps its replay list in memory and would write over it.
  The launcher keeps a copy of the old list next to it (`system.db.backup-<date>`).
- What a code sends: the lap (the game's replay file) with the track, car and time, the driver name
  shown in the game, when the lap was saved, and the game's title ID and version. Codes work for 90 days
  after the last share. Nothing else about you is kept.
- **Save as a file...** and **Add from a file...** do the same with a `.gt5ghost` file, no code needed.
- **Remove...** takes the picked ghost out of the game, for example one you added (close the game first).
  Its lap is kept as `replay\replay<number>.dat.removed`.

Without the launcher, from the `GT5` folder: `..\venv\Scripts\python.exe scripts\ghosts.py list`, then
`export <slot> <file>`, `import <file>`, `upload <slot>` and `download <code>` (`--help` for the rest).
On Linux, `../venv/bin/python scripts/ghosts.py list` and the same commands after it.

<a id="current-state"></a>

## Current state

<p align="center">
  <img src="docs/status.png" alt="Playable: 45 to 58 fps in races on an i9-14900KF and RTX 4070 Ti SUPER" width="100%">
</p>

**Playable.** Most of the game's modes work. [STATUS.md](STATUS.md) has the tested PC, what works and the
known issues; [CHANGELOG.md](CHANGELOG.md) has every change with dates. Releases are also posted in
[Announcements](https://github.com/MormonFTP-hub/gt5-recomp/discussions/categories/announcements).

<a id="feedback"></a>

## Feedback

Every report helps, good or bad, especially from laptops, integrated graphics and AMD cards.

| To... | Use |
|---|---|
| Say how it went | [Tried it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=1-tried-it.yml) |
| Report a problem | [Something's broken](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=2-problem.yml) |
| Suggest a change | [Suggest a change](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=3-idea.yml) |
| Share results or ask for help | [Discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions/1) |
| Chat | [The Workshop Discord](https://discord.gg/9cVPS7r5Ha): #gt5-help, #gt5-test-reports, #gt5-chat (**mormonftp** there) |

<a id="faq"></a>

## FAQ

| Question | Short answer |
|---|---|
| Steering wheels and force feedback? | Yes. Several wheels run, see [below](#wheels). |
| Ultrawide (21:9, 32:9)? | Yes: a wider 3D view, HUD kept 16:9 in the middle. |
| Resolution above 1080p? | Yes: up to 5K (launcher, Display, Resolution). |
| Cockpit field of view, seat position, level horizon? | Yes: launcher, Game, Camera ([more](#cockpit-view)). |
| Free camera? | Yes: **F6** in a race or replay ([more](#free-camera)). |
| Hide the HUD? | Yes: **F7** ([more](#hide-hud)). |
| Screenshots? | Yes: **F8** saves the picture as a PNG ([more](#screenshots)). |
| Change my credits or level? | Yes: launcher, Mods, Credits and levels ([more](#save-edit)). |
| A profile picture of my own? | Yes: launcher, Mods, Profile pictures ([more](#profile-pictures)). |
| Show the game on my Discord profile? | Yes, as an option, with an application ID of your own ([more](#discord)). |
| SimHub dashboards, rev lights, bass shakers? | Yes, as an option: car data over UDP ([more](#car-data)). |
| Pedal display, lap time difference, radar? | Yes, as options ([more](#race-displays)). |
| Colour presets (vivid, warm, black and white)? | Yes, as an option with DirectX 12 ([more](#colour-look)). |
| My own music in races and menus? | Yes, as an option: a folder of your files ([more](#own-music)). |
| Photo Mode export? | Yes: the picture is saved as a file ([more](#photo-export)). |
| Trophies? | Yes: kept on this PC and listed in the launcher ([more](#trophies)). |
| US or Asian copy? | Yes. Japanese untried. |
| Game updates (2.xx), DLC, Master Mod? | Yes: the launcher installs them ([more](#game-updates)). |
| Vulkan? | Yes, as an option. DirectX 12 is the default and faster. |
| Linux, Steam Deck? | Yes, native build ([Linux](#linux), [Steam Deck](#steam-deck)). Proton and Wine untried. |
| Online? | No. |
| A ready-made download? | No. The [installer](#install) builds it from your disc. |
| Slow PC or laptop? | See [below](#slow-pc). |
| A processor without AVX2? | Yes, more slowly ([older processors](#older-processors)). |

<a id="wheels"></a>

**Q: Do steering wheels and force feedback work?**

Yes. Your PC wheel appears to the game as a Logitech G27 (900°, three pedals, paddles, H-shifter), and the
game's force feedback is played on it through DirectInput. Plug the wheel in before starting the game; it
is found automatically. Players have used a Logitech G923, a Logitech Driving Force Pro, a Thrustmaster
T-GT and a Genius Speed Wheel 3. Buttons and pedals are preset for Logitech G29 / G923 / G920;
Thrustmaster wheels get Thrustmaster's pedal layout. A wheel without a d-pad moves through the menus with
the rim (left / right) and pedals (down / up).

Most fixes are in the game's menu: **F1** > **Controls** > **Wheel buttons and pedals** (pedals and buttons
on separate USB devices, per-pedal devices, a shifter on its own USB, a reverse button). For a gear, pick its
row and put the shifter in that gear. Otherwise add a line to `GT5\settings.bat`:

| Problem | Fix |
|---|---|
| Wheel not found | `set "PS3_WHEEL=<part of its name>"` or its VID:PID (`play.err` lists every controller in `[wheel] found` lines) |
| Forces push the wrong way | `set "PS3_WHEEL_FFB_INVERT=1"` |
| Forces too strong or weak | `set "PS3_WHEEL_FFB=60"` (percent, 0 = off) |
| A pedal reads a little pressed with your foot off | `set "PS3_WHEEL_PEDAL_DEADZONE=5"` (percent of each pedal's travel read as released, 0-30, default 2; also F1 > Controls > Pedal dead zone) |
| Steering too quick or slow | Set the wheel to 900° in its software, or `set "PS3_WHEEL_RANGE=1080"` |
| Pedals or buttons on their own USB device | `set "PS3_WHEEL_PEDAL_DEVICE=<name>"`, `set "PS3_WHEEL_BUTTON_DEVICE=<name>"`; per pedal: `PS3_WHEEL_THROTTLE_DEVICE`, `PS3_WHEEL_BRAKE_DEVICE`, `PS3_WHEEL_CLUTCH_DEVICE` |
| H-shifter on its own USB device | `set "PS3_WHEEL_SHIFTER_DEVICE=<name>"` (gears 1-6 are its buttons 1-6, reverse its button 7; change them with `PS3_WHEEL_BUTTONS=gear1=..,gearr=..` and the shifter's own numbers) |
| Paddles or a sequential shifter on their own USB device | The same `PS3_WHEEL_SHIFTER_DEVICE=<name>`. A device with 3 buttons or fewer is read as paddles: its button 1 shifts up, its button 2 down. Swap them in F1 (the R1 and L1 rows take a press on it) or with `PS3_WHEEL_BUTTONS=r1=s2,l1=s1` (`s` = a button of that device). `PS3_WHEEL_SHIFTER_PADDLES=1` or `0` sets paddles or H-shifter by hand |
| A pedal does nothing or the wrong thing | `set "PS3_WHEEL_TRACE=1"`, see which axis moves in `play.err`, then e.g. `set "PS3_WHEEL_PEDALS=throttle=Y,brake=RZ,clutch=Z"` (`inv` reverses one: `brake=RZinv`) |
| No clutch pedal | `set "PS3_WHEEL_PEDALS=throttle=Y,brake=RZ,clutch=none"` (usually detected automatically) |
| Throttle and brake on one axis, swapped | `set "PS3_WHEEL_PEDALS=throttle=Yinv"` |
| Buttons wrong or missing | `set "PS3_WHEEL_BUTTONS=cross=1,circle=3,start=10"` with the numbers Windows' `joy.cpl` shows. Names: cross square circle triangle r1 l1 r2 l2 select start r3 l3 gear1..gear6 gearr plus minus dialcw dialccw up down left right, and throttle / brake / clutch to use a button as a pedal |
| No H-shifter, need reverse | `set "PS3_WHEEL_BUTTONS=gearr=6"` (manual gearbox: hold it with a little throttle) |
| Don't use the wheel | `set "PS3_WHEEL=off"` |

If something is wrong, [report it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=2-problem.yml)
with `GT5\logs\play.err`: its `[wheel]` lines show the wheel, its axes and what the game sent.

**Q: Widescreen and ultrawide?**

GT5 is a 16:9 game, so 16:9 monitors are filled as on a PS3. On ultrawide monitors the port draws a wider
3D view (more of the track, nothing stretched) and keeps the HUD and menus as a 16:9 block in the middle.
The launcher's Screen shape (or `PS3_ASPECT`) picks the shape:

| Setting | Result |
|---|---|
| `set "PS3_ASPECT=auto"` | Your monitor's shape (default) |
| `set "PS3_ASPECT=21:9"` (or `32:9`, `3440x1440`, `2.37`) | That shape |
| `set "PS3_ASPECT=16:9"` | The PS3's picture |
| `set "PS3_WINDOW_SIZE=2560x1080"` | Opens the window at that size |

In the game's 1080p mode (the default), the race is drawn 1280 pixels across and widened to the screen, so on an
ultrawide it is softer across than up and down. Display > **Game's video mode** > *720p, drawn wide on wide
screens* (`set "PS3_VIDEO_MODE=720"`) has the game draw races at the screen's own shape instead, which is much
sharper across at 21:9. Not every screen is drawn wide in that mode, and the screens before a race take more
graphics card time; **Resolution** still sets how sharp it is drawn.

GT5 draws its picture inside a black border for TVs that cut off the edges (1728x972 of 1920x1080). The port
scales it up to fill the window. Display > **Fill the screen** (or F1 > Display, which switches at once):
*Off* keeps the game's picture pixel for pixel with the black border round it, a little sharper
(`set "LD_FILL=0"`).

If a release isn't supported, the picture stays 16:9 and `logs\play.err` says so in a `[widescreen]` line.

**Q: More than one monitor?**

The game opens on the monitor the mouse is on when Play is pressed, and a window opens where it was last.
To always use one monitor, pick it in the launcher's **Display** page, **Monitor**: the list shows each
monitor's number and size, the main one marked (`set "PS3_MONITOR=2"` is the one Windows calls `DISPLAY2`;
this number can differ from the one Settings > System > Display shows). If that monitor isn't connected, the
game opens as before and `logs\play.err` says so in a `[mon]` line.

<a id="cockpit-view"></a>
**Q: Can I change the cockpit view?**

Yes: launcher, **Game**, **Camera** (or the F1 menu). Everything is off by default. Only the cockpit view
changes, except `PS3_OUTSIDE_FOV` and the chase view's two (Europe 1.00, and 2.11).

| Setting | Effect |
|---|---|
| `set "PS3_COCKPIT_FOV=20"` | 20° wider view (default 52.4° top to bottom); negative is narrower |
| `set "PS3_COCKPIT_SEAT=10"` | Eye 10 cm forward; negative is back |
| `set "PS3_COCKPIT_HEIGHT=5"` | Eye 5 cm up; negative is down |
| `set "PS3_COCKPIT_LEVEL=1"` | Horizon stays level (the cockpit tilts around you); removes the sideways shake |
| `set "PS3_COCKPIT_LOOK=30"` | View turns toward the steering, up to 30° at full lock; follows a wheel, mouse steering or the left stick |
| `set "PS3_COCKPIT_HEAD=0"` | Percent of the driver's head movement kept (unset = all) |
| `set "PS3_OUTSIDE_FOV=20"` | Bumper, roof and chase views 20° wider; negative is narrower |
| `set "PS3_CHASE_DIST=70"` | Chase view camera 70 % as far behind the car as the game puts it (each car has its own); 25-300 |
| `set "PS3_CHASE_HEIGHT=70"` | Chase view camera 70 % as high above the car; 25-300. `68` and `72` give the closer chase view made before by editing car files |
| `set "GT5_ORBIT_CAM=1"` | In the chase view, the controller's right stick swings the camera around your car (left or right; all the way across shows the car's side); in the bumper, cockpit and roof views it turns the view to that side. Let go and it swings back. In replays, or if GT5's own controller settings don't use up and down (by default they accelerate and brake), the stick points the camera: pull it back to look behind (in the chase view, at the car's front). Windows |

`logs\play.err` has a `[cockpit]` line with the old and new values.

**Camera preset** at the top of the launcher's Camera settings applies a set of them at once: a few
starting points (a narrow steady view for a steering wheel, a wide view, a steady view, look into turns for a
controller) and your own. Type a name next to **Save** to keep the settings as they are now; your presets
are kept in `GT5\camera_presets.txt`, one per line, and can be passed on to others.

<a id="head-tracking"></a>
**Q: Does head tracking work (OpenTrack, TrackIR, a webcam, a phone)?**

Yes, in the cockpit view: your own head turns and moves the driver's. Launcher, **Game**, **Camera**,
**Head tracking** (or the F1 menu); off by default.

1. Install [OpenTrack](https://github.com/opentrack/opentrack) and pick your tracker as its input (a webcam
   with its neuralnet tracker, TrackIR, a phone app such as SmoothTrack, AITrack).
2. Set OpenTrack's output to **UDP over network**, address `127.0.0.1`, port `4242`, and press Start.
3. In the launcher choose **On: a tracker on this PC**, start a race and pick the cockpit view.

A phone app that sends OpenTrack's UDP data itself can skip OpenTrack: choose **On: from the network too**
and give the app this PC's address and port 4242. Windows asks once whether the game may use the network.

| Setting | Effect |
|---|---|
| `set "PS3_HEADTRACK=1"` | Head tracking from a tracker on this PC; `2` also listens on the network |
| `set "PS3_HEADTRACK_PORT=4242"` | The UDP port to listen on (unset = 4242) |

A direction that comes out backwards is turned round in OpenTrack (Options, Output, the Invert boxes);
how far the view turns for how far your head turns is OpenTrack's Mapping. When the tracker stops, the view
eases back to straight ahead. `logs\play.err` has `[headtrack]` lines: the port it listens on and the first
sample that arrived. Not tried with a real tracker here yet: say in the
[discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions) how it does with yours.

<a id="free-camera"></a>
**Q: Is there a free camera?**

Yes: **F6** in a race or replay, F6 again to return. It starts where the game's camera was; the car gets
no input while it's on. Pause first to look around a frozen moment. The F1 menu's Game page can turn it
off or change the key.

| | Keyboard and mouse | Controller |
|---|---|---|
| Move | `W` `A` `S` `D`, `Q` / `E` down / up | Left stick, triggers down / up |
| Look | Mouse | Right stick |
| Faster / slower | `Shift` / `Ctrl` | R1 / L1 |
| Zoom | Mouse wheel, `+` / `-` | D-pad up / down |
| Reset zoom | Middle button, `R` | R3 |

<a id="hide-hud"></a>
**Q: Can I hide the HUD for a video or a screenshot?**

Yes: **F7**, and F7 again to bring it back (or **Hide the HUD** on the F1 menu's Game page). While it is
hidden, nothing is drawn over the 3D picture: the speedometer, map and lap times go, and so do the game's
own menus over a race or replay, so bring it back before you pause. Screens without a 3D picture are not
touched. It is never saved: the HUD is there again at the next start. `set "GT5_HUD_KEY=F9"` in
`settings.bat` picks another key, `none` no key. If F7 is one of your driving keys, it stays yours.
Together with the [free camera](#free-camera) it gives clean replay shots.

<a id="screenshots"></a>
**Q: How do I take a screenshot?**

**F8** saves the picture as a PNG file in the folder named `screenshots` beside the game, named by date
and time (`GT5_2026-12-04_18-30-05.png`); nothing is ever overwritten, and a few words in the corner say
that it was saved. The file is the finished picture at the size of the window's picture (a 4K window gives
a 4K file), with the colour look if you use one and without the port's own menu and notices. For a clean
shot hide the HUD first ([F7](#hide-hud)); in a race or a replay the [free camera](#free-camera) puts the
camera where you want it. `set "GT5_SHOT_KEY=F9"` in `settings.bat` picks another key, `none` no key, and
`GT5_SHOT_DIR` names another folder. If F8 is one of your driving keys, it stays yours. DirectX 12 only for
now, and not while frame generation is on: a notice says so. Photo Mode's own pictures are another thing
([where those go](#photo-export)).

<a id="replay-video"></a>
**Q: Can I turn a replay (or a race) into a video file?**

Yes, off until you ask for it. GT5's replays are not video files — they are the race's instructions, which
the game rebuilds on the fly — so there is no folder of replay videos to find, and the game's own "export as
a video" needs the PS3's recorder, which this port does not have (it is told at once that it failed). The
port can make the video for you instead:

1. `set "GT5_REC_KEY=F10"` in `settings.bat` (or any key that is not one of your driving keys; `none` for
   no key).
2. In the game, watch the replay (or race), and press the key: a corner notice says the recording started.
   Press it again to stop. It also stops by itself after `GT5_REC_MAX_MIN` minutes (5 unless you set
   another; `0` = no limit).
3. The video is `GT5\screenshots\replays\<date>_<time>\<date>_<time>.mp4`, with a `rec_info.txt` beside it.
   The game writes it while you record, with the FFmpeg the install already has, so there is nothing to do
   afterwards.

The video is the window's picture at its own size (scaled down if it is bigger than 4K), with the colour look
if you use one and without the port's menu and notices (as a screenshot's is), at 30 pictures a second
(`GT5_REC_FPS`, 5 to 60). It runs in real time: when the game draws fewer pictures than that, a picture is
shown twice. It is H.264 at about 12 Mbit/s for 1080p, roughly 90 MB a minute (more for a bigger window),
made by the processor at below-normal priority. `GT5_REC_CODEC=nvenc` (NVIDIA), `amf` (AMD) or `qsv`
(Intel) has the graphics card make it instead, which leaves the processor more for the game; if that does not
start, the processor makes it. Below 1 GB free the recorder stops taking pictures and says so. DirectX 12
only, and not while frame generation is on (a notice says so, as for screenshots). The video has no sound.

When no FFmpeg is found (`GT5_REC_FFMPEG` can name an `ffmpeg.exe`), or with `GT5_REC_CODEC=png`, a recording
is PNG pictures (`frame_000001.png` and so on) instead, and from the GT5 folder
`powershell -ExecutionPolicy Bypass -File scripts\encode_replays.ps1 -All` makes them into a video afterwards
(`-List` shows the recordings, `-DeleteFrames` takes the pictures away after a good encode). Pictures are
slow to write, so at 1080p and above a picture recording repeats more pictures than a video one.

`logs\play.err` has `[rec]` lines: recording started (the folder, the frame rate), the encoder, stopped (the
pictures, the seconds, the repeats), and anything that went wrong. FFmpeg's own messages are in
`ffmpeg.log` beside the video. Tried here in the menus, not yet in a race or replay: say how it does in the
discussions.

<a id="discord"></a>
**Q: Can the game show on my Discord profile ("Playing Gran Turismo 5")?**

Yes, as an option. Discord wants every game that does this to have an application ID, and the port has
none of its own yet, so you make one (free, a minute):

1. On [discord.com/developers/applications](https://discord.com/developers/applications) press
   **New Application** and name it. The name is what Discord shows after "Playing", so `Gran Turismo 5`
   is the obvious one.
2. Copy its **Application ID** (on the General Information page).
3. Paste it into launcher > **Game** > **Discord application ID**
   (or `set "GT5_DISCORD_APP=<the id>"` in `settings.bat`).

From the next start of the game, with Discord running on the same PC, your profile shows the game and the
time played, and while you drive "On track" with the lap and your position (where the
[car's data](#car-data) can be read). A picture named `gt5` among the application's Rich Presence art
assets is shown with it. The port only talks to the Discord program on your PC, and Discord's own
Activity Privacy setting still decides who sees it. Windows only for now. Empty box: off, and nothing of
this runs. Not yet tried with the real Discord: say how it does.

<a id="car-data"></a>
**Q: Can dashboards, rev lights or bass shakers read the car (SimHub and the like)?**

Yes, as an option: launcher > **Game** > **In a race** > **Send car data to other programs** (or the Game
page of the F1 menu). GT5 has no such feed of its own, so the port reads the car from the game while you
drive and sends it over UDP in a format those programs already know:

| Choice | What is sent | Set the other program to |
|---|---|---|
| DiRT Rally format | 264 bytes, the "extradata 3" packet, to port 20777 | DiRT Rally 2.0 (in SimHub: that game, UDP port 20777) |
| OutGauge format | 92 bytes, Live for Speed's OutGauge packet, to port 4444 | Live for Speed / OutGauge |

It carries revs, speed, gear, the pedals, steering, sideways and forward acceleration, the shift light and
its revs, fuel, and in a race the lap, lap times and position. The game keeps no plain numbers for the
car's place on the track, tyres, suspension or wheel speeds, so those stay zero: dashboards, rev lights and
engine or gear shakers have what they need, motion rigs only the accelerations. Nothing is sent outside a
race, in a replay or in B-Spec, and with the setting off nothing is read and no socket is opened.

It goes to this PC unless **Send it to** names another address on your network (a second PC, a phone or
tablet with a dashboard app): `192.168.1.20`, or `192.168.1.20:20777` for another port.

| `settings.bat` | Effect |
|---|---|
| `set "GT5_TELEMETRY=dirt"` | Send the DiRT Rally format; `outgauge` for OutGauge; unset = off |
| `set "GT5_TELEMETRY_ADDR=192.168.1.20"` | Where to (unset = this PC, the format's usual port) |

`logs\play.err` has `[telemetry]` lines: whether the car's data was found in your game version, where it
goes, and the first packet. Lap times and position are not there on the Asian 2.01 game. Not tried with
SimHub or a real device here yet: say in the
[discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions) what yours shows.

<a id="race-displays"></a>
**Q: Can it show my pedals, how this lap compares with my best, or the cars around me?**

Yes, all off until switched on: launcher > **Game** > **In a race**, or the Game page of the F1 menu.

- **Show pedals and steering**: bottom right, two bars that grow from the middle. Above, the steering to
  the left and right; under it the brake to the left and the accelerator to the right. They show what the
  car got, after the game's own assists and smoothing. The steering bar's end is the most the wheel has
  turned in this race, so turn fully each way once before judging it.
- **Show lap time difference**: top centre, this lap against your best whole lap of this drive at the same
  place on the track; green when ahead, amber when behind. It needs one whole lap first (from the line to
  the line, so not the lap of a standing start) and shows from the lap after it. A restart begins again.
- **Radar**: a small view from above, your car in the middle and the cars around it out to the range (20, 30,
  50 or 80 m), each turned the way it points. Three styles: *Standard* (your car red, the others blue, amber
  while one is beside you, rings at half the range and at the range), *Crosshair* (lines crossing at your car,
  faint rings, light grey cars and an orange cone toward any car close beside, behind or ahead of you, stronger
  the closer it is) and *Minimal* (no background, only the cars and a red cone). Left, right, bottom middle,
  top middle (under the game's lap time) or *Own place*, set in percent of the picture from the left and from
  the top; the whole radar always stays on the picture. *Only with a car close by* shows it only then.
  `GT5_HUD_RADAR=1` (or `near`), `GT5_HUD_RADAR_STYLE=cross` (or `minimal`), `GT5_HUD_RADAR_RANGE=30`,
  `GT5_HUD_RADAR_POS=right` (`bottom`, `top` or `custom`), `GT5_HUD_RADAR_X=50` and `GT5_HUD_RADAR_Y=30`
  (both set, they win over the position), `GT5_HUD_RADAR_SIZE=140`. Not on the Asian 2.01 game. Cars more
  than about 6 m above or below the road you're on (a bridge) are left out.

They are drawn by the port over the game's picture, like the F1 menu, and go away with the HUD
([F7](#hide-hud)), in replays and in the menus. Which way is left is taken from your controller the first
time you steer; with a wheel it starts with a guess, so tell us if the steering bar is mirrored.

<a id="colour-look"></a>
**Q: Can I change the colours of the picture?**

Yes: launcher > **Display** > **Colours**, or the end of the Display page of the F1 menu, where a change
shows at once. Nothing is changed until you pick something.

- **Colour look**: Vivid, Warm, Cool, Soft or Black and white.
- **Colour strength**, **Contrast**, **Brightness** and **Warmth**: four numbers that work on top of the
  look, or on their own. 100 (the first two) and 0 (the last two) are the game's own picture.

It is one pass over the finished picture, so the game's HUD and menus change with it; the F1 menu does
not. It works with DirectX 12 and not together with frame generation; with Vulkan the launcher greys the
rows. Screenshots the game saves itself (Photo Mode) keep the game's own colours. In `settings.bat` the
keys are `GT5_LOOK` (`vivid`, `warm`, `cool`, `soft`, `mono`), `GT5_LOOK_COLOUR`, `GT5_LOOK_CONTRAST`,
`GT5_LOOK_BRIGHT` and `GT5_LOOK_WARM`.

**Old-console picture** in the same place cuts the finished picture into big square pixels (480, 360, 240
or 144 lines) with fewer colours, like a late-1990s console: `GT5_LOOK_PIXELS`. It is only a look; the game
draws what it drew and does not run faster with it.

<a id="own-music"></a>
**Q: Can the game play my own music?**

Yes, as an option. On a PS3, GT5 could play songs from the console's music library in races and menus;
the port gives it a folder of your files instead.

1. Launcher > **Game** > **Sound** > **Play my own music in the game**.
2. Put music in the folder named `music` beside the game (**Open the music folder** makes and opens
   it), or name another folder in **Music folder**. Folders inside it are played too.
3. In the game: **Options** > **Sound**. Menus, races and slideshows each have a row there for your own
   music. Press its button to pick the music (on a PS3 that opened the console's music list; the port
   takes the whole folder at once, with no list to pick from), then tick its box. The game keeps both in
   your save. Until this is done the game plays its own music, and the log has no `[music] selected` or
   `[music] saved selection` line.

Files play in name order (`2 - song` before `10 - song`), or mixed with **Shuffle the music**, and begin
again after the last one. MP3, M4A and AAC, FLAC, OGG, Opus, WAV, WMA and most other kinds FFmpeg reads
work; a file that can't be read is skipped and named in the log. Surround files are mixed down to
stereo.

| In `GT5\settings.bat` | What it does |
|---|---|
| `set "GT5_MUSIC=1"` | Your own music is on (unset = the game is told there is none, as before) |
| `set "GT5_MUSIC_DIR=<folder>"` | The folder, with its full path (unset = `music` beside the game) |
| `set "GT5_MUSIC_SHUFFLE=1"` | Mixed order |
| `set "GT5_MUSIC_MENU_DIR=<folder>"`, `GT5_MUSIC_RACE_DIR`, `GT5_MUSIC_SLIDESHOW_DIR` | A folder for menus, races or slideshows (unset = the music folder) |
| `set "GT5_MUSIC_PRERACE_DIR=<folder>"`, `GT5_MUSIC_POSTRACE_DIR` | A folder for the screens just before or after a race (unset = the menu one) |
| `set "GT5_MUSIC_FINISH_DIR=<folder>"` | Played once your car has finished a race, in B-Spec too (unset = the race music plays on) |
| `set "GT5_MUSIC_NEXT_KEY=F9"` | The key that skips to the next song of your own music, in races and menus (unset = F5, `none` = no key; never one of your driving keys) |
| `set "GT5_MUSIC_FINISH_AT=line"` | The finish music starts as your car goes over the finish line: the game's queued race music (about 2.5 seconds) is dropped there (unset: the queued music plays out and the finish music fades in as the results come up) |
| `set "GT5_MUSIC_DEALER_DIR=<folder>"`, `GT5_MUSIC_USEDCAR_DIR`, `GT5_MUSIC_GTAUTO_DIR`, `GT5_MUSIC_TUNING_DIR`, `GT5_MUSIC_REWARD_DIR` | A folder for the new car dealerships, the used car dealership (with the Master Mod also the Online Collector's Dealership), GT Auto, the tuning shop, and the car reward screen (after buying a car or opening a car ticket). Unset = the game's own music there; a folder with no music in it = the menu one. Needs your own music for menus in the game's options |
| `set "GT5_MUSIC_DEALER_KEEP=1"`, `GT5_MUSIC_USEDCAR_KEEP`, `GT5_MUSIC_GTAUTO_KEEP`, `GT5_MUSIC_TUNING_KEEP`, `GT5_MUSIC_REWARD_KEEP` | The menu music that is playing goes on there instead of that screen's own music, and the same song goes on after it (wins over the folder). At GT Auto, and on the car reward screen reached from the GT Mode menu, it plays on while the game loads that screen; if the load takes longer than usual it can still fade and come back. Only your own music can be kept, not the game's |

**A folder per situation.** Below **Music folder**, menus, races and slideshows can each have a folder of
their own, and so can the screens just before and after a race (the game plays its menu music there) and
the moment your car has finished a race (the race music fades out, then that folder plays in place of the
game's own short finish tune; in B-Spec races, where nobody drives your car, it starts with the game's finish
tune, which it replaces). An empty row
uses the music folder; before and after a race, the menu one. Each plays only where the game's own options
use your own music for that choice: menus for the menus and the screens around a race, races for the race
and its finish. Europe 1.00 and 2.11, and the American 2.11, which has the same code in the same places;
on other releases the menu folder plays everywhere. The log's
`[music] the game starts its music for ...` lines say which folder each one took.

Reading and decoding the files was tested on its own with about thirty kinds of file. Players have used
the folders in menus, races and at the finish on Europe 2.11; say in the
[discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions) how it goes on yours. On Linux the build
needs FFmpeg's libavformat development files (Debian and Ubuntu: `libavformat-dev`, which
`setup.sh --install` adds); without them the option does nothing.

<a id="surround"></a>
**Q: Does it play 5.1 or 7.1 surround sound?**

Launcher > **Game** > **Sound** > **Speakers** (also on the F1 menu's Sound page; it counts from the next start).
**Stereo** is the default and suits headphones and two speakers. **5.1** or **7.1** tells the game that the
console's output has that many channels, as a PS3 on a surround receiver would: the game then mixes its sound
for those speakers, and the PC gets all of them. Set your speakers up in Windows first (Sound settings > your
output > Speaker setup). If the output has fewer channels than you chose, the sound is mixed down for it
(7.1 to 5.1, or to stereo).

The game's own Sound options have a speaker setting too. As far as the game's code reads, with **7.1** it puts
sound on the back speakers only when that setting includes them; otherwise it mixes for 5.1 and the back
speakers stay quiet. Not tried with real surround speakers yet: if the side and back speakers sound swapped on 7.1, set
`AUDIO_SWAP_SIDE_BACK=1` in `GT5\settings.bat` and say so in the
[discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions).

<a id="sound-gaps"></a>
**Q: The sound has short gaps or crackles when the processor is busy.**

The game makes its sound in small blocks, one every 5.3 ms. When the processor is too busy, a block comes
late and the sound waits for it. The log (`GT5\logs\play.err`) has one line a minute about it:
`[audio] late 31, longest gap 16 ms, ring 30 ms (...)`: how many blocks were late, the longest wait, and how far
ahead of the speakers the sound was. Settings that can help, all off unless you set them in `GT5\settings.bat`:

- `AUDIO_LEAD_ADAPT=1`: the speakers play on through a short wait instead of a gap. When a long wait still
  gets through, the sound runs a little further ahead (up to 48 ms more, `AUDIO_LEAD_MAX_MS`), and comes back
  when the gaps stop. If the game's sound work is slower than real time all along (the `ring` figure stays
  well under 30 ms), running further ahead can't help: the processor needs to be less busy.
- `AUDIO_CONCEAL=1`: a gap that does get through starts with the last bit of sound played backwards and is
  faded at both edges, so it doesn't click.
- `AUDIO_CHAIN_PRIO=2`: the game's sound work runs ahead of the other busy parts of the port (on 4-core
  processors). `AUDIO_CHAIN_CORE=3` asks Windows to prefer that processor for it.

<a id="photo-export"></a>
**Q: Where do exported Photo Mode pictures go?**

Photo Mode's export (to the PS3's photo library) saves the picture as a file in the folder named `photos`
beside the game, named by date and time (`GT5_2026-12-04_18-30-05.jpg`); nothing is ever overwritten.
Launcher > **Game** > **Sound** has **Photos folder** just under the music rows to put them elsewhere
(`GT5_PHOTO_DIR`). Not tried in the game yet.

**Q: What resolution does it render at?**

The game runs its own 1080p mode (`PS3_VIDEO_MODE=1080`, the default; Display > **Game's video mode** can pick
its 720p mode, see [Widescreen and ultrawide](#faq)) and the picture is drawn at the
launcher's **Resolution**: 720p, 1080p, 1440p, 4K or 5K. Higher costs only graphics card time. On a
screen smaller than the picture it is scaled down, which smooths edges further. For slow graphics chips
the list also goes down to 540p, 480p, 360p and 240p: the picture is drawn that small and stretched.

**Q: Vulkan instead of DirectX 12?**

Launcher > **Display** > **Renderer**. DirectX 12 is the default and is faster on Windows; Vulkan is what
the Linux build uses. A few settings are DirectX 12 only, and the launcher greys them with Vulkan. Both
renderers are built by default; if Vulkan's parts couldn't be downloaded, the next update retries.
`add_vulkan.ps1` adds Vulkan by hand, `add_vulkan.ps1 -Remove` leaves it out.

**Q: My copy has a game update (2.xx). What about DLC and the Master Mod?**

Updates up to 2.17 work. Launcher > **Help** > **Game version and DLC** brings the game to any version
from Sony's servers, and **Help** > **GT5 Master Mod** installs the Master Mod. See
[Game updates](#game-updates), [Game mods](#game-mods) and [DLC](#dlc).

**Q: Is there a ready-made download?**

No, and there can't be: a built `gt5.exe` contains GT5's code, so sharing it would mean sharing the game.
Please don't ask for builds or share them. The [installer](#install) builds it for you.

<a id="slow-pc"></a>
**Q: It's slow on my PC or laptop.**

On most PCs the CPU sets the pace, so lower graphics settings rarely help. The launcher's **Detail** page
has what takes work off the CPU (the same rows are in the F1 menu). Its first row, **Detail**, sets the
others in one step: Lighter, Light, Very light and 1999 each give up more of the picture, and Original
puts everything back. In races with many cars,
**Car detail** at 50 % does most: on one 6-core processor a
16-car race went from 19 to 39 fps; it goes down to 10 %. **Track detail** does the same for the track's
own objects, **Shadow distance**, **Shadow layers** and **Shadows from lamps** shrink the track's shadow
passes, **Simplest models** draws everything in its simplest form, and **Cars cast no shadows** and
**No cars in reflections** leave the cars out of two of the game's passes. **Cars in a race** starts races
with fewer cars (12, 8, 6 or 4; licence tests and missions keep their own), **No rear-view mirror** stops the second drawing of the track for the
cockpit view's mirrors, and **No spectators** and **No rain and dirt on the glass** leave those out. **Sun shadows
redrawn** and **Reflections redrawn** make the game redraw those two extra pictures of the scene less often
(30, 15 or 8 times a second), and **No car interiors** loads the cars without their cockpits. **Texture detail** and the lower **Resolution** steps (down to 240p, on the Display page)
help a slow graphics chip. **Frame rate: 30 fps** (Display page) runs the game at its own 30 frames a second
at full speed and takes about a third of the work off the CPU: a steady 30 instead of a rate that swings
below 60. **Frame generation**, the row under it, can make a picture between each two so the screen shows 60
again (DirectX 12 and Vulkan). On a laptop, plug it in and set Windows' power mode to
*Best performance* (and the maker's performance mode): a tester's laptop CPU was held at 2.9 GHz instead of
4.2 by its power limit. On a CPU with few cores the race itself keeps real time: when it falls behind, its
thread is put first.

**Q: Setup says "venv\Scripts\python.exe is not recognized" or "cannot find analysis\version.json".**

Setup hasn't finished. Run `powershell -ExecutionPolicy Bypass -File setup.ps1` in the install folder (the
one with `setup.ps1`): it lists anything missing and builds once everything is there.

**Q: The window stays black.**

Look in `GT5\logs\play.err` for `open FAIL '/dev_bdvd/PS3_GAME/USRDIR/GT.VOL'`: the game's 12 GB data file
isn't in `GT5\vfs\PS3_GAME\USRDIR`. Copy it from your dump (pieces from a FAT32 drive, `GT.VOL.66600` and
so on, are joined automatically). Otherwise, [report it](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=2-problem.yml)
with `play.err`.

**Q: The picture froze, but the menu sounds still react.**

Restart, then attach that run's log to [issue #10](https://github.com/MormonFTP-hub/gt5-recomp/issues/10)
with your graphics card. After a restart it's `GT5\logs\play.prev.err`. Its `[d3d-fail]`, `[HANG]` or
`[SLOW]` lines say what happened.

When the game stops for more than 12 seconds, crashes, or loses the graphics card, it also writes one
report file, `GT5\logs\freeze_<date>-<time>.txt` (or `crash_...`): what every thread of the game was doing
and waiting for, the graphics state, your settings and the last lines of the log, with your user name
removed. The launcher then shows one line with a **Make a report** button that puts it in a `.zip` for
you to attach; nothing is sent anywhere by itself. A report that ends with `== after` was only a long
stall: the game went on.

**Q: How do I attach my log? GitHub won't take it.**

Launcher > **Help** > **Save logs for a report** (or **Make a report** / **Save a report** after a crash or a
freeze) makes a `.zip` on the desktop that GitHub accepts, with your user name, PC name and folders removed.
For a graphics problem, say the mode, track and weather too.

<a id="move"></a>
**Q: Can I move the game to another drive?**

Yes. Close the launcher and game, move the whole install folder, and start `GT5Launcher.exe` from the new
place once (it fixes the desktop shortcut). The next update rebuilds the parts that remember the old path.

**Q: How do I clear the shader cache?**

Launcher > **Help** > **Clear the shader cache**, or `ClearShaders.bat` (close the game first). Shaders are
cached in `GT5\scratch\rsx_shader_cache_v2` (Linux: `GT5/shadercache`) so they're built once. Clearing frees
space; the first visit to each car and track then stutters again. A stale cache can't cause a wrong
picture. Saves and settings are untouched.

<a id="shaders"></a>
**Q: What are "Preparing shaders" and "Asynchronous shader loading"?**

Two ways to keep new shaders from pausing the game.

- **Preparing shaders:** after an update or a setting that changes shaders, the launcher builds the shaders
  your game has used before, in a short step before the game starts (`GT5\logs\prepare.log`). Shaders used
  with other settings are made for the new ones too. Display > **Prepare shaders before playing** > **Off**
  skips the step (DirectX 12; Vulkan keeps its own list).
- **Asynchronous shader loading** (Display, on by default, DirectX 12): a part whose shader isn't ready is
  drawn with a stand-in until it is, instead of pausing. **Off** waits. Vulkan always works this way.

<a id="player-name"></a>
**Q: The game calls me "User". Can I change it?**

Launcher > **Game** > **Player name** (up to 16 characters, from the next start), or
`set "PS3_USER_NAME=Jess"` in `settings.bat`. It changes what GT Life and races show, not your save.
With DLC installed the game shows it as an online name: only letters, digits, `-` and `_` (3 to 16),
starting with a letter, so "Jess K." shows as "JessK"; a name that can't be written that way shows as
"PS3Player".

<a id="trophies"></a>
**Q: Does the game still give trophies?**

Yes. It hands them out as on the console and they are kept on this PC, in `GT5\gamedata\trophies`. Nothing
is sent to PlayStation Network. The launcher's **Play** page says how many you have, and **Trophies...**
lists all of them with their pictures, grades and the day you earned each; hidden ones stay hidden until
you earn them. In the game, **Trophy earned** and the trophy's name show in the top right corner for a few
seconds (`set "GT5_NOTICES=0"` in `settings.bat` for no corner notices). The platinum comes with the last of
the others. Updates never touch them.

<a id="saves"></a>
**Q: Where are my saves? Can I use an RPCS3 save?**

```
GT5\gamedata\dev_hdd0\home\00000001\savedata\BCES00569-GAME     (Europe)
GT5\gamedata\dev_hdd0\home\00000001\savedata\BCUS98114-GAME     (US)
```

Same layout as a PS3 and RPCS3. To bring a save over, close the game, back up the port's folder, and copy
the whole `<title ID>-GAME` folder (and `-BKUP` if there is one) from RPCS3's
`dev_hdd0\home\00000001\savedata`. Copy the folder, not the files in it; the title ID must match your disc.
Updates never touch `GT5\gamedata`.

<a id="linux"></a>

## Linux

A native x86-64 build with Vulkan and SDL2. Players have raced on it (for example on a Radeon RX 7900
XTX, [#20](https://github.com/MormonFTP-hub/gt5-recomp/issues/20)), but it gets less testing than Windows.

**1. Build dependencies**

```bash
git clone https://github.com/MormonFTP-hub/gt5-recomp
cd gt5-recomp
bash setup.sh --install-deps
```

`--install-deps` uses apt, dnf, pacman or zypper and may ask for your password. Two `[missing]` game files
on the first run are expected.

**2. Game data**

```bash
mkdir -p GT5/vfs/PS3_GAME
cp -a "/path/to/your/disc/PS3_GAME/." GT5/vfs/PS3_GAME/
```

Check that `GT5/vfs/PS3_GAME/USRDIR/EBOOT.BIN`, `GT5/vfs/PS3_GAME/PARAM.SFO` and
`GT5/vfs/PS3_GAME/USRDIR/GT.VOL` exist (no nested `PS3_GAME`). Setup unlocks the executable itself. For a
game update, see [Game updates](#game-updates).

**3. Build**

```bash
bash setup.sh --no-build && bash setup.sh
```

The first build takes 20 to 60 minutes and makes `GT5/build-linux/gt5`. With Clang 20 or newer, one very
large generated file (`wgen_w018CAD00.c`) is built at `-O1`, since Clang 23 stalled on it at `-O2`. If it
still takes too long, `cmake -B GT5/build-linux -DGT5_WGEN_CAD00_OPT=-O0` and then `bash setup.sh` again.

**Play:** `bash GT5/play.sh`. Logs are in `GT5/logs`. Put your own settings in `GT5/settings.sh` as
`export NAME=value` lines; they survive updates. Full screen: `echo 'export PS3RECOMP_VK_FULLSCREEN=1' >> GT5/settings.sh`.
Any controller SDL2 knows works, and the keyboard as on Windows.

**Update:** `git pull`, then `bash setup.sh`.

**Not on Linux yet:** the launcher and installer, the F1 menu and what it draws over the game (radar, inputs,
lap delta), screenshots and recording, steering wheels, monitor choice, ultrawide. Movies and the on-screen
keyboard are untried. Please report picture bugs with a screenshot. `play.sh` names any setting in
`settings.sh` that the Linux build doesn't use, at the start and at the top of `GT5/logs/play.err`.

**Detail settings and mods (optional):** `GT5_LINUX_FULL=1 bash setup.sh` also builds the Detail settings
(`PS3_CAR_DETAIL`, `PS3_WORLD_DETAIL`, shadows, crowd) and the parts that hook into the game code (mirrors,
reflections, chase camera, mods that replace game files), as on Windows. Car-stats mods stay Windows-only.
Not yet tried in a race on Linux; without it the build is as before. `GT5_LINUX_FULL=0 bash setup.sh` takes
them out again.

<a id="steam-deck"></a>

### Steam Deck

The Linux build runs on a Steam Deck in a distrobox (builds, boots, races, sound in time). SteamOS's
system files are read-only, so build inside an Ubuntu box. In desktop mode, in Konsole:

```
distrobox create --name gt5 --image ubuntu:24.04
distrobox enter gt5
git clone https://github.com/MormonFTP-hub/gt5-recomp
cd gt5-recomp
bash setup.sh --install-deps
```

Then copy your game files in as above and run `bash setup.sh` inside the box. It needs about 30 GB on the
internal drive; the first build takes one to two hours.

To play from Game Mode: Steam > *Add a Non-Steam Game* > `/usr/bin/distrobox-enter`, with launch options
`-n gt5 -- bash /home/deck/gt5-recomp/GT5/play.sh` (setup prints the exact line). Leave full screen off.
Expect about 25-30 fps in menus and 8-10 in races: the Deck's CPU is the limit. Watch mode
(`export LD_WATCH=1`) suits B-Spec races and replays.

**Steam Deck settings (optional):** add the word `deck` at the end of the launch options
(`... GT5/play.sh deck`). The window opens at the Deck's 1280x800, the game runs at 30 frames a second at
its normal speed (as Frame rate 30 on Windows), and the Detail settings are those of the Windows launcher's
"Very light" step. Their car, track and shadow parts
need the build from `GT5_LINUX_FULL=1 bash setup.sh`. Anything in `GT5/settings.sh` still wins. Untried on a
Deck so far.

**Thread priority inside the box (optional):** the game asks for a higher priority for its busiest threads
(PPU, RSX) and a lower one for housekeeping threads, as it does on Windows. Inside an unprivileged distrobox
those requests are refused (SteamOS caps raising a priority at nice -8, and GameMode can't reach into the
container), so every thread runs at normal priority. One command, run outside the container, lets them
take effect:

```
sudo setcap cap_sys_nice+ep ~/gt5-recomp/GT5/build-linux/gt5
```

Run it again after every rebuild: an update replaces the file, and the setting goes with it. `setup.sh`
prints this line when it isn't set. With it set, Linux starts the game in its secure mode, which ignores
loader variables such as `LD_LIBRARY_PATH` and `LD_PRELOAD`.

<a id="requirements"></a>

## Requirements

- **Windows:** Windows 10 or 11 (x64), a Direct3D 12 graphics card.
- **Linux:** x86-64 with FFmpeg 6.1 or newer (Ubuntu 24.04, Linux Mint 22 or similar) and a Vulkan driver.
- A 64-bit processor with SSE4.2 (Intel from 2008, AMD from 2011; fastest with AVX2, see
  [older processors](#older-processors)) and 16 GB of RAM for the first build.
- About 25 GB free (30 GB on Linux), including about 17 GB of game files.
- Your own GT5 disc dump. No PS3 system software file and no RPCS3 are needed.
- Compiler: the installer fetches standalone tools ([no Visual Studio needed](#no-visual-studio)), or use an
  installed Visual Studio 2022 with *Desktop development with C++*, *C++ Clang tools for Windows* and a
  Windows SDK. Git and Python are fetched into the install folder when needed.

<a id="older-processors"></a>

### Older processors

The game is built on your PC for its processor; setup and updates pick the level, nothing to choose.

| Processor | Built for |
|---|---|
| Intel Core 4th generation (2013) and newer, AMD Ryzen, other AMD from 2015 | AVX2 (fastest) |
| AMD FX-4300 / 6300 / 8300, A8 / A10 from 2012 to 2014 | AVX and FMA |
| Intel Core 2nd and 3rd generation, AMD FX-4100 / 6100 / 8100 | AVX |
| Intel Core 1st generation; most Pentium, Celeron and Atom without AVX | SSE4.2 |

Below AVX2 the game is the same but runs more slowly. A copy moved to a PC with an older processor says so
when it starts; **Update now** (or `Update.bat`) then builds it for that PC. To pick a level by hand,
`set GT5_CPU=avx` (or `avx2`, `avx-fma`, `sse42`) before `GT5\scripts\build.cmd gt5`; on Linux
`GT5_CPU=avx bash setup.sh`.

<a id="pc-check"></a>

### A processor that calculates wrongly

Some PCs have one or two logical processors that give wrong results (seen on a 14th generation Intel
desktop CPU), which breaks the long build with errors that make no sense. Setup tests every processor
first and leaves out any that fail, and tells you which. Run the test by hand with
`powershell -ExecutionPolicy Bypass -File pc-check.ps1`. The PC still has the fault: the newest BIOS (for
Intel 13th and 14th generation it includes Intel's fix), default CPU settings and standard memory speed
usually cure it.

<a id="no-visual-studio"></a>

### No Visual Studio needed

Without Visual Studio, setup runs `get-toolchain.ps1`, which puts the compiler tools in the install folder
(`tools\toolchain`): LLVM 19.1.5 (clang-cl), CMake, Ninja, and Microsoft's C++ libraries and Windows SDK
(via [mmozeiko's portable-msvc.py](https://gist.github.com/mmozeiko)). About 1.5 GB, every download
checked, no administrator rights; delete the folder to remove it. Microsoft's part is under Microsoft's
licence, which the script shows before it continues.

<a id="which-copy-of-gt5"></a>

## Which copy of GT5

Use your disc's own executable (`PS3_GAME\USRDIR\EBOOT.BIN`, version 01.00 in `PARAM.SFO`), or a game
update's executable together with its data (see [Game updates](#game-updates)).

| Release | Title ID | Status | SHA-1 |
|---|---|---|---|
| Europe | **BCES00569** | tested | `EBOOT.BIN` `1FFABF4C029CF3099579B73425C91C1FD48CAFCA`, decrypted `EBOOT.elf` `1535B865EC7DD58E7704B378B8621532ECF844E1` |
| North America | **BCUS98114** | run by players | decrypted `EBOOT.elf` `40126D2D14B0A95B9601BB11E3A6E778186067AC` |
| Asia | **BCAS20108** | tested | decrypted `EBOOT.elf` `49A3662D4B541BB4E0C2E72D2602F89FEB710E71` |
| Asia, update 2.01 | **BCAS20108** | tested | decrypted `EBOOT.elf` `96DEA35B194AA80E993CAD9EBE42E96072F3A3D5` |
| North America, update 2.17 | **BCUS98114** | tested | decrypted `EBOOT.elf` `12EF249F9B95591E08251AC85F103B1451DA23BF` |
| Europe, update 2.17 | **BCES00569** | tested | decrypted `EBOOT.elf` `306F86C62B9F03041C903BE96AC59E5C3F130452` |

The recompiled code is generated from your own executable, so most things work on any release. The few
addresses that differ are found by `GT5\scripts\version_addrs.py` (run by setup). If it prints
`NOT FOUND`, please open an issue with its output (text only, never game files). Check a hash with
`Get-FileHash <file> -Algorithm SHA1`.

<a id="game-updates"></a>

### Game updates (2.xx)

An update brings a new executable and data (in `PDIPFS`); the port needs both, matched.

<a id="game-version"></a>

**Easiest:** launcher > **Help** > **Game version and DLC**. Pick 1.00, any update up to 2.17, or 2.11 for the
[Master Mod](#game-mods). The launcher downloads Sony's official packages, checks them against Sony's list
(`GT5\scripts\gt5_updates.txt`), installs them and rebuilds the game (about 20 minutes after the download;
1.05 to 2.17 is about 4.6 GB). If anything fails, the game is put back as it was. Packages are kept in
`downloads\game-updates`. Remove a game mod before changing versions. Without the launcher:
`powershell -ExecutionPolicy Bypass -File GT5\scripts\game_version.ps1 -To 2.11`.

**From your own `.pkg` files:** launcher > **Help** > **Install a game update or DLC (.pkg)**. Pick every
update from 1.05 up to the one you want (they install in order). Without the launcher:
`GT5\scripts\install_pkg.ps1 <folder with the .pkg files>`, then `Update.bat`.

**By hand:** copy `dev_hdd0\game\<title ID>` from your PS3 (or unpack each package in order with
`venv\Scripts\python GT5\scripts\ps3_unlock.py pkg <the .pkg> GT5\hdd0\game`) to `GT5\hdd0\game\<title ID>`,
then run `setup.ps1`. It unlocks the update's executable and rebuilds. With the update's data but the
disc's executable, the game stops on a black screen before the main menu.

<a id="game-mods"></a>

### Game mods (the GT5 Master Mod)

Launcher > **Mods** (or **Help**) > **GT5 Master Mod** > **Install it**. It brings the game to 2.11 if needed, downloads
the newest [Master Mod](https://gt5mm.gt-mod.site/) (by Nenkai and ddm) for your release from the mod's site
(about 400 MB), checks that it fits your game, installs it and rebuilds. When a new version comes out the
button reads **Update to x.y.z**; **Remove it** restores the game's own files. **From a zip...** installs
another `PDIPFS` mod or a zip you downloaded.

Replaced files are kept in `USRDIR\PDIPFS_before_mod`, and nothing in the zip is run. The first start
afterwards takes longer. A save made with the mod may not load without it, so the save is
[backed up](#save-backups) by itself before the mod goes on or comes off. Without the launcher:
`GT5\scripts\master_mod.ps1 -Get` (game at 2.11) or `-Remove`.

**Debug Cam add-on.** The Master Mod's zip also has an optional add-on: in Photo Mode during a replay, a
free debug camera takes the place of the walking camera. With the Master Mod installed, the **Mods** page
shows a **Debug Cam add-on** tick (off until you tick it). Ticking it puts the add-on's files over the
mod and keeps the mod's own in `USRDIR\PDIPFS_before_addon`; unticking puts them back. Removing or
updating the Master Mod takes the add-on off first. Without the launcher:
`GT5\scripts\install_mod.ps1 -Addon Debug_Cam_Addon` (add `-Off` to take it off).

<a id="sharing-mods"></a>
### Installing and sharing mods

A mod for `GT5\mods` (a game-code, data, car-stats or events mod; [MODDING.md](MODDING.md#3-game-code-mods-gt5mods)
says how to make one) travels as a zip with its `mod.json` in it.

- **Install a mod (.zip)...** on the **Mods** page checks the zip against your copy of the game and puts the
  mod in `GT5\mods`. Only the `mod.json`, text files and a preview picture are taken out of a zip; anything
  else in it is left out, and nothing is ever run. A mod with a mistake that would stop the game being built
  is refused with the reason.
- **Share...** beside a mod saves it as a zip for someone else to install. The mod the **Car stats** window
  writes gets the zip's name as its own. RPCS3 patches aren't shared this way: anyone can add the same patch.
- A mod with a `files` folder (its own copies of files of the game) is not carried in a zip: its folder
  is copied into `GT5\mods` by hand (**Open the mods folder**).
- Under a mod's name the page says when it **can't work as it is**: made for another version of the game,
  or not built into the game yet (press **Build the game again**).
- **The order.** When two mods that are on change the same thing (the same car value, event value, file or
  piece of the game's data), the one higher on the page wins, and the page says so under both of them
  ("This mod and X both change car values; X wins."). The ▲ and ▼ beside a mod move it; the order is kept in
  `GT5\mods\order.txt` (one folder a line, top first) and is used the next time you start the game. For the
  game's code the name first in the alphabet wins instead, whatever the order.
- **Find mods...** shows the list of mods other players have shared ([`mods-index.json`](mods-index.json)
  in this repository). Nothing is downloaded until you press a button: **Get the list** downloads that list
  from GitHub, and **Install** on a mod downloads that one mod's zip from the address the window shows
  (https only), checks that it is exactly the file the list names (its size and SHA-256), keeps it in
  `downloads\mods`, and installs it as **Install a mod (.zip)...** does. To have your mod in the list, post
  it in the Workshop Discord's #gt5-mods forum.

Without the launcher: `venv\Scripts\python.exe GT5\scripts\mod_tool.py status` (also `check`, `install` and
`export`; its first lines say how).

<a id="save-backups"></a>
### Save backups

Launcher > **Mods** > **Save backups** > **Back up the save now** writes your whole save (progress, garage,
replays, ghosts and Course Maker tracks) as one zip in `GT5\save_backups`. It can be done while the game
runs. **Restore a backup...** puts one back, with the game closed: the save as it is at that moment is
backed up first, so a restore can be undone. A backup is also made by itself before a mod for the game's
files (the Master Mod) is installed or removed; the newest 10 of those are kept, and the ones you make
yourself are never deleted. Updating the port doesn't touch the folder. Without the launcher:
`venv\Scripts\python.exe GT5\scripts\save_backup.py backup` (also `list` and `restore <zip>`).

<a id="save-edit"></a>
### Credits and levels

Launcher > **Mods** > **Save backups** > **Credits and levels...** shows the credits and the A-Spec and
B-Spec levels in your save and lets you change them, with the game closed: credits up to 20,000,000 (the
most the game lets you hold), levels from 0 to 40. The whole save is backed up first and the window names
the zip, so **Restore a backup...** undoes it. With a higher level in the save, the game tells you level by
level what it opens the next time you go into GT Mode, with its own messages. The experience points are
left as they are. Cars and paint are in [Garage and gifts](#garage-edit); event results can't be changed yet.

Without the launcher: `venv\Scripts\python.exe GT5\scripts\save_edit.py show`, and
`... save_edit.py set --credits 500000 --aspec-level 20` (also `--bspec-level`, `--aspec-exp` and
`--bspec-exp`). Its first lines say how the save file is laid out.

Tried so far in the game's menus on the European 1.00 release only; a race after a level change, and a
2.xx save in the game after an edit, have not been tried. If the game does something odd after a change,
put the backup back and please report it.

<a id="garage-edit"></a>
### Garage and gifts

Launcher > **Mods** > **Save backups** > **Garage and gifts...** shows the cars in your garage and the
gifts waiting in GT Mode, with the game closed:

- **Add a car:** find it in the list of the game's cars (by its label, such as `beat_f_92`), pick how many,
  and **Add as a gift**. It arrives in GT Mode > **Gifts** as a Special Car Coupon, the way the game gives
  its own prize cars: open it there and the game puts the car in your garage, in a colour of its choosing.
- **Remove from the garage** takes a car out. Not the car you drive, a car lent online, or the last one.
- **One more** beside a paint item in Gifts gives you another of it (a paint item is used up when you paint
  a car with it). **Remove from Gifts** takes a car coupon or a paint item out.

The whole save is backed up first, every time, and the window names the zip, so **Restore a backup...**
undoes any change. Without the launcher: `save_edit.py garage`, `cars`, `add-car --label <label>`,
`remove-car --id <n>`, `add-paint --gift <n>` and `remove-gift --id <n>`.

Not tried in the game yet: whether the game opens a coupon written this way, and the game after a car was
taken out. A colour of your choice, repainting a car, and paint of a new colour are not worked out. If the
game does something odd after a change, put the backup back and please report it.

<a id="profile-pictures"></a>
### Profile pictures of your own

The game makes profile pictures only from its own driver shots, but any picture can take one's place (a way
Keroppi found). In the game, **GT Mode** > **Basic Information** > **Take Profile Picture**, and pick any of
the nine. Then launcher > **Mods** > **Save backups** > **Profile pictures...** lists your profile pictures:
choose one, **Use a picture of mine...**, and pick a picture file. Its middle square is scaled to the game's
size and saved over the game's two files (`photoNNNN.jpg` and the thumbnail `photoNNNN_t.jpg` in
`GT5\hdd0\game\<game ID>\USRDIR\photo`). Leave GT Mode and go back in to see it. The game's files are kept in
`GT5\photo-backup`, and **Put the game's back** puts them back. The game can stay open while you do this.

<a id="rpcs3-patches"></a>
### RPCS3 patches

Launcher > **Mods** > **Add patches from RPCS3...** > **Get RPCS3's GT5 patches**. Only then does it
download the patch list RPCS3 itself uses (from rpcs3.net, the address RPCS3's own patch manager asks),
and it shows the patches made for your exact copy of the game (release and update). The ones that can work in this port can be ticked; the rest are greyed with the reason (a
patch that adds code of its own can't be brought over to code that was converted ahead of time). Tick the
ones you want, pick their settings (Aspect Ratio's screen shape, for one) and press **Apply**.

A patch that changes data takes effect the next time you start the game. One that changes the game's
code is built into it: the launcher offers **Build the game again** (about 10 minutes). The patches are
their authors' work, named with each; they stay on your PC. [MODDING.md](MODDING.md#3-game-code-mods-gt5mods)
has the details.

<a id="course-maker-tracks"></a>
### Course Maker tracks

Launcher > **Mods** > **Tracks...** lists the tracks you made in the game's Course Maker
(`GT5\hdd0\game\<title ID>\USRDIR\course`), with their pictures, length, corners and whether the game's own
track list has them. **Export...** saves one as a `.zip` to share. **Import (test)...** adds a track from such
a `.zip` as your next free track and puts it in the game's track list (`db\system.db`; a copy of it is kept
first as `system.db.backup-<date>-<time>`); anything else is refused, and your own tracks are never written
over. Close the game first. The window uses `GT5\scripts\course_tracks.py` (it can also be run by hand; its
first lines say how). Import is a test feature: it hasn't been tried in the game yet.

Real circuits from other Gran Turismo games (Silverstone, Mount Panorama, Red Bull Ring, Barcelona and
more) can be built on a track you made: **GT5 Course Maker > File > New from a real circuit...**, or
`course_tracks.py circuit <id> <slot>`. Their shapes come from OpenStreetMap (map data © OpenStreetMap
contributors, ODbL); [coursemaker/README.md](coursemaker/README.md#real-circuits) has the list and how they
are made.

<a id="dlc"></a>

### DLC

DLC you bought works with update 2.17: the car packs, the Course Pack, Speed Test, Twin Ring Motegi and the
gift cars.

1. **Vouchers:** pick the DLC `.pkg` files in launcher > **Help** > **Install a game update or DLC (.pkg)**,
   or copy `dev_hdd0\game\<title ID>\USRDIR\vou` from your PS3 to `GT5\hdd0\game\<title ID>\USRDIR\vou`.
2. **Licence keys:** each voucher needs the 16-byte key of your licence, saved as
   `GT5\hdd0\home\00000001\exdata\<content ID>.rifkey` (the content ID is the `.rap` file's name). This
   repository holds no keys and doesn't make them.
3. Start the game. Gift cars arrive at the first start; the packs are under **Downloadable Content** on
   the main menu. The port tells the game it's signed in to PSN when it finds vouchers (nothing connects).

<a id="setup"></a>

## Setup

`setup.ps1` does almost everything and can be run as often as you like: it checks your files, says what's
missing, and builds once everything is there.

1. Get the port (Git needed for updates; the ZIP can't update):

   ```
   git clone https://github.com/MormonFTP-hub/gt5-recomp
   cd gt5-recomp
   powershell -ExecutionPolicy Bypass -File setup.ps1
   ```

   (Or double-click `setup.bat`.) It fetches and patches ps3recomp, Python and FFmpeg, offers the compiler
   tools if there's no Visual Studio, then lists the game files you still need as `[missing]`.
2. Copy your disc dump's `PS3_GAME` folder to `GT5\vfs`, so that `GT5\vfs\PS3_GAME\USRDIR` exists. Setup
   unlocks the executable itself.
3. Run setup again. It generates the game code (about 10 minutes) and builds `gt5.exe` (20 to 50 minutes the
   first time).
4. Play with the launcher or `GT5\play.bat`. Saves are in `GT5\gamedata`, logs in `GT5\logs`.

If setup stops with an error, post its output in the
[discussions](https://github.com/MormonFTP-hub/gt5-recomp/discussions) or the
[problem form](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=2-problem.yml).

```
gt5-recomp\
  setup.bat, setup.ps1, update.ps1
  ps3recomp\, ffmpeg\, venv\, tools\   fetched or made by setup
  GT5\
    vfs\PS3_GAME\                      YOU ADD: the PS3_GAME folder from your disc
    input\                             EBOOT.elf, unlocked from your disc by setup
    generated\, src\gen\, analysis\    generated from your EBOOT.elf
    build\                             gt5.exe
    gamedata\, hdd0\, logs\            made when you play
```

<a id="switches"></a>

## Switches

`play.bat` sets defaults, then reads `GT5\settings.bat` (what the launcher and F1 menu write), so those
settings win. Put your own `set "NAME=value"` lines in `settings.bat`; updates keep them. Most are also in
the launcher.

| Variable | Effect |
|---|---|
| `PS3_VIDEO_MODE=1080` | The game's 1080p mode (default). `720`: its 720p mode, which draws races at the screen's own shape on an ultrawide (launcher: Display > Game's video mode). |
| `LD_RES_TARGET=2160` | Render resolution in lines (launcher: Resolution): `240`, `360`, `480`, `540`, `720`, `1440`, `2160`, `2880`; unset = 1080. |
| `LD_CONV_FILTER=linear` | The game's last copy of the 3D picture to the screen is read smoothed, as RPCS3 reads it (launcher: Display > **Smooth the final picture (test)**). Off by default: read sharp, which can turn small bright details such as rain drops on the windscreen into hard squares. |
| `LD_A2C=0.5` | Hard edges on fences and tree leaves, as before v0.1.140 (`0`: drawn solid). |
| `PAD_BACKGROUND=1` | Pads keep working when another window has focus. |
| `PAD_TRIGGERS=drive` | Triggers as analog throttle and brake while driving (launcher: Triggers). `PAD_TRACE=2` logs what the game reads. |
| `PAD_STICK_DEADZONE=8` | Round stick dead zone in percent (0-30). Try 12-15 for a drifting stick. Below 0 (to -30): no dead zone, and the stick starts at that much as soon as it moves, for a wheel seen as a pad (like the Xbox 360 Wireless Speed Wheel) that turns a long way before the car does. For the Xbox 360 Wireless Speed Wheel a player found `-15` right (`-14` works too). |
| `PAD_STICK_RANGE=100` | How much of a stick's travel reaches full, in percent (30-100). At `50`, half the travel steers to full lock (and the rest stays at full). For a wheel seen as a pad, or a stick you'd rather barely move. Works with any `PAD_STICK_DEADZONE` except `old`. On the Xbox 360 Wireless Speed Wheel a player uses `75`. |
| `PAD_MENU_ALL_PADS=0` | The F1 menu reads only the first controller. |
| `PAD_RUMBLE_GUARD=0` | Don't stop rumble while the F1 menu is open or the game pauses. `PAD_DS_RUMBLE=0`: no rumble on DualSense / DualShock 4. |
| `PAD_CURSOR_CLIP=1` | Keep the mouse in the window while a controller is used. |
| `PS3_KEYS=...` | Your own keys, see [Your own keys](#keyboard-keys). |
| `PS3_KEYS_ARROWS=split` | Left/Right push the left stick (full lock at once) instead of the d-pad. `both`: always both. |
| `PS3_KEYS_WITH_PAD=0` | Keyboard off while a pad is connected. |
| `PS3_ESC_CONFIRM=0` | Esc quits without asking. |
| `PS3_WHEEL=off` | Don't look for a wheel. Other wheel settings: [wheels](#wheels). |
| `PS3_MOUSE_STEER=1` | [Mouse steering](#mouse-steering). |
| `PS3_PAD_STEER=1` | [Stick steering without delay](#stick-steering). `PS3_PAD_STEER_LOCK=70`: the wheel turns 70 % as far with the stick all the way over. |
| `PS3_COCKPIT_*`, `PS3_OUTSIDE_FOV`, `PS3_CHASE_DIST`, `PS3_CHASE_HEIGHT`, `GT5_ORBIT_CAM` | Camera settings, see [Cockpit view](#cockpit-view). |
| `PS3_ASPECT`, `PS3_WINDOW_SIZE` | Screen shape and window size, see the [FAQ](#faq). |
| `PS3_MONITOR=2` | The monitor the game opens on (`DISPLAY2`, as the launcher's Display > Monitor list numbers them); empty = the one the mouse is on. |
| `PS3_USER_NAME=Jess` | Player name instead of "User". |
| `GT5_LAN=1`, `GT5_LAN_IP`, `GT5_LAN_PEERS`, `GT5_LAN_ID`, `GT5_LAN_PASSWORD` | [LAN play](#lan-play): on, this PC's address, other PCs' addresses, your name in the room, the shared password. |
| `PS3_MUTE=1` | No sound. |
| `PS3_AUDIO_CHANNELS=6`, `8` | [5.1 or 7.1 sound](#surround) (launcher > Game > Speakers). `AUDIO_SWAP_SIDE_BACK=1` swaps 7.1's side and back pairs. |
| `AUDIO_LEAD_ADAPT=1`, `AUDIO_CONCEAL=1`, `AUDIO_CHAIN_PRIO=2` | Fewer [sound gaps on a busy processor](#sound-gaps). |
| `PS3_CAR_DETAIL=50` | Cars switch to their simpler models at half the game's distance: less work for the processor in races with many cars. `200` = at twice the distance (more detail); 10-400. Also in the F1 menu, Performance page. |
| `PS3_WORLD_DETAIL=50` | The same for the track's own objects (launcher > Detail > Track detail); 10-400. |
| `PS3_SHADOW_DIST=50`, `PS3_SHADOW_CASCADES=1`, `PS3_LIGHT_SHADOWS=0` | On a track: the sun shadow's reach in percent (10-100), at most this many shadow layers (`0` = no sun shadows: the shadow drawing is left out), at most this many lamps casting shadows (launcher > Detail). |
| `PS3_WORLD_ROUGHEST=1` | On a track every model, the cars too, in its simplest form (launcher > Detail > Simplest models). |
| `PS3_RACE_CARS=8` | At most this many cars in a race where the game makes up the opponents (2-16), from the next race; licence tests, missions and other events that name their own cars keep them; not in LAN play (launcher > Detail > Cars in a race). Outside career events on Europe 1.00 and 2.11 only. |
| `PS3_NO_MIRROR=1` | No rear-view mirrors in the cockpit view (Europe 1.00 and 2.11) or the bumper view. The log says `[mirror] the car's rear-view mirrors are left out` and `[mirror] the bumper view's mirror is left out` once each acts. |
| `PS3_NO_CROWD=1`, `PS3_NO_WINDOW_FX=1` | No spectators: the game's own crowd drawing is left out (at Daytona, the waving flags on the stands); the people in the stands are part of the track's model and stay. No rain drops and dirt on the car windows in the cockpit view. |
| `PS3_SHADOW_RATE=4`, `PS3_ENVMAP_RATE=4` | The sun's shadows / the reflections in the cars' paint redrawn at most 60/N times a second (2-8); between redraws the last shadow picture stays, so in a race the shadows of moving cars jump at each redraw and can look like they flicker; for racing leave the shadows at every frame. Reflections: Europe 1.00 and 2.11. |
| `PS3_NO_INTERIOR=1` | Cars enter a race without their cockpit interior (the game's own lighter setting; Europe 1.00 and 2.11, experimental). The log says `[race-cars] car interiors: left out as the cars enter the race` once it is. |
| `GT5_ONEMAKE_FIX=0` | Turns off the One Make fix (on by default). The *One Make Race* box, ticked in an Arcade Single Race, is saved and also handed to Time Trial and Drift Trial, which have no other cars to choose, so they never started. With the fix they start as if the box were unticked; a Single Race keeps its One Make Race. The log says `[one-make]` the first time. Europe 1.00 and 2.11, and North America 2.11 where its code is the same. |
| `GT5_ARRAY_GUARD=0` | Turns off the guard against impossible script list sizes (on by default). With it, a game script that asks for a list of -1 entries gets an empty list instead of closing the game. The log says `[array-guard]` when it acts. Europe 1.00 and 2.11. |
| `PS3_DRAW_DIST=50` | On a track that sets its own far distance: only this percentage of it is drawn (10-100). Experimental; no launcher row. The log's `[carlod] draw distance` line says whether the track has one. |
| `PS3_DETAIL_DIST=200` | For fast PCs: cars and the track keep their detailed models twice as far away (`150`, `200`, `300`; up to 400). Multiplies Car detail and Track detail; the result stays within 10-400 %. Launcher > Detail and F1 > Performance: **Detail distance**. |
| `LD_HDR=1` | HDR output on a screen with Windows HDR switched on, DirectX 12, from the next start (F1 > Display > **HDR**). `LD_HDR_PAPER=200`: how bright white is, in nits (80-500). `LD_HDR_PEAK=1000`: the brightest highlights, in nits (empty: what the screen reports). Only the 3D picture's brightest parts are widened; the HUD and menus stay at the white level (`LD_HDR_HUD=0` widens them too; `LD_HDR_KNEE=60`: widening starts at this percent of white, 30-90). Screenshots and videos stay SDR. Frame generation is not used while HDR is on. The log's `[hdr]` lines say what happened. |
| `LD_AA_VIEW=1` | Test view for the anti-aliasing modes that use motion vectors (DLSS, DLAA, FSR): `1` the motion vectors as colours, `2` the depth (near white, far black, sky purple), `3` where each vector comes from (green: the object's own, blue: the camera, purple: sky). Shown in place of the 3D picture, HUD on top; F8 saves it. Changes at once. |
| `LD_HUD_SCALE=80`, `LD_HUD_SIDES=edges` | Test switches: the race HUD at 50-150 % of its size, each part kept at its corner or edge; on a screen wider than 16:9, `edges` moves the left and right parts out to the screen's edges. `LD_HUD_PROBE=1` writes what the HUD's draws are to the log (`[hud-probe]`). DirectX 12. |
| `GT5_DETAIL=light` | The step picked in the launcher's Detail list (`lighter`, `light`, `vlight`, `1999`, or `custom` after a change by hand). The launcher and the F1 menu write the step's settings next to it; on its own in `settings.bat` it changes nothing. |
| `LD_TEX_DETAIL=half`, `LD_TEX_FILTER=sharp` | Textures of cars and tracks read one (`half`), two (`quarter`) or three (`eighth`) sizes down, and unsmoothed. From the next start. |
| `PS3_CAR_NO_SHADOW=1`, `PS3_CAR_NO_REFLECT=1` | For slow processors: the cars are left out of the shadow pass (they cast no shadow) and out of the reflection pass (other cars don't show in a car's paint and glass). Also in the F1 menu, Performance page. |
| `PS3_CAR_SHADOW_NEAR=<n>`, `PS3_CAR_SHADOW_DIST=<m>` | For slow processors: only your car (the one nearest the camera) and the n nearest others cast shadows (`0` = only yours), and no car further than m metres does. Unset: every car. Changes at once (F1 menu: **Car shadows**, **Car shadow distance**). |
| `PS3_CAR_SHADOW_ROUGH=1` | For slow processors: the cars' shadows are drawn from their simplest models (F1 menu and launcher: **Simplest cars in shadows**). The shadow's outline is a little coarser; the cars themselves are unchanged. Off by default. |
| `PS3_SHADOW_FAR_RATE=2` | For slow processors: the nearest shadow layer is redrawn every time, each farther layer only every 2nd (`3`, `4`: 3rd, 4th) time and kept in between (**Far shadows redrawn**). Far shadows of moving cars can trail a little. Off by default. |
| `GT5_AUTO_DETAIL=1` | Automatic detail: while you drive, lowers the least noticeable detail when the PC can't keep up and gives it back when it can. Your settings and the frame rate mode are not changed. Off by default. |
| `GT5_SPEED=30` | Frame rate 30: the game draws 30 pictures a second and runs at real speed (its own half rate; changes at once). Launcher: Display > Frame rate; F1: Performance. Needs the half-rate mod (`GT5\mods\half-rate`, there by default); without it, or on a release where its place isn't found, there is no 30. With frame generation on (`LD_FRAMEGEN=1`) the screen shows 60 again, on DirectX 12 and Vulkan (`LD_FRAMEGEN_FILL=0`: no frames made for it). The log says `[frame-rate] 30 fps: the game waits two refreshes a frame (half rate)`. |
| `LD_CPOOL_QUIET=0`, `LD_VERTEX_THREADS=6` | The old behaviour of two things that now follow the CPU: shader compiles at normal priority during a race, and six vertex helper threads on any CPU. |
| `GT5_LOOK_PIXELS=240` | [Old-console picture](#colour-look): big square pixels and fewer colours; `480`, `360`, `240` or `144` lines. Only a look. DirectX 12. |
| `LD_WATCH=1` (or **F9**) | Watch mode for B-Spec and replays: draws every other frame, nothing while minimized, lower priority. Turns on after 10 s without input. |
| `LD_SHADERS=wait` | Asynchronous shader loading off. |
| `LD_ASYNC_SHADERS=0` | Build new shaders one at a time on the graphics thread. |
| `LD_FG_ALWAYS=0` | Frame generation only on 3D scenes (by default on every screen). |
| `RSX_SHADER_CACHE_DIR=<dir>` | Shader cache folder (default `scratch\rsx_shader_cache_v2`). |
| `PS3_TEX_DUMP=1` | Dump every texture to `GT5\textures\dump` for texture packs (DirectX 12 and Vulkan on Windows). See [MODDING.md](MODDING.md#2-textures-and-hd-texture-packs). |
| `PS3_TEX_REPLACE=0` | Ignore `GT5\textures\replace` (HD texture packs). |
| `GT5_MOD_<NAME>=1` | Turn on a game-code mod from `GT5\mods` ([MODDING.md](MODDING.md)). |
| `GT5_SHOT_KEY=<key>` | The screenshot key instead of F8 (`none`: no key). [More](#screenshots). |
| `GT5_SHOT_DIR=<folder>` | Where screenshots go instead of the `screenshots` folder beside the game. |
| `GT5_DISCORD_APP=<id>` | Shows the game on your Discord profile, with the Application ID of a Discord application of your own. [More](#discord). |
| `GT5_MODS_DUMP=1` | For mod makers: write every file the game loads whole to `GT5\mods_dump`, unpacked, to start a `files` mod from, and list in `GT5\mods_dump\paths.txt` every file of the game it opens ([MODDING.md](MODDING.md#3-game-code-mods-gt5mods)). `paths` writes only the list. |
| `GT5_MODS_LOG=1` | List each mod file in `play.err` as the game takes it. `2` also lists every path the game looks up. |
| `GT5_MODS_STREAM=1` | A mod's `files` folder also reaches the files the game streams or reads in pieces (models, textures, sounds, scripts), not only the ones it loads whole; still experimental, tried with scripts and a menu pack only ([MODDING.md](MODDING.md#3-game-code-mods-gt5mods)). |
| `GT5_MODS_FETCH=<path>;<path>` | With `GT5_MODS_DUMP=1`: have the game load these files once at the start, so the dump has them. For files it does not load whole. |
| `GT5_EVENTS_LOG=1` | A line in `play.err` for each event file a mod's `"events"` part changed. |
| `PS3_THREAD_STATS=0` | No `[threads]` line in `play.err` (by default every 5 s: how busy each kind of thread is; a number sets the period). |
| `GCM_DRAIN_STAT=1` | Timing lines every 5 s in `play.err`. |
| `PS3_HANG_S=8` | Seconds without a new picture before a `[HANG]` report (`0` = none). |
| `PS3_FREEZE_REPORT=0`, `PS3_FREEZE_S=12` | No problem report files (`GT5\logs\freeze_*.txt`, `crash_*.txt`); or the seconds without any progress before one is written (3 or more; a load that still reads files or builds shaders gets three times as long). `PS3_FREEZE_SYMBOLS=0` leaves the function names out. |
| `PS3_SLOW_FPS=6` / `PS3_SLOW_S=6` | A `[SLOW]` report below that frame rate for that long (`PS3_SLOW_FPS=0` = none). |
| `PS3_VBLANK_THREAD=0` | Frame timing from the drawing loop instead of its own thread. |
| `GT5_TICK_PRIO=0` | Don't put the race's own thread first when the race falls behind real time on a small CPU (`1` = always first). `GT5_TICK_LOG=1` logs the race clock's speed in `play.err`. |
| `SPURS_SLOT_WAKE=0` | Wake every SPU worker for each job. |
| `GT5_NATIVE_MIXER=0`, `GT5_NATIVE_SND=0`, `GT5_NATIVE_GEO=0` | Use the translated PS3 code instead of native PC code for the sound mixer, reverb/EQ or geometry jobs. `=2` runs both and logs differences. |
| `LD_VX_RUN=0`, `LD_REC_BATCH=0`, `LD_REC_WAKE=0` | Turn off three drawing speed-ups (same result, slower). |
| `LD_VX_ASYNC=1`, `LD_VC_RANGE=1` | Two extra drawing speed-ups, off by default. |

Most speed-ups in the patch can be switched off one by one to rule them out; each is described next to its
`getenv` in the patch.

<a id="repo-contents"></a>

## What this repository contains

Only code and scripts written for the port:

- `GT5/patches/ps3recomp.patch`: the changes to ps3recomp (runtime, graphics, SPU, audio, input).
- `GT5/CMakeLists.txt`, `GT5/play.bat`, `GT5/src/`, `GT5/config/`, `launcher/`: the GT5 build and launcher.
- `GT5/scripts/`: the lift, build, test and analysis tools.

It does **not** contain, and must never be given: any part of the game (executables, disc or installed
files, music, textures, models, shaders, save data); code generated from the game (`generated/`, `spu/`,
`src/gen/`); PS3 firmware, system modules or decryption keys. It doesn't link to or explain how to get
any of those.

**Never share what you build.** `gt5.exe` and the generated code contain code recompiled from the game.
Use this only with a game you own. Questions about downloaded copies won't be answered.

**Gran Turismo** is a trademark of Sony Interactive Entertainment. This project is not affiliated with,
endorsed by or connected to Sony Interactive Entertainment or Polyphony Digital.

<a id="modding"></a>

## Modding

Forks are welcome (MIT license). If you make something good, open a pull request or
[show it here](https://github.com/MormonFTP-hub/gt5-recomp/issues/new?template=4-my-fork-or-mod.yml).
[MODDING.md](MODDING.md) covers texture dumps and HD texture packs, game-code and data mods in `GT5\mods`,
car-stats mods, RPCS3 patches, and the graphics, controller and sound code. [CONTRIBUTING.md](CONTRIBUTING.md) has the rules.

<a id="credits"></a>

## Credits

- [ps3recomp](https://github.com/sp00nznet/ps3recomp) and [GT5P](https://github.com/sp00nznet/GT5P) by Ned
  Heller (sp00nznet), MIT licensed; licences in `licenses/`.
- ps3recomp's live D3D12 renderer began as caner (canersaka)'s work for Yakuza: Dead Souls.
- [Project Tourline 5](https://github.com/mathewdouglas/Project-Tourline-5) by Mathew Douglas, another GT5
  port built on ps3recomp, MIT licensed (licence and authors in `licenses/`). From it: freeing the runtime's
  lock slots in long sessions (adapted from its fix), the job system's state in the `[HANG]` report (after
  its stall dump), full hashing of textures the game keeps (after its finding), and the size of the help
  bars' button pictures used by Button symbols. Each place says so in its source.
- [SMAA](https://github.com/iryoku/smaa) by Jorge Jimenez, Jose I. Echevarria, Belen Masia, Fernando Navarro
  and Diego Gutierrez, MIT licensed, unmodified in `GT5/third_party/smaa`.
- [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut, MIT licensed, unmodified in
  `GT5/third_party/imgui`: the in-game menu.
- RPCS3, envytools and Mesa's nv30 driver were consulted as references for hardware behaviour.

<a id="license"></a>

## License

MIT (`LICENSE`). The patch modifies ps3recomp, also MIT licensed. FFmpeg is not included; setup downloads an
LGPL build.
