# Gamepad media control

Control the music with an XInput gamepad while driving: volume, previous/next and play/pause for the game's radio or
your music app (Spotify by default), and a switch between the two. No extra program is needed: the plugin reads the
controller itself, and the game keeps reading it as before.

The feature is **off by default**. Nothing changes for you until you turn it on (see [Quick start](#quick-start)).

| Hold **LB** and | Does |
|---|---|
| right stick **up** | volume up (repeats while held: after 400 ms, then every 150 ms) |
| right stick **down** | volume down (repeats the same way) |
| right stick **left** | previous track / previous radio station (once per push) |
| right stick **right** | next track / next radio station (once per push) |
| **X**, short press | play/pause, or radio on/off (counts when X is let go) |
| **X**, held for 0.7 s | switch between the music app and the radio (once per hold) |

Without LB the gamepad works exactly as before. The buttons, thresholds and timings can be changed in the
[settings](#settings).

## Quick start

1. Install the plugin as described in the [README](../README.md) (copy `EtsNowPlaying.dll` into the game's
   `bin\win_x64\plugins\` folder) and start the game once, so that the settings file is created:
   `Documents\Euro Truck Simulator 2\EtsNowPlaying\EtsNowPlaying.ini`
   (`Documents\American Truck Simulator\EtsNowPlaying\` for ATS).
2. Close the game. In the settings file, section `[gamepad]`, set `enabled=1`.
3. If your game controls bind the gamepad to the radio, remove those bindings: see
   [Avoid double radio reactions](#avoid-double-radio-reactions). Otherwise the game switches the radio too.
4. Start the game, hold LB and push the right stick.

To switch the feature off again, set `enabled=0` and restart the game.

## Which source is controlled

The same one the cabin screen shows, and only that one:

1. **The game's radio** while it plays (and for a moment while it switches stations).
2. Otherwise **the music app** (`app_filter`, Spotify by default) whose track is on the screen, whether it plays or
   is paused. So with the radio off and Spotify paused, LB + X resumes Spotify.
3. The screen shows "Nothing playing" (no radio, no music app): LB + X switches the radio on (`idle_play_radio=1`);
   the other combos do nothing and the screen shows "Volume not available".

Switching is automatic: switch the radio on and the combos go to the radio, switch it off and they go back to the
music app.

The volume of the music app is the app's own entry in the Windows volume mixer (Core Audio): never the system volume
and never the game's volume. The radio volume is the game's own radio volume (the same as its radio volume keys). A
small panel on the cabin screen shows the volume for 2 seconds (`osd_ms`); for the radio it only shows the direction,
because the game does not tell its radio volume.

### Switching the source by hand (LB + hold X)

Hold LB and keep X down for `source_switch_hold_ms` (700 ms): the plugin switches between the music app and the radio,
once, however long X stays down. A short press stays play/pause and counts when X is let go, so a long hold never also
pauses. Letting go of LB before X cancels the press: nothing happens.

- **Music app → radio:** the app is paused (if it plays), then the radio is switched on. The screen shows the radio as
  soon as the stream connects; the combos go to the radio right away.
- **Radio → music app:** the radio is switched off, and once it is off the app is resumed, so the two never play at
  the same time. The combos go to the app right away.
- A panel on the cabin screen shows **Source / RADIO** or **Source / SPOTIFY** for `osd_ms`.

The state of the radio and of the app arrives with a delay, so a switch waits for it to confirm (radio: up to 8 s, app:
5 s). Meanwhile another hold and a short X are ignored, so no command goes out twice. If the switch does not happen,
the plugin keeps the previous source and the panel says **Not available**:

| Situation | What happens |
|---|---|
| Music app closed (no media session) | the radio keeps playing ("Not available"), or Spotify is started with `launch_player=1` |
| `radio_control=0`, or the game did not take the input device | nothing is switched ("Not available") |
| Radio does not start within 8 s | the app is resumed if it was playing before |
| Radio does not go off within 5 s | the app is not started, the radio keeps playing |
| App does not start within 5 s | the radio is switched back on |

`source_switch=0` turns the hold off: X then fires play/pause as soon as it is pressed.

### Starting a closed Spotify (`launch_player`, off by default)

With `launch_player=1`, switching from the radio to Spotify while Spotify is not running starts it in the background
(`--minimized`; the desktop version from `%APPDATA%\Spotify`, or the Microsoft Store version). The panel shows
**Starting / SPOTIFY**. The radio keeps playing, and the combos keep controlling it, until Spotify's media session shows
up (usually a few seconds; Spotify normally comes back paused on its last track). Then the radio goes off and Spotify
plays.

- Spotify does not show up within 20 s, or cannot be started: the radio keeps playing, **Not available**.
- If a Spotify window comes to the front anyway (first start, sign-in screen), the plugin minimizes it and gives the
  game window the focus back. This works for 15 s after the launch. In exclusive fullscreen this may flicker once.
- If Spotify starts without a track to resume (new install, signed out), Play does nothing and the radio comes back on.
- Only Spotify can be started, and only from its usual install locations; no path from the settings is ever run. With
  another `app_filter` the switch says **Not available**.

## Avoid double radio reactions

The plugin sends radio commands through its own input device (a "semantical" device of the SCS input SDK) to the
`semantical.radionext?0`, `semantical.radioprev?0`, … inputs that the game's `controls.sii` already has. If your controls *also* bind the
gamepad to the radio, for example LB + right stick for the stations and LB + X for radio on/off, the game switches the
radio as well while the plugin controls Spotify, and twice when the plugin controls the radio.

So the gamepad bindings of these five radio controls have to go. Keyboard keys and everything else stay:

| Mix in `controls.sii` | Control |
|---|---|
| `radiotoggle` | radio on/off |
| `radionext` / `radioprev` | next / previous station |
| `radioup` / `radiodown` | radio volume up / down |

If you never bound the gamepad to the radio, there is nothing to do.

### Option A: in the game (no tools needed)

1. In the game, open **Options → Controls** and find the radio controls (radio on/off, next/previous station, radio
   volume up/down; the names depend on the game language and version).
2. Remove the gamepad binding from each of them. Keep the keyboard keys.
3. Leave the game normally, so that it saves `controls.sii`.

Clearing the bindings in the game's menu should give the same result as option B, but this has not been tested with
this plugin yet. If the radio still reacts twice, use option B or check the file as described in
[Troubleshooting](#troubleshooting).

### Option B: `tools/patch_controls.py` (needs Python 3)

The script removes the joystick bindings (`joy.`, `joy2.`, …: gamepads, wheels and other controllers) from exactly
these five mixes and keeps the rest of the file byte for byte.

1. Close the game (it writes `controls.sii` when it exits).
2. Find your profile's file: `Documents\Euro Truck Simulator 2\steam_profiles\<profile id>\controls.sii`
   (`profiles\<profile id>\` for a local profile; `Documents\American Truck Simulator\…` for ATS).
3. See what would change, then patch the file in place. The original is copied to
   `controls.sii.bak-<date>-<time>` first:

   ```text
   python patch_controls.py --check controls.sii
   python patch_controls.py --in-place controls.sii
   ```

   With a wheel and a gamepad, keep the wheel's radio buttons by naming the gamepad only, e.g. `--devices joy`
   (which controller is `joy`, `joy2`, … depends on the order the game found them; the script prints what it removes).
   To write a separate file instead: `python patch_controls.py controls.sii controls.new.sii`.

To undo, put the backup back (rename it to `controls.sii`) or bind the radio again in the game's options.

> [!NOTE]
> Camera: in many layouts LB is the game's custom modifier (`cstm_mod_1`), and the look camera only moves while no
> modifier is held (`j_look_lr_c` / `j_look_ud_c` = `no_cstm_mod`), so the camera stands still during LB + right stick.
> If LB is not a modifier in your layout, LB + right stick may also move the camera, and LB alone keeps its own game
> action. Choose another `modifier` in that case. The script prints a hint when your file differs from this layout.

Without removing the bindings you can also set `radio_control=0`: the plugin then never sends anything to the radio
(but the game's own gamepad bindings keep switching it).

## Enable, disable, uninstall

- **Enable:** `[gamepad] enabled=1`, restart the game.
- **Disable:** `[gamepad] enabled=0`, restart the game. The plugin then does not read the controller, sends no command
  and registers no input device: the game behaves as without this feature.
- **Uninstall the plugin:** close the game and delete `EtsNowPlaying.dll` from `bin\win_x64\plugins\`. Optionally delete
  `Documents\Euro Truck Simulator 2\EtsNowPlaying\` (settings, log, cached pictures).
- **Restore your radio bindings:** put back the `controls.sii.bak-…` copy, or bind the radio again in the game's
  options.

## Settings

Section `[gamepad]` in `EtsNowPlaying.ini` (read at game start). Missing keys are added with their default value.

| Key | Default | What it does |
|---|---|---|
| `enabled` | `0` | `1` = on. `0`: no polling, no commands, no input device; the gamepad works as without the plugin |
| `modifier` | `LB` | Button(s) to hold: `A B X Y LB RB BACK START LS RS DPAD_UP DPAD_DOWN DPAD_LEFT DPAD_RIGHT`, several with `+` (`LB+RB`) |
| `play_pause` | `X` | Play/pause button while the modifier is held |
| `controller` | `0` | XInput controller `1`..`4`; `0` = the first one that is connected |
| `poll_hz` | `60` | Polls per second (10..250) |
| `stick_activate` | `65` | Stick travel (%) that triggers a direction |
| `stick_release` | `25` | Stick travel (%) under which the direction ends; must be below `stick_activate` |
| `volume_step` | `5` | Music app volume per step, in % |
| `repeat_delay_ms` | `400` | Delay before the volume starts repeating |
| `repeat_interval_ms` | `150` | Interval between the repeats |
| `require_focus` | `1` | Only while the game window is in front |
| `ignore_when_paused` | `1` | Not while the game is paused (menus, loading) |
| `radio_control` | `1` | `0` = never send anything to the game's radio (and register no input device) |
| `idle_play_radio` | `1` | Nothing to control at all: play/pause switches the radio on |
| `source_switch` | `1` | Holding `play_pause` switches music app ↔ radio; `0` = off (play/pause on press) |
| `source_switch_hold_ms` | `700` | How long `play_pause` has to be held for the switch (200..5000) |
| `launch_player` | `0` | `1` = switching to a closed Spotify starts it minimized and resumes the last track |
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

## Compatibility

| | Status |
|---|---|
| Euro Truck Simulator 2 1.62.3.3s, Windows 11 | tested in the game |
| Flydigi Direwolf 4 in XInput mode | tested in the game |
| Spotify (Microsoft Store version), including `launch_player` | tested in the game |
| Other XInput controllers (Xbox and compatible) | expected to work (same XInput interface), not tested |
| PlayStation, Switch and other DirectInput controllers | not read directly; only through a tool that presents them as XInput (e.g. Steam Input), not tested |
| American Truck Simulator | same SDK and settings layout, not tested |
| Spotify desktop installer version for `launch_player` | not tested |
| Other music apps (volume, previous/next, play/pause) | through the same Windows interfaces, not tested |

## Troubleshooting

Open `Documents\Euro Truck Simulator 2\EtsNowPlaying\diag.log` (lines starting with `GAMEPAD`, `VOLUME`,
`RADIO-INPUT`, `PLAYER`).

| Symptom | Check |
|---|---|
| Nothing reacts | `SETTINGS gamepad enabled=1` and `GAMEPAD started` in the log; the game window must be in front and not paused |
| `GAMEPAD no controller` | the controller is not in XInput mode, or `controller=` names an empty slot |
| The radio reacts while Spotify is controlled | the log shows `-> player` and no `RADIO-INPUT press`: the game's own gamepad binding switches the radio, see [Avoid double radio reactions](#avoid-double-radio-reactions) |
| The radio does not react to the gamepad | the game console must show `[EtsNowPlaying] radio input device registered`; the five radio mixes in `controls.sii` must contain `semantical.<mix>?0` (`python patch_controls.py --check` adds it where it is missing) |
| "Volume not available" for the music app | the app has to play sound once after it started, so that Windows creates its volume mixer entry |

## Testing in the game

Automatic tests (`etsnp_tests.exe`, run with `ctest`) cover the combo logic, the routing, the source switch, the radio
button presses, the app matching and the polling loop (reconnecting, shutting down). They do not start the game. Check
these in the game, with `diag.log` open:

1. Start with `enabled=1`: the log has `GAMEPAD started`, the game console `radio input device registered`.
2. Spotify playing, radio off: LB + right/left skips one track per push, also when held. LB + up/down changes Spotify's
   entry in the Windows volume mixer by 5 % and the panel shows the level for 2 s. Short LB + X pauses and resumes.
3. Radio on: LB + right/left changes the station once per push, LB + up/down the radio volume, short LB + X switches
   the radio off; again switches it on. Spotify is not touched meanwhile (`-> radio` in the log).
4. Without LB: the right stick and X do what the game has bound to them; nothing in the log.
5. Alt+Tab to another window, or the pause menu: combos do nothing.
6. Pull the controller out and back in: `disconnected` / `connected` in the log, combos work again.
7. Spotify playing: hold LB + X for about a second. Spotify pauses, the radio starts, the panel shows
   **Source / RADIO**, LB + right now changes the station. No play/pause when X is let go.
8. Radio playing: hold LB + X again. The radio stops, Spotify resumes, **Source / SPOTIFY**. Never both audible.
9. Holding X for 5 s switches only once.
10. With `launch_player=1`: close Spotify completely, radio on, hold LB + X: **Starting / SPOTIFY**, then the radio
    stops and Spotify plays its last track, the game stays in front (`PLAYER launched` in the log).
11. `enabled=0`: `GAMEPAD off` in the log, `gamepad radio control off: no input device` in the game console, nothing
    reacts.

## Limitations

- The radio volume step is the game's own; the plugin can only press the game's radio volume control.
- The music app must have played sound at least once since it started, otherwise Windows has no volume mixer entry for
  it ("Volume not available").
- Browser players are matched by the browser's name; this changes the volume of the whole browser.
- Settings are read when the game starts; changes need a restart.
