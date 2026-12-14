# NOLA Sandstorm

**Two-player co-op for S.T.A.L.K.E.R. 2: Heart of Chornobyl. You and one friend in the same Zone, each with your own character.**

> Status: **in development, no release yet.** NOLA Sandstorm is a fork of [NOLA (No One Left Alone)](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop) v1.6.1 by Jaumn and contributors. It is not made, endorsed or supported by the NOLA author.

---

## What NOLA Sandstorm is

NOLA Sandstorm takes NOLA's co-op mod and focuses it on **two players**: one host and one friend. The host's game runs the Zone (A-Life, NPCs, weather, quests). The friend joins that world and keeps their own gear, condition and health. If you don't press the co-op buttons, the game plays like normal solo STALKER 2.

What is different from NOLA:

- **Made and tested for 2 players.** Fixes and testing go to the host-plus-one-friend case first. More players can still connect (the networking comes from NOLA), but only 2 players are supported.
- **Its own Steam lobbies.** NOLA Sandstorm and NOLA players never join each other's games by mistake, since mixed mods would desync.
- **Builds in the cloud.** The mod DLL is built by GitHub Actions on Windows, so you need no compiler on your PC.

## Requirements

- The **Steam** version of S.T.A.L.K.E.R. 2: Heart of Chornobyl on Windows 10 or 11, **Steam build 26123434** (patch Update 2.1). Other stores and other builds are not supported.
- Both players on the same NOLA Sandstorm version.
- For Steam play: the two players are Steam friends, with the Steam overlay on. For IP play: the PCs can reach each other on a LAN or through a VPN.

## Install a test build (both PCs)

There is no NOLA Sandstorm installer yet. A test build goes on top of NOLA v1.6.1:

1. Close the game. Download `NOLA-Auto.zip` from [NOLA's v1.6.1 release](https://github.com/Joaovitor404silva/NOLA-Stalker2-Coop/releases/tag/v1.6.1), unzip it, run `install.bat` and pick Steam friends.
2. Download the `s2-duo-coop-dll-...` artifact from the newest green run of the `build` workflow and unzip it (it holds `NolaNative.dll` and `UE4SS.dll`). Put `assets/nola_title.png` from this repository next to them for the new title art.
3. Run `powershell -NoProfile -ExecutionPolicy Bypass -File tools\sandstorm_swap.ps1 -Build <that folder>`. It backs up NOLA's files to `Stalker2\Binaries\Win64\sandstorm_backup\` and copies the build in. `-Restore` puts NOLA's files back; NOLA's `uninstall.bat` removes everything.

Both players need the same NOLA Sandstorm build.

## When something goes wrong while playing

1. **Press Ctrl+F10 right away**, on either PC. The mod saves a bug report: this PC's session log up to now, plus the next 20 seconds. The other player's PC saves its side of the same moment automatically (both files have the same report id), so a co-op bug comes with both logs.
2. **After playing, both players run `collect_logs.bat`** (in the unzipped `NOLA-Sandstorm-Auto` folder, next to `install.bat`). It puts the reports, the last session logs and the text of the game's newest crash reports into one zip on the Desktop.
3. **Send both zips** with a sentence about what you were doing.

**Stuck?** If you can't move, can't leave a dialog or menu, or the screen stays black after a scene, press **Ctrl+End**. It ends any dialog, stops the body animation (lying, waking up, stash pose), clears a screen fade, and gives back movement and controls. Press Ctrl+F10 first if you can, so we get a report of how you got stuck.

Reports and logs are masked before they are written (no IP addresses, Steam ids, user or PC names). Nothing is sent anywhere by the mod. The reports are in `C:\nola_bridge\reports` if you want to look at them. Set `reportpair=0` in `flags.txt` to stop the other PC from saving its side.

## Documentation

| Page | What is in it |
|---|---|
| [Features](FEATURES.md) | Every feature, grouped by area, with how well it is tested |
| [Known issues](KNOWN_ISSUES.md) | What is broken or not checked yet |
| [Changelog](CHANGELOG.md) | What changed in each version, including NOLA's history |
| [Roadmap](ROADMAP.md) | What is planned |
| [Install and play](INSTALL.md) | Requirements and a quick start |
| [Settings](FLAGS.md) | What each setting does and how to turn features off |
| [FAQ](FAQ.md) | Common questions |
| [Credits](CREDITS.md) | Credits, disclaimer and AI disclosure |

## Source code

| Folder | What is in it |
|---|---|
| `src/` | The native mod (`main.dll`), C++ on top of [RE-UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) |
| `cppbuild/` | CMake build of the DLL |
| `data/` | Tables the DLL embeds (IDs and rules, no game text) |
| `tools/` | Generators for the data tables, build and test helpers |
| `tests/` | Offline tests, run by CI on every pull request |
| `modwork/` | Pak build, release builder, installer, Lua side, dev tools |
| `re/` | Ghidra scripts and the name database builder (you generate the data from your own game) |
| `docs/` | Design notes |

The `build` workflow ([.github/workflows/build.yml](.github/workflows/build.yml)) builds the DLL on a GitHub Windows runner. It needs the repository secret `UEPSEUDO_TOKEN`: a classic token with `repo` scope from a GitHub account linked to Epic Games, because RE-UE4SS needs the private UEPseudo repository. The `ci` workflow runs the offline tests. Local builds are described in [DEVELOPING.md](DEVELOPING.md).

## Rules

- **No game files.** Never commit files from the game: paks, assets, `.cfg` dumps, the exe, decompiled game code or saves.
- **No piracy.** NOLA Sandstorm is for people who own the game.
- **No cheats in public games and no paid features.**
- **No personal data.** Remove IPs, Steam IDs and real names from logs before sharing them.

## Disclaimer

- S.T.A.L.K.E.R. 2: Heart of Chornobyl is the work of GSC Game World. NOLA Sandstorm is an unofficial, non-commercial fan project. It is not affiliated with, endorsed by or supported by GSC Game World or its publishers. All game names, art and trademarks belong to their owners.
- This repository does not contain or redistribute the game, its files or its code. You need your own legal copy of the game.
- NOLA Sandstorm is provided as it is, with no warranty. Use it at your own risk, and back up your saves.
- **AI disclosure:** NOLA was developed with heavy help from AI coding assistants (Claude, by Anthropic), and NOLA Sandstorm's changes are also written with Claude.

## Licence

Copyright (C) 2026 Jaumn and NOLA contributors (NOLA). Changes in NOLA Sandstorm, copyright (C) 2026 NOLA Sandstorm contributors.

NOLA Sandstorm is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, version 3 or (at your option) any later version. See [LICENSE](LICENSE). The [changelog](CHANGELOG.md) lists what NOLA Sandstorm changed from NOLA.

Third-party parts keep their own licences: [RE-UE4SS](https://github.com/UE4SS-RE/RE-UE4SS) (MIT, including `modwork/s2coop/Mods/shared/UEHelpers`) and [PolyHook 2](https://github.com/stevemk14ebr/PolyHook_2_0) (MIT, pulled in by RE-UE4SS).
