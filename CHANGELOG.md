# Changelog

## 1.3.0 (unreleased)

### Added

- LB + hold X (700 ms) switches by hand between the music app and the game's radio: pauses the app and starts the
  radio, or stops the radio and resumes the app. Once per hold; waits for the new state to confirm, never sends a
  command twice, and keeps the previous source when the switch fails (app closed, radio does not start).
- "Source → RADIO / SPOTIFY" panel on the cabin screen after a switch.
- `[gamepad] launch_player` (default on): switching to Spotify while it is closed starts it minimized (desktop or
  Microsoft Store version), waits for its media session with the radio still playing, then switches. A Spotify window
  that takes the focus meanwhile is minimized and the game gets the focus back.
- `[gamepad] source_switch` and `source_switch_hold_ms`.
- Explicit play / pause commands to the media session (used by the switch, safe while the reported state lags).

### Changed

- Mouse control on the screen (`[touch] enabled`) is now off by default; set it to `1` to click the buttons. An
  existing `EtsNowPlaying.ini` keeps its value.
- With `source_switch=1` (default) a short LB + X is play/pause when X is let go, not when it is pressed, so that a
  long hold never also pauses. `source_switch=0` restores the old behaviour.

## 1.2.0

### Added

- Gamepad media control (XInput, no extra program): hold LB, then right stick up/down for volume (repeats while held),
  left/right for previous/next and X for play/pause. Without LB the gamepad works as before. See
  [docs/GAMEPAD.md](docs/GAMEPAD.md).
- Commands go to the source the cabin screen shows: the game's radio while it plays, otherwise the music app (also
  when paused, so LB + X resumes it with the radio off). Never to both.
- Music app volume through the Windows volume mixer (per app, Core Audio), not the system volume.
- Radio commands (next/previous station, volume, on/off) through an SCS input SDK "semantical" device; the DLL now also
  exports `scs_input_init` / `scs_input_shutdown`.
- Volume indicator on the cabin screen for 2 seconds.
- `[gamepad]` section in `EtsNowPlaying.ini`: on/off, buttons, controller, stick thresholds, volume step, repeat timing,
  focus and pause handling, radio control, indicator.
- `tools/patch_controls.py`: removes the gamepad bindings from the five radio mixes of a `controls.sii` (writes a copy).
- `build-portable.bat`: build and test with a portable MSVC + Windows SDK, CMake and Ninja (no Visual Studio install).
- Unit tests (`tests/`, `etsnp_tests.exe`, run with `ctest`) for the combo logic, routing, radio presses, app matching,
  polling loop and indicator; Python tests for the `controls.sii` tool.

### Changed

- The media app name shown on the screen comes from one shared function (`MediaAppLabel`), also used by the indicator.

## 1.1.5 and earlier

See the [original project's history](https://github.com/jxhnch/EtsNowPlaying/commits/main).
