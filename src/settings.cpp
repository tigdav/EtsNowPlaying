#include "settings.h"

#include "log.h"

#include <cstdio>

namespace ep {
namespace {

Settings g_settings;

void EnsureKey(const std::wstring& ini, const wchar_t* section, const wchar_t* key, const wchar_t* value) {
    wchar_t buf[8];
    GetPrivateProfileStringW(section, key, L"\x01", buf, 8, ini.c_str());
    if (buf[0] == L'\x01') WritePrivateProfileStringW(section, key, value, ini.c_str());
}

// Keys of older builds that are not user settings any more: removed unless somebody changed them.
void DropIfDefault(const std::wstring& ini, const wchar_t* section, const wchar_t* key, int defaultValue) {
    const int marker = -987654;
    int v = static_cast<int>(GetPrivateProfileIntW(section, key, marker, ini.c_str()));
    if (v == defaultValue) WritePrivateProfileStringW(section, key, nullptr, ini.c_str());
}

}  // namespace

const Settings& GetSettings() { return g_settings; }

bool GamepadRadioWanted(const std::wstring& dir) {
    const std::wstring ini = dir + L"\\EtsNowPlaying.ini";
    return GetPrivateProfileIntW(L"gamepad", L"enabled", 0, ini.c_str()) != 0 &&
           GetPrivateProfileIntW(L"gamepad", L"radio_control", 1, ini.c_str()) != 0;
}

void LoadSettings(const std::wstring& dir) {
    std::wstring ini = dir + L"\\EtsNowPlaying.ini";
    if (GetFileAttributesW(ini.c_str()) == INVALID_FILE_ATTRIBUTES) {
        FILE* f = _wfopen(ini.c_str(), L"wb");
        if (f) {
            const char text[] =
                "; EtsNowPlaying settings\r\n"
                "\r\n"
                "[screen]\r\n"
                "; 1 = flip the picture vertically. Set to 0 if the screen is upside down.\r\n"
                "flip_vertical=1\r\n"
                "; 1 = fit the picture to the shape of each vehicle's display. 0 = off (plain mapping). 2 = only measure and log.\r\n"
                "auto_fit=1\r\n"
                "\r\n"
                "[media]\r\n"
                "; Only show media from apps whose name contains this text. Empty = any player.\r\n"
                "app_filter=spotify\r\n"
                "\r\n"
                "[radio]\r\n"
                "; 1 = look up song covers and station logos online (iTunes, Deezer, radio-browser.info). 0 = off.\r\n"
                "cover_lookup=1\r\n"
                "; cover = song covers (the station's logo when none is found). logo = always the station's logo, never a song cover.\r\n"
                "; Own pictures for stations: put Station Name.png into the folder logos\\custom next to this file.\r\n"
                "cover_mode=cover\r\n"
                "; 1 = use the optional file EtsNowPlaying.sources.ini (extra song sources for stations that only send a show name).\r\n"
                "; 0 = never use it.\r\n"
                "extra_sources=1\r\n"
                "\r\n"
                "[touch]\r\n"
                "; 1 = the buttons on the screen can be clicked with the mouse.\r\n"
                "enabled=1\r\n"
                "\r\n"
                "[gamepad]\r\n"
                "; Media control with an XInput gamepad: hold the modifier, then right stick up/down = volume,\r\n"
                "; left/right = previous/next, play_pause button = play/pause. Off by default: 1 = on (restart the game).\r\n"
                "enabled=0\r\n"
                "; Buttons: A B X Y LB RB BACK START LS RS DPAD_UP DPAD_DOWN DPAD_LEFT DPAD_RIGHT, several with + (LB+RB).\r\n"
                "modifier=LB\r\n"
                "play_pause=X\r\n"
                "; XInput controller 1..4, 0 = the first one that is connected.\r\n"
                "controller=0\r\n"
                "poll_hz=60\r\n"
                "; Stick travel in percent: a direction counts above stick_activate and ends below stick_release.\r\n"
                "stick_activate=65\r\n"
                "stick_release=25\r\n"
                "; Volume of the music app in percent per step, repeated while the stick is held.\r\n"
                "volume_step=5\r\n"
                "repeat_delay_ms=400\r\n"
                "repeat_interval_ms=150\r\n"
                "; 1 = only while the game window is in front / not while the game is paused.\r\n"
                "require_focus=1\r\n"
                "ignore_when_paused=1\r\n"
                "; 1 = the gamepad also controls the game's radio (needs the radio bindings removed from the gamepad in\r\n"
                ";     controls.sii, see the README). 0 = only the music app.\r\n"
                "radio_control=1\r\n"
                "; 1 = when nothing plays and no music app is open, play/pause switches the game's radio on.\r\n"
                "idle_play_radio=1\r\n"
                "; 1 = holding play_pause for source_switch_hold_ms switches between the music app and the game's radio\r\n"
                ";     (a short press stays play/pause and counts when the button is let go).\r\n"
                "source_switch=1\r\n"
                "source_switch_hold_ms=700\r\n"
                "; 1 = switching to Spotify while it is closed starts it minimized and resumes the last track (off by default).\r\n"
                "launch_player=0\r\n"
                "; Volume indicator on the cabin screen, shown for osd_ms milliseconds.\r\n"
                "osd=1\r\n"
                "osd_ms=2000\r\n";
            fwrite(text, 1, sizeof(text) - 1, f);
            fclose(f);
        }
    }
    // Upgrades from older builds.
    EnsureKey(ini, L"screen", L"flip_vertical", L"1");
    EnsureKey(ini, L"screen", L"auto_fit", L"1");
    EnsureKey(ini, L"media", L"app_filter", L"spotify");
    EnsureKey(ini, L"radio", L"cover_lookup", L"1");
    EnsureKey(ini, L"radio", L"cover_mode", L"cover");
    EnsureKey(ini, L"radio", L"extra_sources", L"1");
    EnsureKey(ini, L"touch", L"enabled", L"1");
    EnsureKey(ini, L"gamepad", L"enabled", L"0");
    EnsureKey(ini, L"gamepad", L"modifier", L"LB");
    EnsureKey(ini, L"gamepad", L"play_pause", L"X");
    EnsureKey(ini, L"gamepad", L"controller", L"0");
    EnsureKey(ini, L"gamepad", L"poll_hz", L"60");
    EnsureKey(ini, L"gamepad", L"stick_activate", L"65");
    EnsureKey(ini, L"gamepad", L"stick_release", L"25");
    EnsureKey(ini, L"gamepad", L"volume_step", L"5");
    EnsureKey(ini, L"gamepad", L"repeat_delay_ms", L"400");
    EnsureKey(ini, L"gamepad", L"repeat_interval_ms", L"150");
    EnsureKey(ini, L"gamepad", L"require_focus", L"1");
    EnsureKey(ini, L"gamepad", L"ignore_when_paused", L"1");
    EnsureKey(ini, L"gamepad", L"radio_control", L"1");
    EnsureKey(ini, L"gamepad", L"idle_play_radio", L"1");
    EnsureKey(ini, L"gamepad", L"source_switch", L"1");
    EnsureKey(ini, L"gamepad", L"source_switch_hold_ms", L"700");
    EnsureKey(ini, L"gamepad", L"launch_player", L"0");
    EnsureKey(ini, L"gamepad", L"osd", L"1");
    EnsureKey(ini, L"gamepad", L"osd_ms", L"2000");
    WritePrivateProfileStringW(L"beta", L"touch", nullptr, ini.c_str());
    WritePrivateProfileStringW(L"radio", L"stale_ms", nullptr, ini.c_str());
    WritePrivateProfileStringW(L"radio", L"hold_ms", nullptr, ini.c_str());
    DropIfDefault(ini, L"radio", L"pause_after_ms", 2500);
    DropIfDefault(ini, L"radio", L"switch_hold_ms", 600);
    DropIfDefault(ini, L"features", L"force_stage", -1);

    g_settings.flipVertical = GetPrivateProfileIntW(L"screen", L"flip_vertical", 1, ini.c_str()) != 0;
    g_settings.coverLookup = GetPrivateProfileIntW(L"radio", L"cover_lookup", 1, ini.c_str()) != 0;
    {
        wchar_t mode[16] = {};
        GetPrivateProfileStringW(L"radio", L"cover_mode", L"cover", mode, 16, ini.c_str());
        g_settings.logoOnly = _wcsicmp(mode, L"logo") == 0;
    }
    g_settings.radioStaleMs = static_cast<int>(GetPrivateProfileIntW(L"radio", L"pause_after_ms", 2500, ini.c_str()));
    g_settings.radioHoldMs = static_cast<int>(GetPrivateProfileIntW(L"radio", L"switch_hold_ms", 600, ini.c_str()));
    g_settings.extraSources = GetPrivateProfileIntW(L"radio", L"extra_sources", 1, ini.c_str()) != 0;
    g_settings.touch = GetPrivateProfileIntW(L"touch", L"enabled", 1, ini.c_str()) != 0;
    g_settings.textureFinder = GetPrivateProfileIntW(L"debug", L"texture_finder", 0, ini.c_str()) != 0;
    g_settings.autoFit = static_cast<int>(GetPrivateProfileIntW(L"screen", L"auto_fit", 1, ini.c_str()));

    wchar_t filter[128] = {};
    GetPrivateProfileStringW(L"media", L"app_filter", L"spotify", filter, 128, ini.c_str());
    int n = WideCharToMultiByte(CP_UTF8, 0, filter, -1, nullptr, 0, nullptr, nullptr);
    std::string f(static_cast<size_t>(n > 0 ? n - 1 : 0), '\0');
    if (n > 1) WideCharToMultiByte(CP_UTF8, 0, filter, -1, f.data(), n, nullptr, nullptr);
    for (auto& c : f) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    g_settings.appFilter = f;

    {
        GamepadSettings& g = g_settings.gamepad;
        const wchar_t* s = L"gamepad";
        auto Int = [&](const wchar_t* key, int def) { return static_cast<int>(GetPrivateProfileIntW(s, key, def, ini.c_str())); };
        auto Str = [&](const wchar_t* key, const wchar_t* def) {
            wchar_t buf[64] = {};
            GetPrivateProfileStringW(s, key, def, buf, 64, ini.c_str());
            std::string out;
            for (const wchar_t* p = buf; *p; ++p) out.push_back(*p < 128 ? static_cast<char>(*p) : '?');
            return out;
        };
        g.enabled = Int(L"enabled", 0) != 0;
        g.modifier = Str(L"modifier", L"LB");
        g.playPause = Str(L"play_pause", L"X");
        g.controller = Int(L"controller", 0) - 1;  // 1..4 in the file, slot 0..3 (or -1 = any) inside
        g.pollHz = Int(L"poll_hz", 60);
        g.activatePercent = Int(L"stick_activate", 65);
        g.releasePercent = Int(L"stick_release", 25);
        g.volumeStep = Int(L"volume_step", 5);
        g.repeatDelayMs = Int(L"repeat_delay_ms", 400);
        g.repeatIntervalMs = Int(L"repeat_interval_ms", 150);
        g.requireFocus = Int(L"require_focus", 1) != 0;
        g.ignoreWhenPaused = Int(L"ignore_when_paused", 1) != 0;
        g.radioControl = Int(L"radio_control", 1) != 0;
        g.idlePlayRadio = Int(L"idle_play_radio", 1) != 0;
        g.sourceSwitch = Int(L"source_switch", 1) != 0;
        g.switchHoldMs = Int(L"source_switch_hold_ms", 700);
        g.launchPlayer = Int(L"launch_player", 0) != 0;
        g.osd = Int(L"osd", 1) != 0;
        g.osdMs = Int(L"osd_ms", 2000);
        Logf("SETTINGS gamepad enabled=%d modifier=%s play_pause=%s controller=%d poll_hz=%d stick=%d/%d%% step=%d%% repeat=%d/%dms "
             "focus=%d paused=%d radio=%d idle_radio=%d osd=%d/%dms switch=%d/%dms launch=%d",
             g.enabled, g.modifier.c_str(), g.playPause.c_str(), g.controller + 1, g.pollHz, g.activatePercent, g.releasePercent,
             g.volumeStep, g.repeatDelayMs, g.repeatIntervalMs, g.requireFocus, g.ignoreWhenPaused, g.radioControl, g.idlePlayRadio,
             g.osd, g.osdMs, g.sourceSwitch, g.switchHoldMs, g.launchPlayer);
    }

    Logf("SETTINGS flip_vertical=%d auto_fit=%d app_filter='%s' cover_lookup=%d cover_mode=%s touch=%d", g_settings.flipVertical,
         g_settings.autoFit, g_settings.appFilter.c_str(), g_settings.coverLookup, g_settings.logoOnly ? "logo" : "cover", g_settings.touch);
}

}  // namespace ep
