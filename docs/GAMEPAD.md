# Gamepad media control

Control the music with an XInput gamepad (Xbox-style controllers, or e.g. a Flydigi in XInput mode) while driving. No
extra program is needed: the plugin reads the controller itself, and the game keeps reading it as before.

| Hold **LB** and | Does |
|---|---|
| right stick **up** | volume up (repeats while held: after 400 ms, then every 150 ms) |
| right stick **down** | volume down (repeats the same way) |
| right stick **left** | previous track / previous radio station (once per push) |
| right stick **right** | next track / next radio station (once per push) |
| **X** (short press) | play/pause, or radio on/off — counts when X is let go |
| **X** held for 0.7 s | switch between the music app and the radio (once per hold) |

Without LB the gamepad works exactly as before. The buttons, thresholds and timings can be changed in
[`EtsNowPlaying.ini`](#settings), and the whole feature can be switched off there without a new DLL.

## Which player is controlled

The same one the cabin screen shows, and only that one:

1. **The game's radio** while it plays (and for a moment while it switches stations).
2. Otherwise **the music app** (`app_filter`, Spotify by default) whose track is on the screen, whether it plays or
   is paused. So with the radio off and Spotify paused, LB + X resumes Spotify.
3. The screen shows "Nothing playing" (no radio, no music app): LB + X switches the radio on (`idle_play_radio=1`);
   the other combos do nothing and the screen shows "Volume not available".

Switching is automatic: switch the radio on and the combos go to the radio, switch it off and they go back to the
music app.

### Switching the source by hand (LB + hold X)

Hold LB and keep X down for `source_switch_hold_ms` (700 ms): the plugin switches between the music app and the radio,
once, however long X stays down. A short press stays play/pause and now counts when X is let go, so a long hold never
also pauses. Letting go of LB before X cancels the press: nothing happens.

- **Music app → radio:** the app is paused (if it plays), then the radio is switched on. The screen shows the radio as
  soon as the stream connects; the combos go to the radio right away.
- **Radio → music app:** the radio is switched off, and once it is off the app is resumed (never both at once). The
  combos go to the app right away.
- A panel on the cabin screen says **Source → RADIO** or **Source → SPOTIFY** for `osd_ms`.

The state of the radio and of the app arrives with a delay, so a switch waits for it to confirm (radio: up to 8 s,
app: 5 s). Meanwhile another hold and a short X are ignored, so no command goes out twice. If the switch does not
happen, the plugin keeps the previous source and the panel says **Not available**:

| Situation | What happens |
|---|---|
| Music app closed (no media session) | `launch_player=1`: Spotify is started (see below); otherwise the radio keeps playing, "Not available SPOTIFY" |
| `radio_control=0`, or the game did not take the input device | nothing is switched, "Not available RADIO" |
| Radio does not start within 8 s | the app is resumed if it was playing before |
| Radio does not go off within 5 s | the app is not started, the radio keeps playing |
| App does not start within 5 s | the radio is switched back on |

`source_switch=0` turns the hold off: X then works on press again, exactly as in 1.2.0.

### Starting a closed Spotify (`launch_player`)

With `launch_player=1` (off by default), switching from the radio to Spotify while Spotify is not running starts it in the
background (`--minimized`; desktop version from `%APPDATA%\Spotify`, or the Microsoft Store version). The panel says
**Starting SPOTIFY**. The radio keeps playing, and the combos keep controlling it, until Spotify's media session shows
up (usually 3–10 s; Spotify comes back paused on the last track). Then the radio goes off and Spotify plays.

- Spotify does not show up within 20 s, or cannot be started: the radio keeps playing, **Not available**.
- Should a Spotify window come to the front anyway (first start, sign-in screen), the plugin minimizes it and gives the
  game window the focus back, for 15 s after the launch. In exclusive fullscreen this may flicker once.
- If Spotify starts without a track to resume (new install, signed out), Play does nothing: the radio comes back on.
- Only Spotify can be started; with another `app_filter` the switch says **Not available** as before.
- `launch_player=0`: a closed Spotify is never started.

> [!IMPORTANT]
> If the radio *also* reacts while Spotify is controlled, your `controls.sii` still binds the gamepad to the radio:
> the game itself switches it, not the plugin (`diag.log` shows `-> player` and no `RADIO-INPUT press`). See
> [Prepare controls.sii](#prepare-controlssii-once).

Volume of the music app is the app's own volume in the Windows volume mixer (Core Audio), never the system volume, and
never the game's volume. The radio volume is the game's own radio volume (the same as its radio volume keys).

A small volume panel appears on the cabin screen for 2 seconds (`osd_ms`). For the radio it only shows the direction,
because the game does not tell its radio volume.

## Prepare controls.sii (once)

The plugin sends radio commands through its own input device (SCS input SDK, "semantical" device), into the
`semantical.radionext?0` & co. inputs that the game's default `controls.sii` already has. If your `controls.sii` *also*
binds the gamepad to the radio (the usual LB + right stick / LB + X layout does), the game would switch the radio as
well while the plugin controls Spotify, and twice when the plugin controls the radio. So these gamepad bindings have to
go — only from the five radio mixes, everything else stays as it is:

```text
radionext  radioprev  radioup  radiodown  radiotoggle
```

`tools/patch_controls.py` does exactly that and nothing else (keyboard bindings stay, the file is otherwise byte for
byte the same). It never changes its input file.

1. Close the game.
2. Find your profile's `controls.sii`:
   `Documents\Euro Truck Simulator 2\steam_profiles\<profile id>\controls.sii`
   (or `profiles\<profile id>\` for a local profile).
3. Make a backup copy of it somewhere outside the game folder.
4. Check and write a patched copy:

   ```text
   python tools\patch_controls.py --check controls.sii
   python tools\patch_controls.py controls.sii controls.gamepad-media.sii
   ```

5. Replace the profile's `controls.sii` with `controls.gamepad-media.sii` (rename it to `controls.sii`).

To undo, put the backup back. The game rewrites `controls.sii` when you change controls in its options, which keeps the
change. Re-binding the radio to the gamepad in the game's options brings the double action back.

> [!NOTE]
> Camera: with the usual layout LB is the game's custom modifier (`cstm_mod_1`), and the look camera is only fed while
> no modifier is held (`j_look_lr_c` / `j_look_ud_c` = `no_cstm_mod`). So the camera stands still during LB + right
> stick. The script warns if your file is different.

Without the patch, set `radio_control=0`: the plugin then only controls the music app (but the game's own LB bindings
still switch the radio at the same time).

## Install

1. Close the game.
2. Copy `EtsNowPlaying.dll` into `...\Euro Truck Simulator 2\bin\win_x64\plugins\`.
3. Prepare `controls.sii` (above).
4. Start the game. The settings file gets the new `[gamepad]` section on the first start:
   `Documents\Euro Truck Simulator 2\EtsNowPlaying\EtsNowPlaying.ini`.

## Settings

Section `[gamepad]` in `EtsNowPlaying.ini` (read at game start):

| Key | Default | What it does |
|---|---|---|
| `enabled` | `0` | Off by default. `1` = on. `0`: no polling, no commands, no input device; the gamepad works as without the plugin |
| `modifier` | `LB` | Button(s) to hold: `A B X Y LB RB BACK START LS RS DPAD_UP DPAD_DOWN DPAD_LEFT DPAD_RIGHT`, several with `+` (`LB+RB`) |
| `play_pause` | `X` | Play/pause button while the modifier is held |
| `controller` | `0` | XInput controller `1`..`4`; `0` = the first one that is connected |
| `poll_hz` | `60` | Polls per second (10..250) |
| `stick_activate` | `65` | Stick travel (%) that triggers a direction |
| `stick_release` | `25` | Stick travel (%) under which the direction ends; must be below `stick_activate` |
| `volume_step` | `5` | Music app volume per step, in % |
| `repeat_delay_ms` | `400` | Volume repeats after holding this long |
| `repeat_interval_ms` | `150` | ...then every this many ms |
| `require_focus` | `1` | Only while the game window is in front |
| `ignore_when_paused` | `1` | Not while the game is paused (menus, loading) |
| `radio_control` | `1` | `0` = never send anything to the game's radio |
| `idle_play_radio` | `1` | Nothing to control at all: play/pause switches the radio on |
| `source_switch` | `1` | Holding `play_pause` switches music app ↔ radio; `0` = off (play/pause on press, as before) |
| `source_switch_hold_ms` | `700` | How long `play_pause` has to be held for the switch (200..5000) |
| `launch_player` | `0` | `1` = switching to a closed Spotify starts it minimized and resumes the last track. Off by default |
| `osd` | `1` | Volume / source panel on the cabin screen |
| `osd_ms` | `2000` | How long it stays |

A complete example is in [`config/EtsNowPlaying.example.ini`](../config/EtsNowPlaying.example.ini).

### How the stick is read

- Only the stronger axis counts: up-and-a-bit-right is "up". An exactly diagonal stick does nothing.
- A direction starts above `stick_activate` and ends only when the whole stick is back under `stick_release`
  (hysteresis), so wobbling around the threshold never fires twice.
- Rolling the stick from one direction to another without passing the middle does nothing.
- A stick or X that is already pushed when LB goes down does nothing until it was let go once (no accidental command
  when you press LB while looking around).
- Unplugging the controller, switching to another window or pausing the game cancels a held combo; afterwards the combo
  has to be started fresh. The controller is found again within a second after plugging it back in.

## Testing in the game

Automatic tests (`build\etsnp_tests.exe`, run by `build-portable.bat`) cover the combo logic, the routing, the radio
button presses, the app matching and the polling loop (reconnecting, shutting down). They do not start the game. Check
these in the game, with `Documents\Euro Truck Simulator 2\EtsNowPlaying\diag.log` open (lines `GAMEPAD`, `VOLUME`,
`RADIO-INPUT`):

1. Start: the log has `GAMEPAD started` and, in the game console, `radio input device registered`.
2. Spotify playing, radio off: LB + right/left skips one track per push, also when held. LB + up/down changes Spotify's
   entry in the Windows volume mixer by 5 % and the panel shows the level for 2 s. LB + X pauses and resumes.
3. Radio on: LB + right/left changes the station once per push, LB + up/down the radio volume, LB + X switches the
   radio off; LB + X again switches it on. Spotify is not touched meanwhile (`GAMEPAD ... -> radio` in the log).
4. Without LB: right stick moves the camera, X still does lights, nothing in the log.
5. LB held + right stick: the camera does not move.
6. Alt+Tab to another window: combos do nothing.
7. Pull the controller out and back in: `disconnected` / `connected` in the log, combos work again.
8. `enabled=0`: `GAMEPAD off` in the log, nothing reacts.
9. Spotify playing: hold LB + X for about a second. Spotify pauses, the radio starts, the panel shows
   **Source → RADIO**, LB + right now changes the station. No play/pause when X is let go.
10. Radio playing: hold LB + X again. The radio stops, Spotify resumes, **Source → SPOTIFY**. Never both audible.
11. Short LB + X still pauses/resumes, on release. Holding X for 5 s switches only once.
12. Close Spotify, radio on, hold LB + X: **Starting SPOTIFY**; within about 10 s the radio stops and Spotify plays
    its last track, the game stays in front (`PLAYER launched` in the log). With `launch_player=0`: **Not available**,
    the radio keeps playing.

## Limitations

- The radio volume step is the game's own; the plugin can only press its radio volume control. Whether the game
  changes the volume once per press (expected) or keeps changing it while held has to be checked in the game.
- The music app must have played sound at least once since it started, otherwise Windows has no volume mixer entry
  for it ("Volume not available").
- Browser players are matched by the browser's name; this changes the volume of the whole browser.
- Steam Input: if Steam Input is enabled for the controller, the game may see a different controller layout; the plugin
  still reads XInput directly.
