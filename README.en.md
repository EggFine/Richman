# Richman 9.1

[![Windows build](https://github.com/EggFine/Richman/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/EggFine/Richman/actions/workflows/desktop.yml)
[简体中文](README.md)

A property trading board game built with [bEngine](https://github.com/EggFine/bEngine). Play against AI, share one PC with up to eight players, or host a LAN game.

**[Download for Windows x64](https://github.com/EggFine/Richman/releases/latest/download/Richman-win64.zip)**

[Release notes and SHA-256 checksum](https://github.com/EggFine/Richman/releases/latest) | [Play the legacy web edition](https://eggfine.github.io/Richman/) | [Web source](Web/)

![Pass and play](Docs/Players.png)

## 9.1 Family time

1. Extract the Windows archive, run `Richman.exe` and press **G** for English. Press **F2** at the menu to play an eight-step tutorial.
2. Choose **Pass & play** for local multiplayer. Use the seat buttons to mix people and AI. Pick drivers, colors and nicknames, then choose Done. For solo play use Start game.
3. Leave **Family** selected. Roll, buy available land and charge rent. Landing on your own plot lets you upgrade it. Complete an active set of two or three matching plots for a 25% rent bonus.

| Hand over the controls | Check price, rent and balance |
| --- | --- |
| ![Hand-off](Docs/Handoff.png) | ![Offer](Docs/Offer.png) |

**F1** opens contextual help. The guide covers 18 topics with examples, animated demonstrations and practice. Pick option 1 or 2, then press Space. Practice runs in a separate game. Press Esc to return to your previous screen. LAN games keep running while you read, so demonstrations and practice are available outside rooms.

| Game guide | Practice |
| --- | --- |
| ![Guide](Docs/Guide.png) | ![Practice](Docs/Practice.png) |

**F6** toggles larger type. Switch hints and optional Windows speech on or off in Settings. Pronunciation depends on the installed voice. F5 cycles through controls. Use the D-pad or left stick to navigate, the south button to confirm and the east button to return. Type names with a keyboard.

## Choose your rules

All 13 extras are off by default. Party adds items and driver abilities. Tour adds transport and branches. Tycoon enables everything. Customize any preset on any board. Freight and concessions require Transport. Districts require Development. The game asks before applying linked changes.

| Optional rules | How transport works |
| --- | --- |
| ![Customization](Docs/Modules.png) | ![Help](Docs/TransportHelp.png) |

[Release notes](Docs/Releases/v9.1.0.md) | [Offline guide](Docs/Play.txt)

## Optional transport and trade

Choose **Bay Metropolis** and the Tour preset. Its 48-space ring connects four districts, each with a four-space inner street. At a junction, compare the highlighted paths, estimated landing spaces and costs. Pick with the mouse or number keys. The estimate assumes you take the main road at later junctions. Move the camera with **C** and open the transport desk with **Y**.

| Branch or main road | Metro |
| --- | --- |
| ![Junction](Docs/Junction.png) | ![Tunnel](Docs/Metro.png) |
| ![Flight](Docs/Air.png) | ![Ferry](Docs/Ferry.png) |

- Take one ride per turn. A metro ride usually costs $300 and one step. A ferry costs $200 and uses up the rest of the roll. Pass an airport and book a flight for $1,200 or $2,500 before your next roll. Roll from the destination airport.
- With Freight, pick up one of four shipments at a port and pass its warehouse before the deadline to collect your reward and deposit. Bid for a seven-day concession before rolling. Deliveries, passenger traffic and local factory supply grow each district.
- With Market events, transport news changes every three days. Watch for extra metro services, holiday demand, storms, construction, trade fairs and fuel surcharges.
- With branches off, a continuous circuit covers all 64 spaces. With Transport off, stations remain scenery. See the [illustrated guide in Chinese](Docs/Transit.md).

## Waterfront district

Press **B** at the main menu to browse the eight drivers and six property types. Drag to orbit, use the arrows to change models, Tab to change categories and W to switch lighting. Preview building levels without spending game money.

| Shiba's roadster | Hotel balconies and entrance |
| --- | --- |
| ![Driver collection](Docs/Driver.png) | ![Hotel collection](Docs/Hotel.png) |

The refreshed streets feature tree canopies, streetlamps, new pedestrians, arched bridges and canal railings. Buildings now rise floor by floor. Press **F8** in play to switch between Standard and High. High increases city resolution and requests 4× multisampling on supported D3D11 devices. Software rendering retains simplified lighting and shadows.

## Play in 3D

Press **C** during a match or replay to cycle between Follow, Free and Strategy views of the same 3D city. Every client has its own camera. Strategy view takes over for the retired desktop 2D board, including existing camera preferences.

Left-drag to orbit, right-drag to pan and scroll to zoom. Click a plot and its floating label to open details. **X** toggles follow mode, **Home** resets the camera, and **W** cycles through automatic daylight, noon, night, rain and snow. Buy, upgrade, bid or trade without leaving the city.

| Dice tray | Follow camera |
| --- | --- |
| ![Dice](Docs/CityDice.png) | ![Moving](Docs/CityDrive.png) |
| ![Grand Tour](Docs/CityRail.png) | ![Island Hop](Docs/CityIsland.png) |

## Play

Extract the entire archive and run `Richman.exe` with the `Assets` and `Licenses` folders beside it. Press **G** to switch languages. Resume an existing solo game or choose a board and seat count. The AI fills the other seats.

| Board | Spaces | Highlights |
| --- | ---: | --- |
| Bay Metropolis | 64 | Four districts, six metro stops, three airports and four ports |
| Classic | 28 | City properties, Chance, Fate and the lottery |
| Grand Tour | 40 | Express trains, bank interest and rent shields |
| Island Hop | 36 | Coastal towns, express crossings, tolls and three-space boosts |

Classic rewards the last player standing. Quick and Sprint compare net worth after 15 or 30 rounds. Fortune targets $40,000 at turn settlement. Together lasts 15 rounds and allows bankrupt players to return their holdings and restart with $4,000. Press **Tab** to see the standings.

![Grand Tour showing the current player, roll and destination](Docs/Turn.png)

## Optional business rules

The following actions depend on the selected rules. In Family mode, passing on a property simply ends your turn.

- Pass on an unowned city to open a sealed auction at 60% of list price. Each eligible player gets one bid. Ties favor the first bidder in turn order starting after the active seat. Only the winner pays.
- Before rolling, press **T** to offer a trade once per turn. Exchange up to one active deed per side, a single item and a cash adjustment. Positive cash goes to the other player. Accepted trades settle together.
- Press **B** for seven items including loaded dice, barricades, rent protection, jail passes, closures and buyouts. Press **D** to choose a home, mall, hotel, bank, factory or landmark. Complete an active matching set for 25% more rent.
- Click the market headline to view conditions, updated every five days. Press **Tab** to see the abilities assigned to each seat.
- Select **Edit board** before starting to swap cities, relocate stations within each district, adjust branch exits and bends, reverse service direction or change starting cash and salary. Copy a route code and import it on the matching base board. The host shares the layout at launch.

| Sealed bids | Trading | Items | Development |
| --- | --- | --- | --- |
| ![Auction](Docs/Auction.png) | ![Trade](Docs/Deal.png) | ![Shop](Docs/Shop.png) | ![Development](Docs/Business.png) |

Choose one of three AI difficulty levels. Each seat has different priorities for investment, bidding, items and development. On Normal and Expert, opponents estimate rent risk and can initiate trades. The recipient may make one cash counteroffer. Only the original proposer can accept the revised terms.

Older saves from formats 1 through 6 retain their rules. New games use format 7. Solo and pass-and-play share one local save slot. Back up your progress before switching back to an earlier release.

Press **V** to replay your solo game or **J** at the main menu after leaving a LAN game. Press Space to pause, drag the timeline to seek, step with the arrows, change speed with F, and return with Esc. Viewing recorded states leaves your live match intact. LAN recordings contain only public snapshots.

## LAN

Use the same 9.1 build on a trusted LAN. Press **N**, pick a map and rules, choose 2 to 8 seats and optionally set a numeric PIN. Find advertised rooms on UDP 28464 or enter the host IPv4 address on TCP 28463. Traffic is unencrypted. At least two players are needed to start. The AI fills empty seats. Up to eight additional spectators can watch without taking a seat.

The host handles rolls, timing and settlement. Route choices, shipments, sealed bids, trade responses and rent protection have a 45-second limit online. AI takes over disconnected seats. Use Rejoin in the same game process while the host and match are still active. Closing the host ends the match. LAN play leaves solo saves intact.

## Music and sound

Four instrumental loops cover the menu and boards. Bay Metropolis and Island Hop share the seaside track. Thirty cues cover clicks, dice, moves, trades, special spaces and match results. Open Settings to balance music and effects or press **M** to mute both. The [audio notes](Docs/Audio.md) list the recordings made with OpenAI Sound and the in-game mix tests.

## Controls

| Action | Key |
| --- | --- |
| Roll, confirm, continue or skip a wait | Space or Enter |
| Transport desk / route and shipment choices | Y / number keys |
| Cycle cameras / follow / reset / weather | C / X / Home / W |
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

CMake fetches [bEngine at `d1707c1`](https://github.com/EggFine/bEngine/commit/d1707c1cf6764f7279b03a8d63c4465751d951a4). Set `-DBENGINE_ROOT=D:/path/to/bEngine` to use a local checkout. The game uses the mixed 2D and 3D canvas. Its [models](Source/Models.cpp) use an optional D3D11 pass with a CPU fallback. No Vulkan SDK is required. The [camera director](Source/Director.cpp) uses `bEngine::Scene3D` for tracking, projection and picking. The [floatplane](Assets/Skyliner.gltf) is an original low-poly model for this project, covered by the [repository license](LICENSE). [Playback](Source/Playback.cpp) and [LAN](Source/Lan.cpp) integrate the engine’s timeline, replay and network modules.

[Harbor.cpp](Source/Harbor.cpp) uses `bEngine::Assets` to preload [Harbor.glb](Assets/Harbor.glb) and the floatplane. The [Blender source](Tools/Harbor.py) generates 78 detailed parts and their distant variants, including 14 new transport parts. The miniature library is original artwork covered by the [project license](LICENSE). See the [visual development notes](Docs/VisualPlan.md).

The [desktop workflow](.github/workflows/desktop.yml) builds, tests and launches the packaged game. A version tag publishes the verified ZIP and checksum to GitHub Releases.

[Transport rules](Source/Traffic.cpp) use [bEngine::Routes](https://github.com/EggFine/bEngine/blob/d1707c1cf6764f7279b03a8d63c4465751d951a4/Docs/Transit.md). [TransitScene.cpp](Source/TransitScene.cpp) drives the vehicles and station animation. Run `CorridorTests.exe out/transport` to capture the playable transport sequence or add `--reel` to record frames with stereo audio.

Run `TableTests.exe --campaign` for end-to-end city matches or `TableTests.exe out/city --city-reel` to record a 30 fps demonstration with stereo audio. The package check starts the menu, city and tutorial from the extracted ZIP.

[Family rules](Source/Family.cpp) and [practice sessions](Source/Lesson.cpp) use the [bEngine guidance and input helpers](https://github.com/EggFine/bEngine/blob/d1707c1cf6764f7279b03a8d63c4465751d951a4/Docs/Guidance.md). Run `PlayroomTests.exe out/family` to capture the family flow, or append `--reel` for 30 fps frames with synchronized stereo audio.

## Credits and licenses

See [LICENSE](LICENSE), the [font license](Assets/Noto-OFL.txt), and [illustration notes](Tools/Art.md). The install step copies the engine's license, notice and dependency licenses into `Licenses`.
