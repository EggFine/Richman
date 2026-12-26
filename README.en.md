# Richman 8.1

[![Windows build](https://github.com/EggFine/Richman/actions/workflows/desktop.yml/badge.svg?branch=main)](https://github.com/EggFine/Richman/actions/workflows/desktop.yml)
[简体中文](README.md)

A property trading board game built with [bEngine](https://github.com/EggFine/bEngine). Play solo against AI or invite friends to a LAN game with up to eight seats.

**[Download for Windows x64](https://github.com/EggFine/Richman/releases/latest/download/Richman-win64.zip)**

[Release notes and SHA-256 checksum](https://github.com/EggFine/Richman/releases/latest) | [Play the legacy web edition](https://eggfine.github.io/Richman/) | [Web source](Web/)

![Richman main menu](Docs/Menu.png)

## Play

Extract the entire archive and run `Richman.exe` with the `Assets` and `Licenses` folders beside it. Press **G** to switch languages. Resume an existing solo game or choose a board and seat count. The AI fills the other seats.

| Board | Spaces | Highlights |
| --- | ---: | --- |
| Classic | 28 | City properties, Chance, Fate and the lottery |
| Grand Tour | 40 | Express trains, bank interest and rent shields |
| Island Hop | 36 | Coastal towns, express crossings, tolls and three-space boosts |

In Classic mode the last solvent player wins. In Sprint mode the highest net worth after 30 days wins, counting cash, stocks and the resale value of property. Press **Tab** to see the standings.

![Grand Tour showing the current player, roll and destination](Docs/Turn.png)

## LAN

Use the same version on a trusted local network. Press **N** and choose the map, rules and total seats, including the host. Other players enter the host's IPv4 address. The game uses TCP 28463. Wait for all players to join before starting. There is no account authentication or transport encryption.

The host handles rolls, timing and settlement. AI takes over disconnected seats. Players cannot reconnect mid-match, and closing the host ends the match. LAN play leaves each computer's solo save intact.

## Music and sound

The menu and each board have their own looping instrumental score. Thirty cues cover clicks, dice, moves, trades, special spaces and match results. Open Settings to balance music and effects or press **M** to mute both. The [audio notes](Docs/Audio.md) list the recordings made with OpenAI Sound and the in-game mix tests.

## Controls

| Action | Key |
| --- | --- |
| Roll, confirm, continue or skip a wait | Space or Enter |
| Pass on a property / use a jail pass | P / K |
| Stocks / assets / lottery | S / A / L |
| History / standings | H / Tab |
| Language / mute / pace | G / M / F |
| Settings or back / full screen | Esc / F11 |

The default pace holds the roll and destination on screen before the piece moves. In Step mode, press Space to advance at each key moment. The host controls the pace during LAN games.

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

CMake fetches [bEngine at `f4f76ad`](https://github.com/EggFine/bEngine/commit/f4f76ade282d810a31fb0d6a68ba34e94970d9cf). Set `-DBENGINE_ROOT=D:/path/to/bEngine` to use a local checkout. The game uses the mixed 2D and 3D canvas. Its [models](Source/Models.cpp) use CPU depth testing and do not require a Vulkan SDK.

The [desktop workflow](.github/workflows/desktop.yml) builds, tests and launches the packaged game. A version tag publishes the verified ZIP and checksum to GitHub Releases.

## Credits and licenses

See [LICENSE](LICENSE), the [font license](Assets/Noto-OFL.txt), and [illustration notes](Tools/Art.md). The install step copies the engine's license, notice and dependency licenses into `Licenses`.
