<div align="center">

<img src="./.github/assets/readme/bounce-logo.svg" alt="Bounce Classic logo" width="88" />

# Bounce Classic

**Keep the ball bouncing.**

A ball platformer in C++ in the spirit of the classic phone Bounce: 80 levels in
eight worlds of rings, rubber, water, pumps, thorns and moving spikes.

![C++](https://img.shields.io/badge/C%2B%2B-iGraphics-00599c?logo=cplusplus&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-GLUT%20%2B%20SDL2-5586a4?logo=opengl&logoColor=white)
![Levels](https://img.shields.io/badge/levels-80-555555)
![Version](https://img.shields.io/badge/version-2-ef476f)
![Platforms](https://img.shields.io/badge/Linux%20%7C%20Windows-supported-blue)

<a href="https://desktop-k2o54k0.tail3a969c.ts.net/run?repo=Kairo-2081/Bounce-Classic"><img src="https://img.shields.io/badge/%E2%96%B6%20Play%20it%20live-in%20your%20browser-ef476f?style=for-the-badge" alt="Play it live in your browser" /></a><br>
<sub>Plays the real game in your browser through <a href="https://github.com/Kairo-2081/LiveNiro">LiveNiro</a>, with sound (tap the speaker button) and touch controls on phones.<br>It runs on the author's own PC, so it is online only when that PC is.</sub>

[Screens](#screens) ·
[Worlds](#worlds-and-levels) ·
[How to play](#how-to-play) ·
[Controls](#controls) ·
[Benchmarks](#benchmarks) ·
[Targets](#target-benchmarks) ·
[Build and run](#build-and-run)

<!-- liveniro:start -->
<table>
<tr>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-01-main-menu.gif" alt="1. Main menu, recorded by LiveNiro" width="100%"><br>
<b>1 · Main menu</b>
</td>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-02-levels.gif" alt="2. Levels, recorded by LiveNiro" width="100%"><br>
<b>2 · Levels</b>
</td>
</tr>
<tr>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-03-leaderboard.gif" alt="3. Leaderboard, recorded by LiveNiro" width="100%"><br>
<b>3 · Leaderboard</b>
</td>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-04-help.gif" alt="4. Help, recorded by LiveNiro" width="100%"><br>
<b>4 · Help</b>
</td>
</tr>
<tr>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-05-level-1.gif" alt="5. Level 1, recorded by LiveNiro" width="100%"><br>
<b>5 · Level 1</b>
</td>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-06-level-21.gif" alt="6. Level 21, recorded by LiveNiro" width="100%"><br>
<b>6 · Level 21</b>
</td>
</tr>
<tr>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-07-level-45.gif" alt="7. Level 45, recorded by LiveNiro" width="100%"><br>
<b>7 · Level 45</b>
</td>
<td width="50%" valign="top" align="center">
<img src=".liveniro/demo-08-level-75.gif" alt="8. Level 75, recorded by LiveNiro" width="100%"><br>
<b>8 · Level 75</b>
</td>
</tr>
</table>
<p align="center">
  <a href=".liveniro/demo-tour.mp4"><b>▶ Watch the full walkthrough</b></a> (MP4 · 0:33 · chapters)
  <br><sub>Recorded automatically by <a href="https://github.com/Kairo-2081/LiveNiro">LiveNiro</a> on every push · <a href="https://desktop-k2o54k0.tail3a969c.ts.net/run?repo=Kairo-2081/Bounce-Classic"><b>▶ Run it live</b></a></sub>
</p>
<!-- liveniro:end -->

</div>

Bounce Classic is a ball platformer built on the iGraphics library. You roll and jump a
red ball through a level, pass through every ring to open the exit, and roll into it. Pumps
make the ball big (it floats and jumps higher), deflators shrink it again, rubber launches it,
water lets a small ball sink and a big one float, and thorns and moving spikes pop it.

This is **version 2**. [Version 1](https://github.com/Kairo-2081/Bounce-Classic/releases/tag/v1.0),
the original three-level game, is kept as a release.

## At a glance

| | |
| --- | --- |
| **What it is** | A 2D ball platformer in C++ on iGraphics (OpenGL, GLUT, SDL2) |
| **Levels** | 80, in eight worlds of ten. Levels 1 to 11 follow the layouts of the original phone Bounce |
| **Goal** | Collect every ring to open the exit, then reach it |
| **Balls** | 3 at the start of a game; extra-ball bubbles add more, and checkpoints save your place |
| **Saving** | Progress, the game to continue, the leaderboard and settings in `data/` |
| **Window** | 1280 x 720 |
| **Platforms** | Linux (`runner.sh`) and Windows (`runner.bat`, MinGW) |

## Screens

<table>
<tr>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-menu.jpg" alt="Main menu over the moving world scenery" width="100%" />
<p><b>Main menu.</b> Continue, a new game, the level picker, the leaderboard and help, over scenery that cycles through the worlds.</p>
</td>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-levels.jpg" alt="Level picker with world tabs and ten level cards" width="100%" />
<p><b>Levels.</b> Pick any unlocked level; cards show your best score.</p>
</td>
</tr>
<tr>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-level-1.jpg" alt="Level 1, Sunrise Meadows" width="100%" />
<p><b>Level 1, Sunrise Meadows.</b> The first original level.</p>
</td>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-level-21.jpg" alt="Level 21, Moonlit Forest" width="100%" />
<p><b>Level 21, Moonlit Forest.</b></p>
</td>
</tr>
<tr>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-level-45.jpg" alt="Level 45, Coral Lagoon" width="100%" />
<p><b>Level 45, Coral Lagoon.</b></p>
</td>
<td width="50%" valign="top">
<img src="./.github/assets/readme/v2-help.jpg" alt="Help screen with every item explained" width="100%" />
<p><b>Help.</b> Every item and hazard, with the art the game uses.</p>
</td>
</tr>
</table>

## Worlds and levels

| World | Levels | Scenery | What it leans on |
| --- | --- | --- | --- |
| 1 Sunrise Meadows | 1 to 10 | Morning hills and trees | The original levels |
| 2 Golden Canyon | 11 to 20 | Sunset mesas | Level 11 (the last original), pillars and ramps |
| 3 Moonlit Forest | 21 to 30 | Night pines under the moon | Low ceilings with thorns, the first moving spikes |
| 4 Frost Peaks | 31 to 40 | Snowy mountains | Rubber launches and walls |
| 5 Coral Lagoon | 41 to 50 | Sea, islands and palms | Pools to swim, big-ball floating |
| 6 Neon Skyline | 51 to 60 | City lights at night | Moving spikes and big-ball passages |
| 7 Ember Volcano | 61 to 70 | An erupting volcano | Thorn fields and everything so far |
| 8 Aurora Heights | 71 to 80 | Northern lights | The longest, three-floor levels |

Levels 1 to 11 keep the block, ring and item layouts of the eleven original Bounce levels.
Levels 12 to 80 are built by `tools/make_levels.py` from hand-made sections and get longer and
harder: from one floor to three stacked floors, with more thorns, spikes and big-ball parts.

**Every level is checked to be finishable.** `tools/levelcheck.cpp` runs the game's own
physics and searches every way of holding left, right and jump until it has reached every ring
and the exit. All 80 levels pass.

## How to play

- Roll and jump through every ring. When the last one is collected the exit opens and glows.
- On the ground the ball gets up to a steady rolling speed quickly, then only speeds up slowly
  while you hold the direction, so it stays easy to steer; long jumps want a run-up.
- **Checkpoint** crystals turn green when you touch them; after a pop you come back there.
- **Extra ball** bubbles give one more try. You start a game with 3 balls.
- A **pump** makes the ball big: a big ball jumps much higher and floats up in water, but it
  can't squeeze through one-tile gaps. A **deflator** makes it small again.
- **Rubber** blocks bounce you far higher than a normal jump.
- In **water** a small ball sinks slowly (hold jump to swim up) and can jump off the surface.
- **Thorns** and **moving spikes** pop the ball.
- **High jump** and **Float** power-ups last twelve seconds.
- Points: 500 per ring and checkpoint, 1,000 per extra ball, 250 per power-up and 5,000 for each
  level cleared. Your score carries from level to level.

## Controls

| Input | Action |
| --- | --- |
| Left / Right arrow, or A / D | Roll |
| Up arrow, W or Space | Jump; hold it to keep hopping, or to swim up in water |
| P or Esc | Pause (Resume, Restart level, Main menu) |
| R | Restart the level |
| M | Music and sound on or off (also the speaker buttons) |
| Home | Back to the main menu (your game stays saved to continue) |
| End | Quit |
| C | Back from the leaderboard, help and other screens |
| Left / Right on the level screen | Change world |

**On a phone or tablet** (or with only a mouse), tap the screen during a level and three
buttons appear. The first time, a short card explains them; the menu's **Phone controls**
button shows the same guide anytime.

| Touch | Action |
| --- | --- |
| ▶ Forward | Keep rolling right; tap again to stop |
| ◀ Back | Keep rolling left; tap again to stop |
| ▲ Jump, or a tap anywhere else | Jump |

The buttons hide again as soon as you use the keyboard. The name screen has its own on-screen
keyboard.

**Playing live on a phone** (the **▶ Play it live** button): the game is drawn at half size for
phones, so each frame is a quarter of the pixels to send over mobile data. To pick the size
yourself, set `IGRAPHICS_SCALE` (for example `0.75`); `1` is full size.

## Background music

To play your own song in the background, put it in the `music/` folder (mp3, ogg, wav or flac).
It loops from the main menu onwards, the menu shows its name, and M or the speaker button turns
it off. With several songs there, the first by file name is used; with none, the game plays its
built-in tune.

Everything in `music/` except its `README.txt` is git-ignored, so songs you add stay on your
computer and are never pushed.

## Saving and the leaderboard

Everything the game remembers is in the `data/` folder, which it creates on first run (and which
git ignores):

| File | What it holds |
| --- | --- |
| `data/progress.txt` | The highest level unlocked and your best score on each level |
| `data/save.txt` | The game to continue: level, balls left and score when that level began |
| `data/leaderboard.txt` | The ten best games: score, level reached and name |
| `data/settings.txt` | Sound on or off |

- A game is saved each time a level starts, so **Continue** on the menu picks it up after you
  leave with Home or close the window.
- When a game ends (out of balls, or after level 80) and its score makes the top ten, you type a
  name for the leaderboard. Names can have spaces.
- **My scores** lists the games played since the window opened, newest first.
- Version 1's files (`leaderboard.txt`, `saved.txt` and `saves/names.txt`) are left as they
  were. Version 2 never reads or writes them, so it starts with an empty leaderboard.

## Benchmarks

How fast the game draws, measured with the script in this repository. The frame cap is 60 fps by
default (`IGRAPHICS_FPS`); with the cap off, the number shows how much headroom there is.

| Level | No cap | Default cap (60) |
| --- | --- | --- |
| 1 · Sunrise Meadows | **99.9 fps** median, 98.0 lowest | 62.0 median, 61.8 lowest |
| 75 | **108.5 fps** median, 102.0 lowest | 62.1 median, 61.1 lowest |

Measured on 2 December 2026 on a 2-thread Intel Xeon at 2.3 GHz with **no GPU**: Mesa's
software renderer at 1280×720 on a virtual screen. Each number is the median of nine 2-second
samples from 20 seconds of play. Any real graphics card is faster than this.

### Run it yourself

```bash
./scripts/bench.sh                      # levels 1 and 75, cap off and on, 20 s each
LEVELS="1 21 45 75" ./scripts/bench.sh  # other levels
SECONDS_PER_RUN=30 ./scripts/bench.sh   # longer runs
```

It builds the game if needed and uses a virtual screen (Xvfb) when there is no display. For a
single run, start any level with the benchmark switch:

```bash
BOUNCE_LEVEL=45 IGRAPHICS_FPS=0 BOUNCE_BENCH=20 ./bin/opengl
```

`BOUNCE_BENCH=<seconds>` prints the frame rate every 2 seconds on stderr, then the median and
lowest, and quits. It does nothing unless set.

## Target benchmarks

Where the numbers should go next, and how. Every row is measured with the same tools as
[Benchmarks](#benchmarks), on the same kind of machine (2-thread Xeon, no GPU), so progress is comparable.

| Metric | Now | Target | How to get there |
| --- | --- | --- | --- |
| Frame rate, level 1, no cap | 99.9 fps | **150 fps** | Each tile is drawn with its own `iShowLoadedImage` call, which binds its texture and draws one quad, and each tile's shadow is a separate rectangle (`game/art.h`). Draw all tiles that share a texture in one `glBindTexture` + `glBegin(GL_QUADS)` batch, and the shadows in one batch. Skip the full-screen sky blit where the far parallax layer already covers it. On a software renderer, every full-screen layer costs a lot of fill time. |
| Frame rate, phone view (half size), no cap | 203 fps | **300 fps** | The same batching. Measure with `IGRAPHICS_SCALE=0.5 BOUNCE_LEVEL=1 IGRAPHICS_FPS=0 BOUNCE_BENCH=20 ./bin/opengl`. |
| Time from start to the menu | 1.3 s, 1.1 s of it loading all 8 worlds' pictures | **under 0.5 s** | `art_load` loads every world up front. Load the menu art and world 1 at start, and each other world (`art_load_world`) the first time a level in it opens, or in the background while the menu is showing. |
| Lowest 2-second sample, every level | 98 fps on level 1 | **never under 90 fps on any of the 80 levels** | Run `LEVELS="$(seq -s ' ' 1 80)" ./scripts/bench.sh` once to find the slowest level, then profile that level first. |

`scripts/bench.sh` prints all of these except the start-up time. Adding a start-up line to
`BOUNCE_BENCH` output is the first step for that row.

## Build and run

Run all commands from the repository root. The game loads its levels, images, fonts and sounds by
relative path (`assets/...`).

### Linux

Install the SDL2, SDL2_mixer, FreeGLUT, FreeType and OpenGL development packages. On Debian or
Ubuntu that is roughly:

```bash
sudo apt install build-essential libsdl2-dev libsdl2-mixer-dev freeglut3-dev libfreetype-dev libglu1-mesa-dev
```

Then build and run:

```bash
chmod +x build.sh runner.sh
./runner.sh          # builds iMain.cpp into bin/opengl and starts it
./build.sh           # build only
```

To start straight in a level while testing, set `BOUNCE_LEVEL`, for example
`BOUNCE_LEVEL=45 ./bin/opengl`.

### Windows

`build.bat` and `runner.bat` call a MinGW compiler from a folder named `MINGW` next to them.
That folder is git-ignored, so it is not in this repository: add a MinGW toolchain there first.
The SDL2, FreeGLUT and FreeType DLLs the game needs are already in `bin/`.

### The tools

```bash
python3 tools/make_art.py                    # redraws every picture in assets/images/v2
g++ -O2 -o /tmp/levelcheck tools/levelcheck.cpp
/tmp/levelcheck assets/levels/*.txt          # proves each level can be finished
python3 tools/make_levels.py 12 80           # rebuilds levels 12..80 (needs /tmp/levelcheck)
```

`make_art.py` needs Python 3 with Pillow and numpy.

## Project layout

```text
.
├── iMain.cpp             The game: screens, game flow, input
├── game/
│   ├── level.h           Reads a level file
│   ├── physics.h         How the ball moves, bounces, floats and pops (shared with the checker)
│   ├── art.h             Draws a level: scenery, tiles, water, items, the ball
│   └── data.h            Progress, the saved game, the leaderboard and settings in data/
├── ui.h                  Menus, panels, buttons and the in-game bar
├── assets/
│   ├── levels/           level01.txt .. level80.txt (the format is described in game/level.h)
│   ├── images/v2/        Version 2's pictures, made by tools/make_art.py
│   └── fonts/, sounds/, images/ui/   Fonts, sounds and the logo
├── tools/                make_art.py, make_levels.py, levelcheck.cpp
├── scripts/bench.sh      Frame-rate benchmark (see Benchmarks)
├── iGraphics.h, iSound.h, iFont.h   iGraphics library headers
├── build.sh, runner.sh   Linux build and run scripts
├── build.bat, runner.bat, release.bat   Windows scripts
├── leaderboard.txt, saved.txt, saves/   Version 1's data, kept but unused
└── OpenGL/, include/, lib/, libexec/, mingw32/, share/, var/, bin/   Bundled iGraphics template and toolchain files
```

## Credits

- Levels 1 to 11 recreate the layouts of the eleven levels of the original Bounce for Nokia
  phones. All of the art in version 2 is new, drawn by `tools/make_art.py`.
- The graphics, input and sound layer is the iGraphics library (v0.6.0 in `iGraphics.h`) by
  Mahir Labib Dihan, see [github.com/mahirlabibdihan](https://github.com/mahirlabibdihan). Check
  the upstream project for the library's terms; this repository has no license file of its own.
