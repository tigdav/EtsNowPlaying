# EtsNowPlaying with gamepad media control

[![Build](https://github.com/tigdav/EtsNowPlaying/actions/workflows/build.yml/badge.svg?branch=gamepad)](https://github.com/tigdav/EtsNowPlaying/actions/workflows/build.yml)
[![Release](https://img.shields.io/github/v/release/tigdav/EtsNowPlaying?include_prereleases&sort=semver)](https://github.com/tigdav/EtsNowPlaying/releases)
[![C++](https://img.shields.io/badge/C%2B%2B-20-blue)](CMakeLists.txt)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64-blue)](#compatibility)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

A fork of [EtsNowPlaying](https://github.com/jxhnch/EtsNowPlaying) by [jxhnch](https://github.com/jxhnch). The plugin
shows what is playing on the truck's GPS screen in Euro Truck Simulator 2 and American Truck Simulator: the in-game
radio, Spotify or another media player. This fork adds optional gamepad media control. With an XInput controller you
can change the volume, skip tracks or stations, play and pause, and switch between the music app and the radio,
without taking your hands off the controller.

The fork changes nothing else in the plugin. The gamepad feature is off by default, so with the default settings the
plugin works like the original 1.1.5. The feature is offered to the original project as pull requests.

<p align="center">
  <img src="docs/images/radio.png" alt="In-game radio with the song cover on the truck display" width="49%"/>
  <img src="docs/images/spotify.png" alt="Spotify with playback controls on the truck display" width="49%"/>
</p>

## What the fork adds

- **Gamepad media control**: hold LB, then use the right stick for the volume and previous/next, and X for
  play/pause. Without LB, the controller works as before.
- **The source the screen shows**: commands go to the in-game radio while it plays, otherwise to the music app. They
  never go to both.
- **App volume**: the music app's own entry in the Windows volume mixer changes. The system volume and the game volume
  stay the same.
- **Source switch**: hold X to switch between the music app and the radio. The two never play at the same time.
- **Spotify start** (optional): switching to Spotify while it is closed starts it minimized.
- **On-screen panel**: shows the volume level and the selected source on the cabin screen.
- **Binding helper**: `tools/patch_controls.py` removes gamepad radio bindings that would conflict, and backs up the
  file first.

Everything else is the original plugin: radio and media player info with covers and station logos, automatic
switching between the radio and the player, mouse controls on the screen, and a picture that fits each cabin. The
[original README](https://github.com/jxhnch/EtsNowPlaying#readme) describes these features.

## Gamepad controls

| Hold **LB** and | Action |
|---|---|
| right stick up / down | volume up / down (repeats while held) |
| right stick left / right | previous / next track or radio station |
| **X**, short press | play/pause, or radio on/off |
| **X**, hold for 0.7 s | switch between the music app and the radio |

Commands go to whatever the cabin screen shows. Buttons, thresholds and timings can be changed. The
[gamepad guide](docs/GAMEPAD.md) explains how the source is chosen, all settings and troubleshooting.

## Installation

1. Close the game.
2. Download `EtsNowPlaying.dll` from the [releases of this fork](https://github.com/tigdav/EtsNowPlaying/releases).
   Optionally check it against `SHA256SUMS.txt`: `Get-FileHash EtsNowPlaying.dll` in PowerShell.
3. Copy it into the game's plugin folder. Create the `plugins` folder if it does not exist:

   ```text
   ...\steamapps\common\Euro Truck Simulator 2\bin\win_x64\plugins\
   ```

   For ATS, use the same folder inside `American Truck Simulator`. If the original plugin is installed, the fork's
   DLL replaces it: both use the same file name and settings.
4. Start the game, load your profile and sit in the cabin. The plugin replaces the GPS display and creates its
   settings file on the first start.

### Enabling the gamepad control

1. Close the game and open the settings file:

   ```text
   Documents\Euro Truck Simulator 2\EtsNowPlaying\EtsNowPlaying.ini
   ```

2. In the `[gamepad]` section, set `enabled=1`.
3. If your game controls bind the gamepad to the radio, remove those bindings first. Otherwise the radio reacts
   twice. The game's options menu or the included script can do this; see
   [Avoid double radio reactions](docs/GAMEPAD.md#avoid-double-radio-reactions).
4. Start the game, hold LB and push the right stick.

## Configuration

The settings are in the `[gamepad]` section of `EtsNowPlaying.ini`. They are read when the game starts.

| Key | Default | Description |
|---|---|---|
| `enabled` | `0` | Gamepad media control: `1` = on |
| `modifier` | `LB` | Button to hold for the combos, several with `+` (`LB+RB`) |
| `play_pause` | `X` | Play/pause button while the modifier is held |
| `source_switch` | `1` | Hold `play_pause` to switch between the music app and the radio |
| `source_switch_hold_ms` | `700` | Hold time for the source switch, in ms |
| `launch_player` | `0` | `1` = switching to a closed Spotify starts it minimized |
| `radio_control` | `1` | `0` = never send commands to the in-game radio |

The [gamepad guide](docs/GAMEPAD.md#settings) lists all keys, and
[`config/EtsNowPlaying.example.ini`](config/EtsNowPlaying.example.ini) shows every setting with its default value.
The [original README](https://github.com/jxhnch/EtsNowPlaying#settings) describes the plugin's other settings
(screen, media player, covers, mouse control).

## Uninstallation

- **Gamepad control only**: set `[gamepad] enabled=0` and restart the game. The plugin then does not read the
  controller and does not register its input device.
- **Whole plugin**: close the game and delete `EtsNowPlaying.dll` from `bin\win_x64\plugins\`. If you want, also
  delete `Documents\Euro Truck Simulator 2\EtsNowPlaying\` (settings, log and cached pictures).
- **Radio bindings**: restore the `controls.sii.bak-…` backup made by `patch_controls.py`, or bind the radio again in
  the game's options.

## Compatibility

| | Status |
|---|---|
| Euro Truck Simulator 2 1.62.3.3s, Windows 11 | tested in the game |
| Flydigi Direwolf 4 in XInput mode | tested in the game |
| Spotify (Microsoft Store version), including `launch_player` | tested in the game |
| American Truck Simulator | not tested |
| Other XInput controllers, or other controllers through Steam Input | not tested |
| Other music apps, Spotify desktop version with `launch_player` | not tested |

Game versions supported by the plugin itself are listed in the
[original releases](https://github.com/jxhnch/EtsNowPlaying/releases).

## Building from source

Requirements: Windows x64 and the Visual Studio 2022 Build Tools with the C++ workload.

```text
build.bat
build\etsnp_tests.exe
python tools\test_patch_controls.py
```

`build.bat` builds `build\EtsNowPlaying.dll` (Release x64) and the unit tests. `build-portable.bat` does the same
with a portable MSVC toolchain instead of a Visual Studio installation; the comments in the script explain the setup.

[GitHub Actions](.github/workflows/build.yml) builds and tests every push to `gamepad` on `windows-2022` with the
same `build.bat`. Release DLLs are these CI builds, published unchanged after testing in the game, with SHA-256 checksums
([release process](docs/RELEASING.md)).

## Documentation

- [docs/GAMEPAD.md](docs/GAMEPAD.md): gamepad controls, setup, settings, troubleshooting
- [CHANGELOG.md](CHANGELOG.md): changes in this fork
- [docs/RELEASING.md](docs/RELEASING.md): branches, releases and syncing with the original project
- [Original README](https://github.com/jxhnch/EtsNowPlaying#readme): all other plugin features, also in
  [German](README.de.md)

## Privacy

The gamepad feature makes no network requests and sends no data. With `launch_player=1`, it starts the locally
installed Spotify app. The plugin's own web requests (song covers, station logos, extra song sources) and how to
turn them off are described in the original
[privacy policy](https://github.com/jxhnch/EtsNowPlaying#privacy-policy--terms-of-use). It also applies to this fork.

## Reporting problems

Please report problems with the gamepad feature or with builds of this fork in this repository's
[issues](https://github.com/tigdav/EtsNowPlaying/issues), and attach
`Documents\Euro Truck Simulator 2\EtsNowPlaying\diag.log`. If a problem also happens with the original plugin, report
it to the [original project](https://github.com/jxhnch/EtsNowPlaying/issues).

## License

EtsNowPlaying is copyright (c) 2026 jxhnch and licensed under the MIT License; this fork's changes use the same
license. See [LICENSE](LICENSE). Third-party components (MinHook, SCS SDK headers) are listed in
[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). Not affiliated with SCS Software or Spotify.
