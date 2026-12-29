# Richman 8.4

[![Windows build](https://github.com/EggFine/Richman/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/EggFine/Richman/actions/workflows/desktop.yml)
[简体中文](README.md)

A property trading board game built with [bEngine](https://github.com/EggFine/bEngine). Play solo against AI or invite friends to a LAN game with up to eight seats.

**[Download for Windows x64](https://github.com/EggFine/Richman/releases/latest/download/Richman-win64.zip)**

[Release notes and SHA-256 checksum](https://github.com/EggFine/Richman/releases/latest) | [Play the legacy web edition](https://eggfine.github.io/Richman/) | [Web source](Web/)

![Playable city board](Docs/City.png)

## 8.4 Waterfront district

Press **B** at the main menu to browse the eight drivers and six property types. Drag to orbit, use the arrows to change models, Tab to change categories and W to switch lighting. Preview building levels without spending game money.

| Shiba's roadster | Hotel balconies and entrance |
| --- | --- |
| ![Driver collection](Docs/Driver.png) | ![Hotel collection](Docs/Hotel.png) |

The refreshed streets feature tree canopies, streetlamps, new pedestrians, arched bridges and canal railings. Buildings now rise floor by floor. Press **F8** in play to switch between Standard and High. High increases city resolution and requests 4× multisampling on supported D3D11 devices. Software rendering retains simplified lighting and shadows.

## Play in 3D

New games start in 3D by default. Press **C** during a match or replay to switch between the 3D city and the classic 2D board. Every client has its own camera. The host determines the roll before the animation, so switching views preserves the dice, movement and finances.

Left-drag to orbit, right-drag to pan and scroll to zoom. Click a plot and its floating label to open details. **X** toggles follow mode, **Home** resets the camera, and **W** cycles through automatic daylight, noon, night, rain and snow. Buy, upgrade, bid or trade without leaving the city.

| Dice tray | Follow camera |
| --- | --- |
| ![Dice](Docs/CityDice.png) | ![Moving](Docs/CityDrive.png) |
| ![Grand Tour](Docs/CityRail.png) | ![Island Hop](Docs/CityIsland.png) |

## Play

Extract the entire archive and run `Richman.exe` with the `Assets` and `Licenses` folders beside it. Press **G** to switch languages. Resume an existing solo game or choose a board and seat count. The AI fills the other seats.

| Board | Spaces | Highlights |
| --- | ---: | --- |
| Classic | 28 | City properties, Chance, Fate and the lottery |
| Grand Tour | 40 | Express trains, bank interest and rent shields |
| Island Hop | 36 | Coastal towns, express crossings, tolls and three-space boosts |

In Classic mode the last solvent player wins. In Sprint mode the highest net worth after 30 days wins, counting cash, stocks and the resale value of property. Press **Tab** to see the standings.

![Grand Tour showing the current player, roll and destination](Docs/Turn.png)

## Business mode

New games default to Business with seat abilities. Cycle the mode above the map cards to disable abilities or return to the original rules. Older saves retain the original rules.

- Pass on an unowned city to open a sealed auction at 60% of list price. Each eligible player gets one bid. Ties favor the first bidder in turn order starting after the active seat. Only the winner pays.
- Before rolling, press **T** to offer a trade once per turn. Exchange up to one active deed per side, a single item and a cash adjustment. Positive cash goes to the other player. Accepted trades settle together.
- Press **B** for seven items including loaded dice, barricades, rent protection, jail passes, closures and buyouts. Press **D** to choose a home, mall, hotel, bank, factory or landmark. Owning two active deeds on the same side boosts rents by 25%.
- Click the market headline to view conditions, updated every five days. Press **Tab** to see the abilities assigned to each seat.
- Select **Edit board** before starting to swap cities. Special spaces remain fixed. The host shares the layout on launch.

| Sealed bids | Trading | Items | Development |
| --- | --- | --- | --- |
| ![Auction](Docs/Auction.png) | ![Trade](Docs/Deal.png) | ![Shop](Docs/Shop.png) | ![Development](Docs/Business.png) |

Business mode offers three AI difficulty levels. Each seat has different priorities for investment, bidding, items and development. On Normal and Expert, opponents estimate rent risk and can initiate trades. The recipient may make one cash counteroffer. Only the original proposer can accept the revised terms.

Save formats 1 through 4 are supported. The game writes version 5. Back up your progress before switching back to an earlier release.

Press **V** to replay your solo game or **J** at the main menu after leaving a LAN game. Press Space to pause, drag the timeline to seek, step with the arrows, change speed with F, and return with Esc. Viewing recorded states leaves your live match intact. LAN recordings contain only public snapshots.

## LAN

Use the same 8.4 build on a trusted LAN. Press **N**, pick a map and rules, choose 2 to 8 seats and optionally set a numeric PIN. Find advertised rooms on UDP 28464 or enter the host IPv4 address on TCP 28463. Traffic is unencrypted. At least two players are needed to start. The AI fills empty seats. Up to eight additional spectators can watch without taking a seat.

The host handles rolls, timing and settlement. Sealed bids, trade responses and rent protection have a 45-second limit online. AI takes over disconnected seats. Use Rejoin in the same game process while the host and match are still active. Closing the host ends the match. LAN play leaves solo saves intact.

## Music and sound

The menu and each board have their own looping instrumental score. Thirty cues cover clicks, dice, moves, trades, special spaces and match results. Open Settings to balance music and effects or press **M** to mute both. The [audio notes](Docs/Audio.md) list the recordings made with OpenAI Sound and the in-game mix tests.

## Controls

| Action | Key |
| --- | --- |
| Roll, confirm, continue or skip a wait | Space or Enter |
| Switch boards / follow / reset / weather | C / X / Home / W |
| Pass on a property / use a jail pass | P / K |
| Stocks / assets / lottery | S / A / L |
| History / standings | H / Tab |
| Language / mute / pace | G / M / F |
| Settings or back / full screen | Esc / F11 |

Press **I** to speed up routine AI actions while retaining decisions and settlement pauses. The default pace holds the roll and destination on screen before the piece moves. In Step mode, press Space to advance at each key moment. The host controls the pace during LAN games.

Solo saves are in `%APPDATA%\bEngine\Richman\game.sav`. Use `--guest` for a temporary session.

## Legacy web edition

[Richman v5](https://eggfine.github.io/Richman/) preserves the original React game and browser save format. Its [source and instructions](Web/README.md) live under `Web/`. It deploys separately to GitHub Pages.

## Build and test

Use an x64 MSVC environment with the Windows SDK, C++23, CMake 3.28 or newer, Ninja and Git. Run `Run.cmd` or use the commands below.

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
cmake --install out/build/release --prefix out/Richman-win64
```

CMake fetches [bEngine at `45ead51`](https://github.com/EggFine/bEngine/commit/45ead512fd31e1e17f845e6935bf18489db11014). Set `-DBENGINE_ROOT=D:/path/to/bEngine` to use a local checkout. The game uses the mixed 2D and 3D canvas. Its [models](Source/Models.cpp) use an optional D3D11 pass with a CPU fallback. No Vulkan SDK is required. The [camera director](Source/Director.cpp) uses `bEngine::Scene3D` for tracking, projection and picking. The [floatplane](Assets/Skyliner.gltf) is an original low-poly model for this project, covered by the [repository license](LICENSE). [Playback](Source/Playback.cpp) and [LAN](Source/Lan.cpp) integrate the engine’s timeline, replay and network modules.

[Harbor.cpp](Source/Harbor.cpp) uses `bEngine::Assets` to preload [Harbor.glb](Assets/Harbor.glb) and the floatplane. The [Blender source](Tools/Harbor.py) generates 64 detailed parts and their distant variants. The miniature library is original artwork covered by the [project license](LICENSE). See the [visual development notes](Docs/VisualPlan.md).

The [desktop workflow](.github/workflows/desktop.yml) builds, tests and launches the packaged game. A version tag publishes the verified ZIP and checksum to GitHub Releases.

Run `TableTests.exe --campaign` for end-to-end city matches or `TableTests.exe out/city --city-reel` to record a 30 fps demonstration with stereo audio. The package check launches the menu and city from the extracted ZIP.

## Credits and licenses

See [LICENSE](LICENSE), the [font license](Assets/Noto-OFL.txt), and [illustration notes](Tools/Art.md). The install step copies the engine's license, notice and dependency licenses into `Licenses`.
