#pragma once

#include "gamepad_logic.h"

namespace ep {

// Which player a gamepad command goes to. It follows what the cabin screen shows (see Renderer::Frame): the game's radio
// while it plays (or switches stations), otherwise the Windows media player. Only one of them is ever controlled.
enum class MediaTarget { None, Player, Radio };
const char* MediaTargetName(MediaTarget t);

struct SourceState {
    bool radioActive = false;    // the radio stream delivers data
    bool radioHolding = false;   // the stream just closed (station switch), the screen still shows the radio
    bool playerSession = false;  // a Windows media session of the wanted app exists (playing or paused)
    bool playerPlaying = false;
};

struct RouterOptions {
    bool radioControl = true;    // commands may go to the game's radio at all
    bool idlePlayRadio = true;   // nothing at all to control: play/pause switches the radio on
};

class MediaRouter {
public:
    explicit MediaRouter(const RouterOptions& opt = RouterOptions{}) : opt_(opt) {}
    void SetOptions(const RouterOptions& opt) { opt_ = opt; }

    // Called regularly with the current state: remembers which source played last, so that play/pause after switching the
    // radio off switches it on again instead of starting a paused player in the background.
    void Observe(const SourceState& s);

    MediaTarget Route(const SourceState& s, PadAction action) const;

    MediaTarget LastPlayed() const { return last_; }

private:
    RouterOptions opt_;
    MediaTarget last_ = MediaTarget::None;
};

}  // namespace ep
