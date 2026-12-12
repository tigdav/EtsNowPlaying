# Changelog

Changes of this fork on top of [jxhnch/EtsNowPlaying](https://github.com/jxhnch/EtsNowPlaying). The original plugin's
own changes are listed in its [releases](https://github.com/jxhnch/EtsNowPlaying/releases).

Fork versions are named after the upstream version they are based on: `1.1.5-gamepad.1` is the first fork build on top
of upstream 1.1.5.

## 1.1.5-gamepad.1 (unreleased)

Based on upstream 1.1.5 (`78694ec`). Everything new is off by default; with the defaults the plugin behaves like
upstream 1.1.5.

### Added

- Gamepad media control with any XInput controller (`[gamepad] enabled=1`): hold LB, then right stick up/down for the
  volume (repeats while held), left/right for previous/next and X for play/pause. Without LB the controller works as
  before. Buttons, thresholds and timings are settings. See [docs/GAMEPAD.md](docs/GAMEPAD.md).
- Commands go to the source the cabin screen shows: the game's radio while it plays, otherwise the music app (also
  when paused, so LB + X resumes it with the radio off). Never to both.
- Music app volume through the app's own entry in the Windows volume mixer (Core Audio), not the system volume.
- Radio commands (next/previous station, volume, on/off) through an SCS input SDK "semantical" device. The DLL also
  exports `scs_input_init` / `scs_input_shutdown`; the device is only registered while the gamepad control and its
  radio part are on.
- LB + hold X (700 ms) switches between the music app and the radio: pauses the app and starts the radio, or stops the
  radio and resumes the app. Once per hold; it waits for the new state, never sends a command twice and keeps the
  previous source when the switch fails.
- Optional `launch_player=1`: switching to Spotify while it is closed starts it minimized and resumes the last track.
- A panel on the cabin screen for the volume (2 s) and for the source switch.
- `tools/patch_controls.py`: removes the gamepad bindings from the five radio controls of a `controls.sii` (all or
  chosen controllers, in place with a backup, or into a new file).
- Unit tests (`tests/`, `etsnp_tests`, `ctest`) for the combo logic, routing, source switch, radio presses, app
  matching, polling loop and panel; Python tests for the `controls.sii` tool.
- `build-portable.bat`: build and test with a portable MSVC + Windows SDK, CMake and Ninja.
- GitHub Actions: build with `build.bat` on `windows-2022`, all tests, the DLL as an artifact; releases publish that
  tested artifact unchanged.

### Changed

- The media app name shown on the screen comes from one shared function (`MediaAppLabel`), also used by the panel.
