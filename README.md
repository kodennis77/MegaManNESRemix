# Mega Man NES Remix

**The classic Mega Man games in one.** Pick a Robot Master from any of the six NES games, or from Mega Man 9 and 10, take his weapon,
and use it everywhere else.

<p align="center"><img src="docs/images/title.png" width="384" alt="The Mega Man NES Remix title screen"></p>

This is a free fan project that runs as its own program on your computer. It contains no games: you need your own copies.

## What's in it

- **Mega Man 1 to 6, 9 and 10, all together.** Every Robot Master stage and every castle, including the Doc Robots, Dr. Cossack and
  Dark Man, with their own enemies, bosses, music and sounds. The special stages and harder versions once sold as downloads for 9 and
  10 are in too.
- **One big set of weapons.** Every weapon you win works in every game. Every Robot Master has weaknesses from all over the series, so
  there is always something new to try.
- **Its own story.** Eight robots at a time never worked, so this time Dr. Wily switches them all on at once.
- **Proto Man and Bass.** Play the whole game as either of them, once you have bought them in the shop. Bass can also buy a double jump there.
- **The shop.** The screws you collect buy tanks, helpers and upgrades, as in Mega Man 9.
- **Boss rematch room.** Beat every Robot Master and a hall of unmarked capsules opens. You won't know who is waiting in each one.
- **Endless modes.** Finish a game to unlock its Endless run: random stretches of its stages, a boss after every five, and one life.
  Play every Endless to unlock **Super Endless**, which mixes all the games.
- **Wily's Megalopolis.** Finish every game to open it: all 49 castle stages in one run, in a different order every time. On Normal a
  game over lets you retry the stage, on Hard it ends the run, and on Expert you have one life.
- **Two players**, on one screen, in split screen or online, in every game's stages. Online you both play on the host's save.
- **Modern comforts.** Widescreen, less slowdown and flicker, quick weapon switching, rewind, save states, CRT filters, three save
  slots and a page of statistics about how you play.

## Pictures

<table>
  <tr>
    <td align="center"><img src="docs/images/select-mm3.png" width="384" alt="Stage select in Mega Man 3's style"><br>Each game keeps its own stage select</td>
    <td align="center"><img src="docs/images/stage-crystal-man.png" width="384" alt="Crystal Man's stage"><br>Crystal Man's stage, from Mega Man 5</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/images/stage-gemini-man.png" width="384" alt="Gemini Man's stage"><br>Gemini Man's stage, from Mega Man 3</td>
    <td align="center"><img src="docs/images/player-select.png" width="384" alt="Choosing Proto Man on the player select screen"><br>Choosing Proto Man, on Mega Man 10's screen</td>
  </tr>
</table>

## What you need

- A computer with **Linux**, a **Mac with Apple silicon** (macOS 27.3 or newer), or **Windows** (64-bit). The Windows version is new and has
  only been tested with Wine on Linux, not on a real Windows computer.
- Your own copies of **all six NES games**, USA versions, as `.nes` files. The game won't start if one is missing. For
  Mega Man 4, both USA versions work.
- Optional: your own copy of the SNES game **Mega Man 7** (USA), as a `.sfc` or `.smc` file. It adds the page of Mega Man 7 to the stage
  select; so far Cloud Man's stage is there.
- Optional: your own copies of the USA WiiWare versions of **Mega Man 9 and Mega Man 10**, with all of their downloadable extras (DLC),
  **each unpacked into a folder**. The game can't read `.wad` files. Without these two games their stages are missing. See
  [Mega Man 9 and 10](#mega-man-9-and-10) below.

Please don't ask for game files here. None are included, and none can be shared.

## Getting started

Download the version for your computer from the [releases page](https://github.com/visions85/MegaManNESRemix/releases).

- **Linux and Windows:** unpack it and start `play.sh` (Linux) or `Play.bat` (Windows). Linux also needs the SDL2, FreeType and HarfBuzz
  libraries, which most systems have.
- **Mac:** open the disk image and drag the game to Applications. The app is not signed with an Apple developer account, so macOS stops it
  the first time: allow it in System Settings, under Privacy & Security.

**Show it your games.** The window that opens lists them all. Click **Browse** beside each one: pick the `.nes` file for Mega Man 1 to 6,
the `.sfc` file for Mega Man 7, and the folder with your unpacked files for Mega Man 9 and 10. The game checks each pick and remembers it. On Linux and Windows you can also
put them in the folders `roms`, `mm9` and `mm10` next to the game, and it finds them by itself. The `.nes` files can have any name.

### Mega Man 9 and 10

The game can't read `.wad` files, so unpack them first. A free tool that does it is
[WiiPy](https://github.com/NinjaCheetah/WiiPy/releases) (Windows, Mac and Linux; tried with version 1.5.0). On Windows, take
the `onefile` download. WiiPy has no window: you type its commands in a terminal.

1. Put `wiipy` and your two Mega Man 9 `.wad` files, the game and its extras, in one folder, and open a terminal there.
2. In that folder make a folder `mm9`, and in it the folders `game` and `dlc`. WiiPy doesn't make these itself.
3. Type these commands, with your own files' names in the first two. On Windows write `.\wiipy` instead of `./wiipy`.

```
./wiipy wad unpack "Mega Man 9.wad" game9
./wiipy wad unpack "Mega Man 9 DLC.wad" extras9
./wiipy u8 unpack game9/00000002.app mm9/game/02_0000000d
./wiipy u8 unpack extras9/00000002.app mm9/dlc/02_00000002
./wiipy u8 unpack extras9/00000003.app mm9/dlc/03_00000003
./wiipy u8 unpack extras9/00000004.app mm9/dlc/04_00000004
./wiipy u8 unpack extras9/00000005.app mm9/dlc/05_00000005
```

Do the same for Mega Man 10, with 10 in place of 9. The numbers of the `.app` files and the folders in `game` and `dlc` stay the same.

In the launcher, pick the folder `mm9` for Mega Man 9 and `mm10` for Mega Man 10. Keep the names of the folders and files inside them: the
game looks for them. If something is missing, the launcher says what. The folders `game9` and `extras9` can be deleted afterwards.

## Building it yourself

It takes a few commands.

**1. Install the tools.** You need Git, CMake, Ninja, Python 3.11 or newer, a C and C++ compiler, and the SDL2, FreeType and HarfBuzz
libraries. On Linux, get them from your package manager. On a Mac, install [Homebrew](https://brew.sh) and Apple's command line tools,
then:

```bash
brew install cmake ninja python pkgconf sdl2 freetype harfbuzz
```

**2. Download the project.**

```bash
git clone --recurse-submodules https://github.com/visions85/MegaManNESRemix.git
cd MegaManNESRemix
```

**3. Build it.** Put in the path to your own Mega Man 6 file:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DNESRECOMP_ROM="/path/to/Mega Man 6 (USA).nes"
ninja -C build
```

**4. Play.** Start it, and pick your games in the window that opens:

```bash
build/MegaManNESRemix
```

You can also name your folders when you start it:

```bash
build/MegaManNESRemix --mm-rom-dir "/path/to/your/games" --mm9-dir "/path/to/mm9" --mm10-dir "/path/to/mm10"
```

**On a Mac** you can also turn your build into a normal app in your Applications folder:

```bash
tools/crossover/package_macos.sh build
```

## Controls

A game controller works, and you can change every button in OPTIONS. On the keyboard, the standard keys are:

| Key | What it does |
|---|---|
| Arrow keys | Move |
| Z | Jump |
| X | Shoot (hold to charge) |
| C | Mega Buster, whatever weapon you have out |
| V | Slide |
| A / S | Previous / next weapon |
| F | Use a tank |
| Enter | Start: the weapon menu |
| \\ | Select |
| F7 / F8 | Save states / rewind |
| F11 | Full screen |
| Esc | Settings menu |

On the stage select, choose a page with Select to change games.

## How finished is it?

It is playable and still being worked on. This is version 0.97. Every Mega Man 9 and 10 stage has now been played from start to finish as
Mega Man, castles and endings included. Two players, Proto Man and Bass have been tested less there, so you may still find rough edges.

## For the curious

- [Notes on how the remix is made](tools/crossover/HANDOFF.md)
- [How this Mega Man 9 differs from the original](tools/crossover/mm9/DIFFERENCES.md)
- [The Endless modes](tools/crossover/NES_ENDLESS.md) and [Super Endless](tools/crossover/SUPER_ENDLESS.md)
- [Wily's Megalopolis](tools/crossover/MEGALOPOLIS.md)
- [Technical notes on the Mega Man 6 base](docs/TECHNICAL.md): co-op, widescreen and online play

## Thanks

- **Matthew Stanley (mstan)** for [MegaMan6NESRecomp](https://github.com/mstan/MegaMan6NESRecomp), which this project grew from, and
  [NESRecomp](https://github.com/mstan/nesrecomp), the engine that runs it.
- **[RetroPortingToolKit](https://github.com/RetroPortingToolKit)** for the launcher and the online play library.
- **Mister Man** for the Proto Man sprites, from [The Spriters Resource](https://www.spriters-resource.com/wii/mm9/asset/68438/).
- The people who took the original games apart and wrote down how they work: [plasticsmoke](https://github.com/plasticsmoke),
  [lsmmega](https://github.com/lsmmega), [refreshing-lemonade](https://github.com/refreshing-lemonade) and
  [arceuss](https://github.com/arceuss).
- **Capcom** and everyone who made these games.

## License

The code is free for noncommercial use under the [PolyForm Noncommercial License](LICENSE), with some
[extra permissions](PERMISSIONS.md).

Mega Man and its characters, art and music belong to Capcom. This project is not made, approved or supported by Capcom.
