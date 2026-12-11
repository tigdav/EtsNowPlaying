#include "media_router.h"

namespace ep {

const char* MediaTargetName(MediaTarget t) {
    switch (t) {
        case MediaTarget::Player: return "player";
        case MediaTarget::Radio: return "radio";
        default: return "none";
    }
}

void MediaRouter::Observe(const SourceState& s) {
    if (s.radioActive) last_ = MediaTarget::Radio;
    else if (s.playerPlaying && !s.radioHolding) last_ = MediaTarget::Player;
}

MediaTarget MediaRouter::Route(const SourceState& s, PadAction action) const {
    if (action == PadAction::None) return MediaTarget::None;
    const MediaTarget radio = opt_.radioControl ? MediaTarget::Radio : MediaTarget::None;

    // 1. What is audible and on the screen wins. The radio comes first, like on the screen.
    if (s.radioActive || s.radioHolding) return radio;
    if (s.playerPlaying) return MediaTarget::Player;

    // 2. Nothing plays: the source that played last (radio switched off -> switch it on again; player paused -> resume).
    if (last_ == MediaTarget::Radio && opt_.radioControl) return MediaTarget::Radio;
    if (s.playerSession) return MediaTarget::Player;

    // 3. Nothing at all: only play/pause does something, it switches the game's radio on.
    if (action == PadAction::PlayPause && opt_.idlePlayRadio) return radio;
    return MediaTarget::None;
}

}  // namespace ep
