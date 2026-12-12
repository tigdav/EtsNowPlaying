#include "gamepad_logic.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace ep {

const char* PadActionName(PadAction a) {
    switch (a) {
        case PadAction::VolumeUp: return "volume_up";
        case PadAction::VolumeDown: return "volume_down";
        case PadAction::Previous: return "previous";
        case PadAction::Next: return "next";
        case PadAction::PlayPause: return "play_pause";
        case PadAction::SwitchSource: return "switch_source";
        default: return "none";
    }
}

namespace {

struct ButtonName {
    const char* name;
    uint16_t bit;
};

constexpr ButtonName kNames[] = {
    {"a", pad::kA},
    {"b", pad::kB},
    {"x", pad::kX},
    {"y", pad::kY},
    {"lb", pad::kLeftShoulder},
    {"rb", pad::kRightShoulder},
    {"back", pad::kBack},
    {"start", pad::kStart},
    {"ls", pad::kLeftThumb},
    {"rs", pad::kRightThumb},
    {"dpad_up", pad::kDpadUp},
    {"dpad_down", pad::kDpadDown},
    {"dpad_left", pad::kDpadLeft},
    {"dpad_right", pad::kDpadRight},
};

// Accepted spellings besides the ones above.
constexpr ButtonName kAliases[] = {
    {"view", pad::kBack},
    {"menu", pad::kStart},
    {"l1", pad::kLeftShoulder},
    {"r1", pad::kRightShoulder},
    {"l3", pad::kLeftThumb},
    {"r3", pad::kRightThumb},
};

std::string Clean(const std::string& s) {
    std::string out;
    for (unsigned char c : s) {
        if (std::isspace(c)) continue;
        out.push_back(static_cast<char>(std::tolower(c)));
    }
    return out;
}

}  // namespace

uint16_t ParsePadButtons(const std::string& text) {
    const std::string s = Clean(text);
    if (s.empty()) return 0;
    uint16_t mask = 0;
    size_t start = 0;
    while (start <= s.size()) {
        size_t end = s.find('+', start);
        if (end == std::string::npos) end = s.size();
        const std::string part = s.substr(start, end - start);
        uint16_t bit = 0;
        for (const ButtonName& b : kNames)
            if (part == b.name) bit = b.bit;
        for (const ButtonName& b : kAliases)
            if (part == b.name) bit = b.bit;
        if (!bit) return 0;  // one unknown name makes the whole setting invalid
        mask |= bit;
        start = end + 1;
    }
    return mask;
}

std::string PadButtonsName(uint16_t mask) {
    std::string out;
    for (const ButtonName& b : kNames) {
        if (!(mask & b.bit)) continue;
        if (!out.empty()) out += "+";
        for (const char* p = b.name; *p; ++p) out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(*p))));
    }
    return out;
}

void PadConfig::Sanitize() {
    if (modifier == 0) modifier = pad::kLeftShoulder;
    if (playButton == 0 || (playButton & modifier)) playButton = (modifier & pad::kX) ? pad::kY : pad::kX;
    if (!std::isfinite(activate)) activate = 0.65f;
    if (!std::isfinite(release)) release = 0.25f;
    activate = std::clamp(activate, 0.10f, 0.98f);
    release = std::clamp(release, 0.02f, 0.95f);
    if (release >= activate) release = activate * 0.5f;
    repeatDelayMs = std::clamp<uint32_t>(repeatDelayMs, 50, 5000);
    repeatIntervalMs = std::clamp<uint32_t>(repeatIntervalMs, 30, 5000);
    switchHoldMs = std::clamp<uint32_t>(switchHoldMs, 200, 5000);
}

float NormalizeThumb(int16_t raw) {
    const float v = raw < 0 ? raw / 32768.0f : raw / 32767.0f;
    return std::clamp(v, -1.0f, 1.0f);
}

PadLogic::PadLogic(const PadConfig& cfg) { SetConfig(cfg); }

void PadLogic::SetConfig(const PadConfig& cfg) {
    cfg_ = cfg;
    cfg_.Sanitize();
    Reset();
}

void PadLogic::Reset() {
    active_ = false;
    stickArmed_ = false;
    playDown_ = false;
    playPressed_ = false;  // a press in progress is cancelled: neither play/pause nor a switch follows
    playHeldOut_ = false;
    playSinceMs_ = 0;
    dir_ = Dir::None;
    nextRepeatMs_ = 0;
}

PadLogic::Dir PadLogic::DominantDir(float x, float y, float threshold) const {
    const float ax = std::fabs(x), ay = std::fabs(y);
    if (std::max(ax, ay) < threshold) return Dir::None;
    if (ax > ay) return x > 0 ? Dir::Right : Dir::Left;
    if (ay > ax) return y > 0 ? Dir::Up : Dir::Down;
    return Dir::None;  // exactly diagonal: ambiguous, wait for one axis to win
}

std::vector<PadAction> PadLogic::Update(const PadSample& s) {
    std::vector<PadAction> out;
    const bool modifierDown = (s.buttons & cfg_.modifier) == cfg_.modifier;
    const bool playNow = (s.buttons & cfg_.playButton) == cfg_.playButton;
    const float x = std::isfinite(s.rx) ? std::clamp(s.rx, -1.0f, 1.0f) : 0.0f;
    const float y = std::isfinite(s.ry) ? std::clamp(s.ry, -1.0f, 1.0f) : 0.0f;
    const float magnitude = std::max(std::fabs(x), std::fabs(y));

    if (!(s.connected && s.allowed && modifierDown)) {
        Reset();
        return out;
    }
    if (!active_) {
        // The modifier just went down: whatever is already pushed does not count.
        active_ = true;
        stickArmed_ = magnitude < cfg_.release;
        playDown_ = playNow;
        dir_ = Dir::None;
    }

    if (!cfg_.sourceSwitch) {
        if (playNow && !playDown_) out.push_back(PadAction::PlayPause);  // at once, as before
    } else {
        if (playNow && !playDown_) {
            playPressed_ = true;
            playHeldOut_ = false;
            playSinceMs_ = s.timeMs;
        }
        if (playNow && playPressed_ && !playHeldOut_ && s.timeMs - playSinceMs_ >= cfg_.switchHoldMs) {
            playHeldOut_ = true;  // once per hold, however long it lasts
            out.push_back(PadAction::SwitchSource);
        }
        if (!playNow && playPressed_) {
            if (!playHeldOut_) out.push_back(PadAction::PlayPause);  // a short press counts when it is let go
            playPressed_ = false;
            playHeldOut_ = false;
        }
    }
    playDown_ = playNow;

    if (!stickArmed_) {
        if (magnitude < cfg_.release) stickArmed_ = true;
        return out;
    }

    if (dir_ == Dir::None) {
        const Dir d = DominantDir(x, y, cfg_.activate);
        if (d == Dir::None) return out;
        dir_ = d;
        switch (d) {
            case Dir::Up: out.push_back(PadAction::VolumeUp); break;
            case Dir::Down: out.push_back(PadAction::VolumeDown); break;
            case Dir::Left: out.push_back(PadAction::Previous); break;
            case Dir::Right: out.push_back(PadAction::Next); break;
            default: break;
        }
        nextRepeatMs_ = s.timeMs + cfg_.repeatDelayMs;
        return out;
    }

    if (magnitude < cfg_.release) {
        dir_ = Dir::None;  // back in the middle: the next push is a new command
        return out;
    }
    // Volume repeats while the stick stays on the same side. Track skipping never repeats.
    if ((dir_ == Dir::Up || dir_ == Dir::Down) && DominantDir(x, y, cfg_.release) == dir_ && s.timeMs >= nextRepeatMs_) {
        out.push_back(dir_ == Dir::Up ? PadAction::VolumeUp : PadAction::VolumeDown);
        nextRepeatMs_ += cfg_.repeatIntervalMs;
        if (nextRepeatMs_ <= s.timeMs) nextRepeatMs_ = s.timeMs + cfg_.repeatIntervalMs;  // a stalled poll does not burst
    }
    return out;
}

}  // namespace ep
