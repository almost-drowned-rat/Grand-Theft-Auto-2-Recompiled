<p align="center">
  <img src="assets/icon_256.png" alt="Grand Theft Auto 2 Recompiled" width="160">
</p>

<h1 align="center">Grand Theft Auto 2 Recompiled</h1>

<p align="center">
  <b>GTA 2 (1999) as a native game for Windows, Linux and Android - rebuilt from its own code on your machine.</b>
</p>

<p align="center">
  <a href="https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled?label=release"></a>
  <a href="https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android/releases/latest"><img alt="Android" src="https://img.shields.io/github/v/release/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android?label=android"></a>
  <img alt="Windows | Linux | Android" src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20Android-informational">
  <img alt="Vulkan 1.1" src="https://img.shields.io/badge/renderer-Vulkan%201.1-red">
  <a href="LICENSES.md"><img alt="MIT" src="https://img.shields.io/badge/licence-MIT-green"></a>
</p>

<p align="center">
  <a href="#highlights">Highlights</a> ·
  <a href="#play-in-three-steps">Play in three steps</a> ·
  <a href="#features-in-detail">Features</a> ·
  <a href="#building-from-source">Building</a> ·
  <a href="https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android">Android</a>
</p>

A native port of *Grand Theft Auto 2* (the PC version) made by **static recompilation**: the game's own x86 code is
translated to C and compiled for your machine, with a Vulkan renderer, SDL3 for input and sound, and no emulator,
no Windows layer and no original DLLs. Windows and Linux here, Android in its
[own repository](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android).

> This project contains **no game data and no game code**. You need GTA 2 yourself: the **2004 Rockstar freeware
> release** (`GTA2.exe`, the installer, about 360 MB) or a GTA 2 you installed from it. The game is translated and
> compiled **on your own PC** from your copy at the first start.

> **AI disclosure:** AI assistance yes (Claude Code by Anthropic).

## Highlights

| | | |
|---|---|---|
| 🔦 | **Enhanced lighting** | - every light of the game per pixel, on by default<br>- headlight pools and brake lights<br>- sirens that light up the street<br>- glowing neon signs and bloom<br>- fire and muzzle flash light<br>- burning cars with smoke, embers and heat haze<br>- shadows of pedestrians<br>- ORIGINAL brings back the 1999 look |
| 🩸 | **Gore** | - blood on or off<br>- bodies that stay<br>- bigger and longer-lasting pools<br>- bloody tyre tracks from every car that drives through a pool<br>- bloody drift marks out of the pool<br>- bloody footprints of whoever walks through it<br>- its own chance for NPC cars and your car, in 5 % steps |
| 💥 | **Explosions** | - a big cloud over some blasts: column, mushroom or plume, or random<br>- dark smoke after the blast<br>- scorch marks on the ground<br>- debris in the car's own paint<br>- the fog pushed away and lit by fire |
| 🗺️ | **Map and minimap** | - a radar drawn from the game's own map files<br>- round, square or wide, size, zoom and place of your choice<br>- a full-screen map on Select: zoom in steps or smoothly, a panel (L1) to show or hide each kind of symbol<br>- the game's own symbols for phones, tokens, weapons, power-ups and kill frenzies<br>- police cars as the HUD's wanted head<br>- navigation arrows on the minimap's rim<br>- the whole district in the pause menu, with a legend<br>- the progress list: score, jobs per gang, missions, kill frenzies, tokens<br>- OPEN MAP straight from play, the HUD out of the way<br>- your own waypoint, set on the map, with an arrow to it<br>- Wang Cars marked in Residential |
| 🎞️ | **Smooth frames** | - 30 (original), 60 or 120 FPS<br>- the frames in between interpolated: cars, people, turns, the camera<br>- the game logic keeps its original 30 ticks a second<br>- V-Sync, FPS counter, frame time |
| 🖥️ | **Real widescreen** | - 4:3, 16:9, 16:10 and 21:9<br>- you see more of the city, nothing is stretched<br>- the menus stay 4:3<br>- render resolution and texture filtering of your choice |
| 🎮 | **Controller first** | - any SDL3 gamepad, hot-plug and rumble (explosions, damage, running someone over - each on its own switch)<br>- MODERN by default (gas and brake on the triggers, weapon wheel on R1, look around on L1, radio on L3, map on Select), MODERN 2 (gas on A, brake on X; the Android default), CLASSIC or your own mapping<br>- a weapon wheel inspired by GTA V's: hold R1, pick with the right stick, slow motion while it is open<br>- every function on foot and in a car mapped apart, up to two buttons each<br>- button combinations such as LB + A<br>- three mapping profiles<br>- analogue steering, pedals and walking (by maverick-hunter)<br>- turret aim with the right stick<br>- a controller layout picture of your own pad (DualShock, Xbox or Joy-Con)<br>- the buttons of your pad in every menu (Xbox, PlayStation, Switch or keyboard - whichever you used last, or a style you pick with Select in CONTROLLER LAYOUT)<br>- keyboard only or keyboard + mouse |
| 🌙 | **Day / night, weather and camera** | - day, sunset, night and sunrise<br>- fog in three strengths, made of the game's own pictures<br>- street lamps at night, headlights from dusk<br>- a full day in 12, 24, 48 or 96 minutes, every phase set yourself, or always day / night<br>- a steady manual camera without the swinging<br>- one distance on foot and one in a car, gliding between them<br>- the view pulls out smoothly as the car gets faster<br>- ZOOM TO FACTOR: one button to your own zoom and back, ZOOM SPEED of your choice<br>- a LOOK-AHEAD car camera: more road in front of you at speed |
| 💾 | **Save anywhere** | - SAVE GAME from the pause menu, free<br>- 10 save slots and an autosave when a job starts<br>- LOAD GAME brings you back exactly where you saved<br>- church saves work as before<br>- crash-safe saves |
| 🏠 | **Main menu and profiles** | - a main menu in the game's own look: PLAY, RECOMP OPTIONS<br>- the pause menu and RECOMP OPTIONS in a MODERN style (a panel on the left, tabs with L1 / R1) or CLASSIC<br>- the game blurred behind the pause menu (or dark, or clear)<br>- a page per profile: areas, bonus stages, save games<br>- rename and delete a profile right in the LOAD GAME list<br>- cheats per profile<br>- an on-screen keyboard for typing with a controller |
| 🧩 | **Mods** | - every folder in `mods/` is a mod<br>- graphics, maps, scripts, texts and sounds<br>- nothing in the game's own folder is changed<br>- switched on and off in RECOMP OPTIONS > MODS, with each mod's own options<br>- mods with their own code through the mod API |
| 📻 | **Radio and MIXTAPE** | - hold L3 in a car: a car radio, pick the station from a list or turn the TUNE knob, with real noise in between<br>- REMEMBER RADIO STATION: your last station in every car<br>- TURN RADIO OFF: the radio off as a station of its own<br>- your own music as a radio station<br>- MP3, FLAC, Ogg Vorbis and WAV<br>- one album folder each<br>- all albums or one, in order or shuffled |
| 📺 | **Shaders** | - RetroArch slang shader presets through librashader<br>- CRT, scanlines and the whole libretro collection<br>- one `.zip` into `shader/` and pick a preset |
| 🌍 | **12 languages** | - English and Spanish with the game<br>- German, French, Italian, Polish, Portuguese (Brazil), Portuguese (Portugal), Russian, Japanese, Chinese and Korean with the translations pack<br>- all game texts |
| 🕹️ | **Gameplay extras** | - the fixes of the official patch 1.03 built in: no patch to install<br>- a short sprint with a stamina bar<br>- JUMP ASSIST: jumps a little further, if you want<br>- CAR AUTO-FIRE: hold fire for a second and the car keeps shooting<br>- the old Wang Cars respawn and flying tricks back, as switches<br>- the old GTA 2 Manager's settings: pedestrians, traffic<br>- the game's cheats as switches |
| 📱 | **Android** | - the same game on phones and handhelds<br>- touch controls of your own layout<br>- any gamepad, also built-in controls<br>- [GTA 2 Recompiled for Android](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android) |

## Play in three steps

1. **Download** the build for your system below (or the [Android app](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled-Android/releases/latest)).
2. **Start it and pick your GTA 2** - the free 2004 installer `GTA2.exe` or a GTA 2 folder (and, if you like, the translations pack).
3. **Wait a few minutes once** while your game is built - then play. Every later start goes straight in.

## Download and play

Download the latest release from [Releases](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases).

- **Windows:** [`GTA2-windows-x86_64.zip`](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases/latest/download/GTA2-windows-x86_64.zip) - unpack it into an empty folder and start `gta2_launcher.exe` in it (the
  game itself is built into `data\gta2_recomp.exe`; keep starting the launcher). Windows 10 or 11, 64-bit, and a
  Vulkan 1.1 driver. The files are not signed: Windows SmartScreen may ask once ("More info" -> "Run anyway").
- **Linux:** [`GTA2-x86_64.AppImage`](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases/latest/download/GTA2-x86_64.AppImage) (make it executable and start it), or [`GTA2-linux-x86_64.tar.gz`](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases/latest/download/GTA2-linux-x86_64.tar.gz) if you cannot
  use AppImages (no FUSE). Needs glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 or later) and a Vulkan 1.1
  driver.

| | Windows | Linux | Android |
|---|---|---|---|
| System | Windows 10 / 11, 64-bit | glibc 2.35+ (Ubuntu 22.04, Debian 12, Fedora 36 or newer) | Android 10+, arm64 |
| Graphics | Vulkan 1.1 | Vulkan 1.1 | Vulkan 1.1 |
| Game | GTA 2 freeware installer or an installed GTA 2 | same | same |
| First start | a few minutes, once | a few minutes, once | a few minutes, once |

At the first start the launcher asks for your **GTA 2 installer (`GTA2.exe`)** - or a folder with an **installed
GTA 2** - and, optionally, the **translations pack** ([`GTA2-translations.pak`](https://github.com/almost-drowned-rat/Grand-Theft-Auto-2-Recompiled/releases/latest/download/GTA2-translations.pak), its own download in the release). It
unpacks the game files, translates `gta2.exe` and the movie decoder to C and compiles them; this takes a few
minutes, once. Later starts go straight into the game. Your installer or folder is only read, never changed.

Everything stays in the game's folder: `game/` (the game's files), `saves/` (your saves and settings), `data/`
(logs, caches - safe to delete), `media/` (your own music), `shader/` (your shader packs). Nothing is written anywhere else.

## Features in detail

Every addition has its own switch in RECOMP OPTIONS - turn off what you do not want. Click a topic to open it.

<details>
<summary><b>Options, rendering and shaders</b></summary>

- **RECOMP OPTIONS** in the game's own options menu (no separate settings program):
  - **Rendering:** display mode (borderless / fullscreen / windowed), render resolution, texture filtering, frame
    rate, aspect ratio 4:3 / 16:9 / 16:10 / 21:9 / AUTO (your display's own shape) (real widescreen: you see more of
    the city, nothing is stretched; menus stay 4:3)
  - **Frame rate:** 30 (original), 60 or 120 interpolated - the game logic keeps its original 30 ticks per second,
    the frames in between are drawn from it, so the game never runs faster
  - **Performance:** V-Sync, FPS counter, frame time, game speed
  - **Shaders:** RetroArch slang shader presets (librashader). Each sub-folder or `.zip` in `shader/` is one pack,
    with its presets (`.slangp`) inside it - loose presets in `shader/` itself are not read. The easiest pack is the
    whole libretro collection: on https://github.com/libretro/slang-shaders choose Code -> Download ZIP and put
    `slang-shaders-master.zip` into `shader/` as it is (it is unpacked once to `data/shaders/`). Then pick a preset
    in RECOMP OPTIONS -> SHADERS -> SHADER SELECTION.
  - **Enhancements:** language, the minimap, a day / night cycle, a manual camera, and the settings of the old
    GTA 2 Manager (pedestrians, traffic, sprint), and GORE
  - **Cheats:** the game's own cheats as switches

</details>

<details>
<summary><b>Main menu and profiles</b></summary>

- **Main menu** in the game's own look: PLAY (RESUME, NEW GAME, LOAD GAME, HIGH SCORES), RECOMP OPTIONS,
  EXIT GAME; every page shows its keys at the bottom right
- **Profiles:** each profile has its own page with the areas and bonus stages reached and its save games; in the
  LOAD GAME list F2 / Y renames and Delete / Square deletes the profile under the cursor (it asks first). The game's
  cheats are kept per profile (BLOOD stays for all)
- **Typing names:** real letters on the keyboard (WASD too), Backspace / Delete remove; with a controller an
  on-screen keyboard comes up (A types, Square deletes, Y finishes, B goes back)
- **In-game questions** (exit game, back to the main menu, restart area) come as a box with YES / NO

</details>

<details>
<summary><b>Lighting and gore</b></summary>

- **Enhanced lighting** (ENHANCEMENTS > LIGHTING, on by default): the game's lights per pixel, headlight pools, brake
  lights, sirens, glowing neon signs, bloom, fire and muzzle flash light, burning cars with smoke and embers, heat haze,
  shadows of pedestrians; ORIGINAL keeps the game's own look. **Gore** (ENHANCEMENTS > GORE, each on its own):
  blood on / off, bodies stay, bigger pools, longer-lasting blood, bloody tyre tracks from every car that drives through
  a pool (two parallel tracks starting at the pool; fresh from the first car, less from each one after) and bloody
  drift marks out of the pool - NPC cars and your own car each with their own chance in 5 % steps, track length;
  FOOTPRINTS (OFF / PLAYER / NPC / ALL): whoever walks through a pool - a big one too - leaves a few bloody prints
  that fade step by step and dry. **Explosions** (ENHANCEMENTS > EXPLOSIONS, pictures only): BLAST CLOUD (OFF /
  ORIGINAL / MUSHROOM / PLUME / RANDOM) - some blasts raise a big cloud, a rising column, a mushroom whose cap grows
  from the middle or one dark plume; SMOKE AFTER A BLAST; SCORCH MARKS on the ground that fade after a minute;
  DEBRIS (OFF / FEW / MANY): pieces of the car, partly in its own paint, some glowing, of random size. In fog, a
  blast pushes the fog away and fires light it orange. Details: [docs/re/lighting.md](docs/re/lighting.md)

</details>

<details>
<summary><b>Minimap, map and pause menu</b></summary>

- **Minimap and map:** a radar drawn from the game's own map files - size, zoom and position of your choice, WIDE
  (default: a wide rounded box, the navigation arrows on its rim), round or square. Gang phones, tokens, weapons, power-ups and kill frenzies show the game's own pictures of
  them, police cars the HUD's wanted head; missions, churches, garages and police each on their own switch (all on
  by default). The pause menu's MAP page shows the whole district with a legend and the game's own progress list
  (score, each gang's jobs, missions, kill frenzies, tokens collected) - also straight from play with the OPEN MAP
  button of your choice (CUSTOM MAPPING > GAME; MODERN: Select), which closes it again; while the map is up
  only the money stays on screen. MAP STYLE FULL SCREEN (default) shows it over the whole screen instead: zoom in
  steps or smoothly, a panel on L1 shows or hides each kind of symbol. On the MAP page you can set **your own waypoint**: move the cross,
  A / Enter sets the marker (again removes it); it shows on the minimap, with an arrow on its rim when it is
  outside and one around the player (NAVIGATION ARROWS AT PLAYER / BOTH), and goes when you get there. Residential's
  Wang Cars showroom has a marker of its own. The pause menu carries the game's red PAUSED badge; its background
  (PAUSE BACKGROUND) is blurred (default), dark or clear. PAUSE MENU STYLE and OPTIONS STYLE (RENDERING) switch the
  pause menu and RECOMP OPTIONS between a MODERN style (default: a panel on the left; the options in tabs, L1 / R1,
  over the game's own frontend pictures) and CLASSIC. The game's own navigation arrows
  sit on the minimap's rim (default), at the player as in the original, near the target only, both, or off;
  ARROW DISTANCE pushes the arrows at the player out, up to the edge of the screen; all drawn alike; the
  first district's arrows to the gang phones can be switched off on their own (TUTORIAL ARROWS), the flashing
  arrow to the level's exit has its own place, whatever the other arrows do (LEVEL EXIT ARROW: at the player, on
  the minimap, both or off), and the gang arrows
  and the gang phones on the minimap can be drawn more see-through (GANG ARROWS / GANG PHONES TRANSPARENCY: 0 % .. 100 % in 5 % steps)

</details>

<details>
<summary><b>Camera, day / night and saving</b></summary>

- **Manual camera** (ENHANCEMENTS > CAMERA, on by default): a steady camera - one fixed height on foot and in a car
  (the far view of a fast car), no swinging, the car kept in the middle of the screen - zoomed step by step
  with a button of your choice, from 0.6X (close, about the game's own view on foot) through 0.8X and 1.0X out to
  2.0X. The distance on foot and the distance in a car are kept apart and saved: getting in or out, the camera
  glides to the other one. **DISTANCE AT SPEED** (idea by parabolee): the faster the car, the further the view
  pulls out, smoothly, up to the distance set there (OFF, 0.8X - 2.0X). Defaults: 0.6X on foot and in a car,
  2.0X at speed. **ZOOM TO FACTOR** (MODERN: L2 on foot, X in a car): one press glides to a zoom of your own (0.6X -
  2.0X, on foot and in a car apart) for a quick look, the next press back (ZOOM IN / ZOOM OUT end it too);
  **ZOOM SPEED** (0.25X - 5.0X) sets how fast the camera zooms
- **Car camera** (ENHANCEMENTS > CAMERA): where the car sits while driving - CENTRED (the default: in the middle),
  LOOK-AHEAD (the view moves ahead in the direction you drive, more the faster you go, gliding: more road in front
  of you; LOOK-AHEAD DISTANCE SHORT / MEDIUM / FAR) or ORIGINAL (the game's own)
- **Day / night cycle** (off by default): day, sunset, night and sunrise over the game's own lighting - the street
  lamps light the city at night, the cars' headlights come on at dusk and go off in the day (sirens and brake lights
  stay), a lamp broken in a crash stays dark; a full day takes 12 (default), 24, 48 or 96 minutes, or set each phase's length
  to the second yourself (a phase at 0:00 is skipped - e.g. only daylight); TIME OF DAY holds one phase for good
  (ALWAYS DAY, SUNSET, NIGHT or SUNRISE). A new game starts at 18:00, a loaded
  save at a random hour; the pause menu shows the time
- **Weather** (ENHANCEMENTS > WEATHER, on by default): fog made only of the game's own pictures (its steam, smoke and
  dust clouds) - soft wisps drifting at a few heights plus a thin veil, in the world's light (dark at night). It
  behaves like real fog: it thickens and thins, a bank can roll in or clear at once. MODE RANDOM (default): fog forms
  by itself at night or at sunrise, slowly or suddenly, and lifts or burns off in the morning (with the day / night
  cycle off: it comes and goes every few minutes); ALWAYS; BY TIME OF DAY: clear or fog for each of day, sunset,
  night and sunrise. FOG STRENGTH (LIGHT / MEDIUM / THICK) sets how thick it gets. Purely a picture: the game itself is
  not affected
- **Car auto-fire** (CAR AUTO-FIRE, off by default): in a vehicle, ATTACK held for a second keeps firing after you
  let go, until you press it again or leave the vehicle. **WANG CARS RESPAWN** (off) brings back the old game's
  respawning Wang cars (the one patch 1.03 fix it leaves out), **AIR RESCUE** (on) can be turned off for the old
  flying tricks: in the open air over the city you are then left alone. Under the city or inside a wall you are
  always put back on the ground.
- **Jump assist** (ENHANCEMENTS > JUMP ASSIST, off by default): every jump goes about 15 % further, so jumps
  between roofs and crates need not be pixel-exact; off, the jump is the game's own.
- **Save anywhere** (on by default): SAVE GAME in the pause menu (free; not on a job, while wanted, in a car, in
  water or off the street) into one of 10 slots (SAVE 1 - SAVE 10, asks before overwriting), and LOAD GAME in the
  main menu brings you back exactly where you saved; the church saves work as before. An **autosave** (its own switch
  AUTOSAVE, on by default) is made when a job starts (on top of the LOAD GAME list), and RESUME SAVED STATUS
  continues from your newest save

</details>

<details>
<summary><b>Controls</b></summary>

- **Controls:** any SDL3 gamepad with hot-plug and rumble (explosions, damage - stronger the fewer hearts are left -
  and running someone over; each on its own switch under RUMBLE), a classic and a modern pad layout plus your own mapping. MODERN (the default): gas and brake on the
  triggers, aiming with the right stick, WEAPON WHEEL on R1, LOOK AROUND on L1 (with the right stick: CAMERA PAN),
  RADIO WHEEL on L3, OPEN MAP on Select, steering with the stick or the d-pad. MODERN 2 (the Android default): MODERN on foot; in a car A gas, X brake / reverse, B handbrake, R2
  fires, Y out, L3 tap the next station / hold the radio. CUSTOM: every function on foot and
  in a car mapped apart, walking and steering too, and each function on up to two buttons (press a second button
  and it is added; press again on a function with two and it is replaced) - e.g. walk with the d-pad and the stick;
  three mapping profiles beside the stock one. Keyboard only or keyboard + mouse (KEYBOARD MODERN in a car: W gas, S brake / reverse, A / D steer,
  Space handbrake), and a keyboard mapping of your own in the same way; a picture of your own pad (DualShock, Xbox or
  Joy-Con) with every button's function, and a control overview
- **Weapon wheel** (inspired by GTA V's): hold its button (MODERN: R1 / RB, keyboard T) and a wheel of the weapons
  you carry comes up, the game in slow motion (single player); pick one with the right stick. In a car with MODERN 2
  a tap of R1 is still the previous weapon. In a car, WEAPONS / VEHICLE on top switches to the car's own weapons
- **Analogue controls** (by maverick-hunter), ENHANCEMENTS > ANALOGUE: steering with the stick (presets, dead zone,
  curve, smoothing), gas and brake on a stick or the triggers - the press sets the speed the car drives at (from each
  model's own top speed), the brake brakes as hard as you press - with their dead zone and full point, and walking
  with the stick (three presets, dead zone); all on by default. Turret aim with the right stick (fire truck, tank, ...)
  always; in ENHANCEMENTS, PUNCH (with the weapon put away, X / Square; on by default) and CAMERA PAN (L1 + right stick; on by
  default)
- **Button combinations** in CUSTOM MAPPING: hold one button and press another (e.g. LB + A), so every function fits
  on the controller; a button used first in a combination still does its own function - on a short tap, or held
  alone for a moment. One button may carry several functions; Square / X (Delete or Backspace on the keyboard)
  takes a function off its buttons, Y (Home) brings back its default
- **Button symbols:** every menu shows its keys at the bottom right (CONFIRM / BACK, and CLEAR / DEFAULT where they
  work), and CUSTOM MAPPING shows each binding - as the symbols of the device used last: Xbox, PlayStation (in the
  PS1 look), Switch, or the keyboard's keys; it switches by itself the moment you press a key or a button
- **Sprint** (ENHANCEMENTS > SPRINT): a short sprint with a stamina bar, two presets, the bar's place of your choice

</details>

<details>
<summary><b>Mods, music and languages</b></summary>

- **Mods:** every folder in `mods/` is one mod whose files stand in for the game's (graphics, maps, scripts,
  texts, sounds) - nothing in the game's own folder is changed; a folder name starting with `_` switches it off.
  RECOMP OPTIONS > MODS lists them, switches each on or off and shows each mod's own options. A mod can bring its own
  code (a `.dll` on Windows, a `.so` on Linux) through the mod API, so new features no longer need a pull request:
  [docs/mods.md](docs/mods.md)
- **Radio** (ENHANCEMENTS > RADIO): hold the RADIO WHEEL button in a car (MODERN: L3) and a car radio comes up -
  pick the station from a LIST or turn the TUNE KNOB round with the right stick, with real radio noise between the
  stations; a station plays the moment you reach it. REMEMBER RADIO STATION keeps your last station (MIXTAPE too) in
  every car; with the radio on a button of its own, DOUBLE PRESS NEXT STATION switches without opening it. TURN RADIO
  OFF adds RADIO OFF as a station of its own (after MIXTAPE; on the knob its lowest stop) - REMEMBER keeps it too
- **MIXTAPE**, a radio station of your own: put your music (MP3, FLAC, Ogg Vorbis, WAV) into album folders under
  `media/`; it plays on like a radio station after the game's stations. All albums or one, in order or shuffled.
- **Languages:** English and Spanish come with the game. The translations pack adds **German, French, Italian, Polish,
  Portuguese (Brazil), Portuguese (Portugal), Russian, Japanese, Chinese and Korean** (all game texts; the port's own menus stay English, radio station names stay as
  they are). Pick the language in the game's options.

</details>

- Crash-safe saves, a detailed log in `data/gta2.log` (the previous run in `gta2.previous.log`)

## Known issues

- **Falling under the street:** now and then the player drops below the street. Since 0.9.3 the game brings you back
  to the last safe spot on its own, and a SAVE ANYWHERE save can no longer put you there (loading one did, at ramps -
  fixed). Other triggers are not known yet. If it happens to you, please open an issue and attach `data/gta2.log`
  (it logs the moment of the drop as `fall:` lines). Any hint on how to make it happen again is very welcome.

## Supported version

| Release | File | `gta2.exe` SHA-1 |
|---|---|---|
| Rockstar freeware release (2004, build 2004-04-27) | `GTA2.exe` installer, about 360 MB | `646e1d479fa2aea12b3ff448fa23f6362f9e012f` |

The freeware release lacks the script fixes of Rockstar's patch 1.03 (1999). The port applies them in memory to the
unmodified scripts, so you do not need the patch; modded scripts are left as they are
([docs/re/scripts.md](docs/re/scripts.md)).

## Building from source

The port: `src/` (game-specific code), the toolkit [winrecomp](https://github.com/almost-drowned-rat/winrecomp)
(runtime, Win32 layer, lifter) beside it as `../winrecomp`. Linux:

```sh
python3 tools/setup_build.py extract --installer GTA2.exe --unshield "$(command -v unshield)" --work work --game run/game
python3 tools/setup_build.py lift --game run/game --toolkit ../winrecomp --config config --work work
# or tools/lift.sh / tools/lift.sh bink with the toolkit's Python venv (capstone, pefile)
cmake -S . -B build -G Ninja && ninja -C build
WR_ROOT=run build/gta2_recomp
```

Windows: the same steps with [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (`clang` on PATH), CMake, Ninja,
the SDL3 mingw development files (`-DCMAKE_PREFIX_PATH=<SDL3-devel>/x86_64-w64-mingw32`) and the Vulkan SDK's
headers (`VULKAN_SDK`); `unshield.exe` for the installer step. `SDL3.dll` goes beside the built exe.

The release packaging: `docs/linux_release.md`, `docs/windows_release.md`. Generated C, game files and builds are
never committed.

## Contributors

<a href="https://github.com/maverick-hunter"><img src="https://github.com/maverick-hunter.png" width="48" alt="maverick-hunter"></a>

- [maverick-hunter](https://github.com/maverick-hunter) - ANALOGUE CONTROLS (analogue steering and pedals, turret aim,
  camera pan, stamina sprint; pull request #7), the analogue brake, reverse and wheel angle through the car physics
  (issue #12, from his analog-physics-v2 branch), the idea of the CUSTOM mapping by function with its own MOVEMENT
  (issue #12), and the shader report that found the Windows crash (issue #4)

<a href="https://github.com/ThirThee"><img src="https://github.com/ThirThee.png" width="48" alt="ThirThee"></a>

- [ThirThee](https://github.com/ThirThee) - the icon and logo (Android issue #11), and the save that found the jump
  bug (Android issue #10)

## Thanks

- Rockstar Games for releasing GTA 2 as freeware
- [SDL](https://libsdl.org), [librashader](https://github.com/SnowflakePowered/librashader),
  [capstone](https://www.capstone-engine.org), [pefile](https://github.com/erocarrera/pefile),
  [unshield](https://github.com/twogood/unshield), dr_libs, stb_vorbis, Noto Sans and Noto Sans CJK fonts (SIL OFL 1.1)
- [Kenney](https://kenney.nl) for the button and key symbols ("Input Prompts", CC0)
- Grumbel (Open Clip Art Library) and thehoodieguy02 (OpenGameArt) for the controller drawings, and the radio noise
  from [OpenGameArt](https://opengameart.org/node/140843) (all CC0; `assets/ui/CREDITS.md`, `assets/sfx/CREDITS.md`)

Licence: MIT for the port (the Linux launcher GPL-3.0) - see `LICENSES.md`.

Grand Theft Auto and GTA are trademarks of Take-Two Interactive Software. This project is not affiliated with or
endorsed by Rockstar Games or Take-Two Interactive.
