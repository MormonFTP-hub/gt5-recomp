# LAN play, online parties and ghost laps

Part of the [GT5 Recomp README](../README.md#contents).

<a id="lan-play"></a>

## LAN play

Two or more PCs on the same network race each other in the game's **LAN Battle**. Every PC needs the game
at update 2.11 with the [Master Mod](GAME-VERSIONS.md#game-mods) (the same Master Mod version on each) and a car in the
garage: without one the game closes when you create a room.

1. Launcher > **LAN play**: tick **Play on a local network**, type your name, and pick **This PC**: the
   network the other PCs are on. The page is greyed until the game is at 2.11 with the Master Mod. A Master Mod
   you copied in by hand isn't recognised: install it once with **Mods** > **GT5 Master Mod** > **Install it**. That
   replaces your copy; your save is backed up first and stays.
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
encrypted. Players have joined each other's parties from different networks; it is still a test version, so say on Discord how it went.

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
