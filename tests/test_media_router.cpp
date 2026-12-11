#include "media_router.h"
#include "test.h"

using namespace ep;

namespace {

SourceState Radio() {
    SourceState s;
    s.radioActive = true;
    return s;
}
SourceState Player(bool playing) {
    SourceState s;
    s.playerSession = true;
    s.playerPlaying = playing;
    return s;
}

constexpr PadAction kAll[] = {PadAction::VolumeUp, PadAction::VolumeDown, PadAction::Previous, PadAction::Next, PadAction::PlayPause};

}  // namespace

TEST(router_radio_playing) {
    MediaRouter r;
    for (PadAction a : kAll) CHECK_EQ(r.Route(Radio(), a), MediaTarget::Radio);
}

TEST(router_player_playing) {
    MediaRouter r;
    for (PadAction a : kAll) CHECK_EQ(r.Route(Player(true), a), MediaTarget::Player);
}

TEST(router_radio_wins_over_player_like_the_screen) {
    MediaRouter r;
    SourceState s = Player(true);
    s.radioActive = true;
    for (PadAction a : kAll) CHECK_EQ(r.Route(s, a), MediaTarget::Radio);  // never both
}

TEST(router_station_switch_stays_on_radio) {
    MediaRouter r;
    SourceState s = Player(true);
    s.radioHolding = true;  // stream closed for a moment while switching stations
    CHECK_EQ(r.Route(s, PadAction::Next), MediaTarget::Radio);
    r.Observe(s);
    CHECK(r.LastPlayed() != MediaTarget::Player);  // a station switch is not "the player started"
}

TEST(router_paused_player_gets_play) {
    MediaRouter r;
    for (PadAction a : kAll) CHECK_EQ(r.Route(Player(false), a), MediaTarget::Player);
}

TEST(router_radio_switched_off_comes_back_with_play) {
    MediaRouter r;
    r.Observe(Radio());
    const SourceState off = Player(false);  // radio off, Spotify open but paused
    r.Observe(off);
    CHECK_EQ(r.Route(off, PadAction::PlayPause), MediaTarget::Radio);
    // The player starts playing (by hand): from now on it is the target.
    r.Observe(Player(true));
    CHECK_EQ(r.Route(Player(true), PadAction::Next), MediaTarget::Player);
    CHECK_EQ(r.Route(Player(false), PadAction::PlayPause), MediaTarget::Player);
}

TEST(router_nothing_at_all) {
    MediaRouter r;
    const SourceState none;
    CHECK_EQ(r.Route(none, PadAction::PlayPause), MediaTarget::Radio);  // switches the radio on
    CHECK_EQ(r.Route(none, PadAction::VolumeUp), MediaTarget::None);
    CHECK_EQ(r.Route(none, PadAction::Next), MediaTarget::None);
    CHECK_EQ(r.Route(none, PadAction::None), MediaTarget::None);

    RouterOptions o;
    o.idlePlayRadio = false;
    MediaRouter quiet(o);
    CHECK_EQ(quiet.Route(none, PadAction::PlayPause), MediaTarget::None);
}

TEST(router_radio_control_off) {
    RouterOptions o;
    o.radioControl = false;
    MediaRouter r(o);
    r.Observe(Radio());
    for (PadAction a : kAll) CHECK_EQ(r.Route(Radio(), a), MediaTarget::None);  // the radio is never touched
    CHECK_EQ(r.Route(Player(false), PadAction::PlayPause), MediaTarget::Player);
    CHECK_EQ(r.Route(SourceState{}, PadAction::PlayPause), MediaTarget::None);
}
