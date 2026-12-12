#include "gamepad_logic.h"
#include "test.h"

#include <limits>

using namespace ep;

namespace {

constexpr uint16_t LB = pad::kLeftShoulder, X = pad::kX;

// Feeds polls at 60 Hz and collects every action.
struct Pad {
    PadLogic logic;
    uint64_t now = 1000;
    std::vector<PadAction> actions;

    explicit Pad(PadConfig cfg = PadConfig{}) : logic(cfg) {}

    std::vector<PadAction> Poll(uint16_t buttons, float rx = 0, float ry = 0, bool connected = true, bool allowed = true) {
        PadSample s;
        s.timeMs = now;
        s.connected = connected;
        s.allowed = allowed;
        s.buttons = buttons;
        s.rx = rx;
        s.ry = ry;
        auto out = logic.Update(s);
        actions.insert(actions.end(), out.begin(), out.end());
        now += 16;
        return out;
    }
    // Keeps the same input for `ms` milliseconds.
    void Hold(uint64_t ms, uint16_t buttons, float rx = 0, float ry = 0, bool connected = true, bool allowed = true) {
        const uint64_t end = now + ms;
        while (now < end) Poll(buttons, rx, ry, connected, allowed);
    }
    int Count(PadAction a) const {
        int n = 0;
        for (PadAction x : actions) n += x == a;
        return n;
    }
};

}  // namespace

TEST(parse_buttons) {
    CHECK_EQ(ParsePadButtons("LB"), LB);
    CHECK_EQ(ParsePadButtons(" lb "), LB);
    CHECK_EQ(ParsePadButtons("X"), X);
    CHECK_EQ(ParsePadButtons("LB+RB"), static_cast<uint16_t>(LB | pad::kRightShoulder));
    CHECK_EQ(ParsePadButtons("view"), pad::kBack);
    CHECK_EQ(ParsePadButtons("dpad_up"), pad::kDpadUp);
    CHECK_EQ(ParsePadButtons(""), 0);
    CHECK_EQ(ParsePadButtons("LT"), 0);       // triggers are axes, not buttons
    CHECK_EQ(ParsePadButtons("LB+bogus"), 0);  // one bad name invalidates the setting
    CHECK_EQ(ParsePadButtons("LB+"), 0);
    CHECK_EQ(PadButtonsName(LB | pad::kRightShoulder), std::string("LB+RB"));
}

TEST(config_sanitize) {
    PadConfig c;
    c.activate = 0.2f;
    c.release = 0.5f;  // above activate: would never let go
    c.repeatIntervalMs = 0;
    c.modifier = 0;
    c.playButton = LB;
    c.Sanitize();
    CHECK(c.release < c.activate);
    CHECK(c.repeatIntervalMs >= 30);
    CHECK_EQ(c.modifier, LB);
    CHECK_EQ(c.playButton, X);  // may not be the modifier itself
}

TEST(normalize_thumb) {
    CHECK_EQ(NormalizeThumb(0), 0.0f);
    CHECK_EQ(NormalizeThumb(32767), 1.0f);
    CHECK_EQ(NormalizeThumb(-32768), -1.0f);
    CHECK(NormalizeThumb(16384) > 0.49f && NormalizeThumb(16384) < 0.51f);
}

TEST(no_modifier_no_actions) {
    Pad p;
    p.Hold(500, 0, 1.0f, 0);   // stick right without LB: camera, not a track skip
    p.Hold(500, 0, 0, 1.0f);
    p.Hold(100, X);            // X alone: the game's own X action
    CHECK(p.actions.empty());
}

TEST(next_fires_once_per_push) {
    Pad p;
    p.Hold(100, LB);
    p.Hold(2000, LB, 1.0f, 0);  // held for two seconds: still only one skip
    CHECK_EQ(p.Count(PadAction::Next), 1);
    p.Hold(100, LB, 0, 0);
    p.Hold(100, LB, 1.0f, 0);
    CHECK_EQ(p.Count(PadAction::Next), 2);
    CHECK_EQ(p.actions.size(), static_cast<size_t>(2));
}

TEST(previous_fires_once) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(1000, LB, -0.9f, 0);
    CHECK_EQ(p.Count(PadAction::Previous), 1);
    CHECK_EQ(p.actions.size(), static_cast<size_t>(1));
}

TEST(threshold_and_hysteresis) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(300, LB, 0.60f, 0);  // below 65 %: nothing
    CHECK(p.actions.empty());
    p.Hold(50, LB, 0.70f, 0);
    CHECK_EQ(p.Count(PadAction::Next), 1);
    // Wobbling between 30 % and 70 % never goes under the 25 % release: no second skip.
    for (int i = 0; i < 20; ++i) {
        p.Poll(LB, 0.30f, 0);
        p.Poll(LB, 0.70f, 0);
    }
    CHECK_EQ(p.Count(PadAction::Next), 1);
    p.Poll(LB, 0.20f, 0);  // released
    p.Poll(LB, 0.70f, 0);
    CHECK_EQ(p.Count(PadAction::Next), 2);
}

TEST(volume_repeat_timing) {
    Pad p;
    p.Hold(50, LB);
    const uint64_t start = p.now;
    p.Poll(LB, 0, 1.0f);
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);  // at once
    p.Hold(380, LB, 0, 1.0f);                    // < 400 ms: no repeat yet
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    // Up to 1000 ms after the push: repeats at 400, 550, 700, 850, 1000 -> 6 in total (±1 for the 16 ms poll grid).
    while (p.now < start + 1000) p.Poll(LB, 0, 1.0f);
    const int n = p.Count(PadAction::VolumeUp);
    CHECK(n >= 5 && n <= 6);
    CHECK_EQ(p.Count(PadAction::VolumeDown), 0);
}

TEST(volume_down) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(100, LB, 0, -1.0f);
    CHECK_EQ(p.Count(PadAction::VolumeDown), 1);
    CHECK_EQ(p.Count(PadAction::VolumeUp), 0);
}

TEST(dominant_axis_only) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(200, LB, 0.70f, 0.90f);  // up and a bit right: volume only
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    CHECK_EQ(p.Count(PadAction::Next), 0);
    p.Hold(50, LB, 0, 0);
    p.Hold(200, LB, 0.95f, -0.70f);  // right and a bit down: next only
    CHECK_EQ(p.Count(PadAction::Next), 1);
    CHECK_EQ(p.Count(PadAction::VolumeDown), 0);
}

TEST(direction_change_without_center_does_nothing) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(100, LB, 0, 1.0f);  // volume up
    p.Hold(600, LB, 1.0f, 0);  // rolled over to the right without going through the middle
    CHECK_EQ(p.Count(PadAction::Next), 0);
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);  // and the volume repeat stopped as well
}

TEST(exact_diagonal_is_ignored) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(200, LB, 0.8f, 0.8f);
    CHECK(p.actions.empty());
}

TEST(play_pause_fires_on_release_of_short_press) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(200, LB | X);  // pressed, still held: nothing yet
    CHECK_EQ(p.Count(PadAction::PlayPause), 0);
    p.Poll(LB);           // let go: play/pause
    CHECK_EQ(p.Count(PadAction::PlayPause), 1);
    p.Hold(50, LB);
    p.Hold(50, LB | X);
    p.Poll(LB);
    CHECK_EQ(p.Count(PadAction::PlayPause), 2);
    CHECK_EQ(p.Count(PadAction::SwitchSource), 0);
}

TEST(long_hold_switches_once_without_play_pause) {
    Pad p;
    p.Hold(50, LB);
    const uint64_t start = p.now;
    p.Hold(680, LB | X);  // just under 700 ms
    CHECK_EQ(p.Count(PadAction::SwitchSource), 0);
    while (p.now < start + 720) p.Poll(LB | X);
    CHECK_EQ(p.Count(PadAction::SwitchSource), 1);  // at 700 ms, while still held
    p.Hold(5000, LB | X);                           // however long it is held: once
    CHECK_EQ(p.Count(PadAction::SwitchSource), 1);
    p.Poll(LB);                                     // the release after a switch is not a play/pause
    CHECK_EQ(p.Count(PadAction::PlayPause), 0);
    CHECK_EQ(p.actions.size(), static_cast<size_t>(1));
}

TEST(repeated_switches_need_new_holds) {
    Pad p;
    p.Hold(50, LB);
    for (int i = 0; i < 3; ++i) {
        p.Hold(800, LB | X);
        p.Hold(50, LB);
    }
    CHECK_EQ(p.Count(PadAction::SwitchSource), 3);
    CHECK_EQ(p.Count(PadAction::PlayPause), 0);
}

TEST(releasing_modifier_cancels_the_press) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(300, LB | X);
    p.Hold(100, X);       // LB let go first: cancelled
    p.Hold(100, 0);
    CHECK(p.actions.empty());
    p.Hold(50, LB);
    p.Hold(500, LB | X);
    p.Hold(1000, X);      // cancelled before 700 ms: no switch either
    CHECK(p.actions.empty());
}

TEST(focus_loss_or_disconnect_cancels_the_press) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(300, LB | X);
    p.Hold(1000, LB | X, 0, 0, true, false);  // game window in the background meanwhile
    p.Hold(100, LB, 0, 0, true, true);
    CHECK(p.actions.empty());
    p.Hold(300, LB | X);
    p.Hold(1000, LB | X, 0, 0, false);        // unplugged
    p.Hold(500, LB | X, 0, 0, true);          // back with X still held: no switch, no play/pause
    p.Poll(LB);
    CHECK(p.actions.empty());
}

TEST(switch_hold_time_is_configurable) {
    PadConfig c;
    c.switchHoldMs = 1500;
    Pad p(c);
    p.Hold(50, LB);
    p.Hold(1000, LB | X);
    CHECK_EQ(p.Count(PadAction::SwitchSource), 0);
    p.Hold(600, LB | X);
    CHECK_EQ(p.Count(PadAction::SwitchSource), 1);
}

TEST(switch_off_keeps_play_on_press) {
    PadConfig c;
    c.sourceSwitch = false;
    Pad p(c);
    p.Hold(50, LB);
    p.Hold(3000, LB | X);  // at once on press, held: once, never a switch
    CHECK_EQ(p.Count(PadAction::PlayPause), 1);
    CHECK_EQ(p.Count(PadAction::SwitchSource), 0);
    p.Hold(50, LB);
    p.Hold(50, LB | X);
    CHECK_EQ(p.Count(PadAction::PlayPause), 2);
}

TEST(play_pressed_before_modifier_does_not_fire) {
    Pad p;
    p.Hold(100, X);        // X first (the game's own X)...
    p.Hold(1000, LB | X);  // ...then LB: neither play/pause nor a switch
    p.Poll(LB);
    CHECK(p.actions.empty());
    p.Hold(50, LB | X);    // a real press now
    p.Poll(LB);
    CHECK_EQ(p.Count(PadAction::PlayPause), 1);
}

TEST(stick_works_while_x_is_held) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(100, LB | X);
    p.Hold(100, LB | X, 1.0f, 0);  // a skip during the press does not disturb it
    p.Hold(50, LB | X);
    p.Poll(LB);
    CHECK_EQ(p.Count(PadAction::Next), 1);
    CHECK_EQ(p.Count(PadAction::PlayPause), 1);
}

TEST(stick_pushed_before_modifier_is_not_a_command) {
    Pad p;
    p.Hold(200, 0, 1.0f, 0);    // looking around with the camera
    p.Hold(500, LB, 1.0f, 0);   // LB goes down while the stick is still pushed
    CHECK(p.actions.empty());
    p.Hold(50, LB, 0, 0);       // back to the middle
    p.Hold(50, LB, 1.0f, 0);
    CHECK_EQ(p.Count(PadAction::Next), 1);
}

TEST(releasing_modifier_cancels) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(100, LB, 0, 1.0f);
    p.Hold(500, 0, 0, 1.0f);  // LB released: no more volume repeats
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    p.Hold(300, LB, 0, 1.0f);  // LB again with the stick still up: not armed
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
}

TEST(modifier_combination) {
    PadConfig c;
    c.modifier = LB | pad::kRightShoulder;
    Pad p(c);
    p.Hold(50, LB);
    p.Hold(100, LB, 1.0f, 0);  // only LB: not enough
    CHECK(p.actions.empty());
    p.Hold(50, LB | pad::kRightShoulder);
    p.Hold(50, LB | pad::kRightShoulder, 1.0f, 0);
    CHECK_EQ(p.Count(PadAction::Next), 1);
}

TEST(disconnect_resets_and_reconnect_needs_fresh_combo) {
    Pad p;
    p.Hold(50, LB);
    p.Hold(100, LB, 0, 1.0f);
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    p.Hold(1000, LB, 0, 1.0f, false);  // unplugged (XInput reports zeros, but the flag is what counts)
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    CHECK(!p.logic.ComboActive());
    p.Hold(500, LB, 0, 1.0f, true);  // back, LB and stick still held: no burst, no command
    CHECK_EQ(p.Count(PadAction::VolumeUp), 1);
    p.Hold(50, LB, 0, 0);
    p.Hold(50, LB, 0, 1.0f);
    CHECK_EQ(p.Count(PadAction::VolumeUp), 2);
}

TEST(not_allowed_blocks_everything) {
    Pad p;
    p.Hold(50, LB, 0, 0, true, false);
    p.Hold(500, LB | X, 1.0f, 0, true, false);  // game window in the background
    CHECK(p.actions.empty());
    p.Hold(50, LB, 0, 0, true, true);  // back in front: works after a fresh push
    p.Hold(50, LB, 1.0f, 0, true, true);
    CHECK_EQ(p.Count(PadAction::Next), 1);
}

TEST(stalled_poll_does_not_burst) {
    Pad p;
    p.Hold(50, LB);
    p.Poll(LB, 0, 1.0f);
    p.now += 5000;  // the thread was stalled for five seconds
    auto out = p.Poll(LB, 0, 1.0f);
    CHECK_EQ(out.size(), static_cast<size_t>(1));
    out = p.Poll(LB, 0, 1.0f);
    CHECK(out.empty());
}

TEST(garbage_values) {
    Pad p;
    p.Hold(50, LB);
    p.Poll(LB, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity());
    CHECK(p.actions.empty());
}
