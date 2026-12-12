#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace ep {

// Gamepad media combos, independent of XInput and of the game so that it can be tested on its own.
//
//   modifier (LB) + right stick up/down    -> volume up/down, repeated while held
//   modifier (LB) + right stick left/right -> previous/next, once per push
//   modifier (LB) + play button (X)        -> play/pause, once per press
//   modifier (LB) + play button held       -> switch the source (player <-> radio), once per hold
//
// With the source switch on, play/pause fires when X is let go before `switchHoldMs`; reaching `switchHoldMs` fires the
// switch at once and the release does nothing. Letting go of the modifier first cancels the press.
//
// The stick uses a hysteresis: a direction is taken when the dominant axis passes `activate`, and it is only let go
// when the whole stick is back under `release`. Only the dominant axis counts, so a diagonal push never fires two
// commands. A combo has to be started fresh: a stick (or play button) that is already pushed when the modifier goes down
// does nothing until it was let go once.

enum class PadAction { None, VolumeUp, VolumeDown, Previous, Next, PlayPause, SwitchSource };
const char* PadActionName(PadAction a);

// XInput button bits (same values as XINPUT_GAMEPAD_*), so this header does not need <xinput.h>.
namespace pad {
constexpr uint16_t kDpadUp = 0x0001, kDpadDown = 0x0002, kDpadLeft = 0x0004, kDpadRight = 0x0008;
constexpr uint16_t kStart = 0x0010, kBack = 0x0020, kLeftThumb = 0x0040, kRightThumb = 0x0080;
constexpr uint16_t kLeftShoulder = 0x0100, kRightShoulder = 0x0200;
constexpr uint16_t kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000;
}  // namespace pad

// "LB", "rb", "X", "start", "dpad_up", ... -> button bit, 0 if unknown. Several buttons: "LB+RB".
uint16_t ParsePadButtons(const std::string& text);
std::string PadButtonsName(uint16_t mask);

struct PadConfig {
    uint16_t modifier = pad::kLeftShoulder;
    uint16_t playButton = pad::kX;
    float activate = 0.65f;      // 0..1 of the full stick travel
    float release = 0.25f;       // must be below `activate`
    uint32_t repeatDelayMs = 400;
    uint32_t repeatIntervalMs = 150;
    bool sourceSwitch = true;    // long press of the play button switches the source
    uint32_t switchHoldMs = 700;

    // Clamps the values into a usable range (release < activate, intervals not zero, ...).
    void Sanitize();
};

struct PadSample {
    uint64_t timeMs = 0;
    bool connected = false;
    bool allowed = true;  // false: the game window is not in front / the game is paused / the feature is off
    uint16_t buttons = 0;
    float rx = 0, ry = 0;  // right stick, -1..1, +y = up
};

// The stick reading -1..1 for a raw XInput value (-32768..32767).
float NormalizeThumb(int16_t raw);

class PadLogic {
public:
    explicit PadLogic(const PadConfig& cfg = PadConfig{});
    void SetConfig(const PadConfig& cfg);
    const PadConfig& Config() const { return cfg_; }

    // Feeds one poll and returns the actions it causes (usually none, at most a couple).
    std::vector<PadAction> Update(const PadSample& s);
    // Forgets everything (disconnect, focus loss, shutdown). The next combo has to start fresh.
    void Reset();

    enum class Dir { None, Up, Down, Left, Right };
    Dir Latched() const { return dir_; }
    bool ComboActive() const { return active_; }

private:
    Dir DominantDir(float x, float y, float threshold) const;

    PadConfig cfg_;
    bool active_ = false;      // modifier held while allowed and connected
    bool stickArmed_ = false;  // the stick was centered at some point since the modifier went down
    bool playDown_ = false;    // the play button was down at the last poll (taken over when the modifier goes down)
    bool playPressed_ = false; // a press of the play button started while the combo was active
    bool playHeldOut_ = false; // ...and it already fired the source switch
    uint64_t playSinceMs_ = 0;
    Dir dir_ = Dir::None;
    uint64_t nextRepeatMs_ = 0;
};

}  // namespace ep
