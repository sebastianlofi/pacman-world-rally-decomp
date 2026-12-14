#include "game/Settings.h"

#include <cstdlib>
#include "common/Ini.h"
#include "display/Resolution.h"

namespace pmr { namespace enh {

EnhancedSettings::EnhancedSettings()
{
    for (int i = 0; i < kMaxLocalPlayers; i++) {
        keyboard[i] = InitialBindings(DeviceKind::Keyboard, i + 1);
        gamepad[i] = InitialBindings(DeviceKind::Gamepad, i + 1);
        devices[i] = DefaultPlayerDevices(i + 1);
    }
}

EnhancedSettings& Settings()
{
    static EnhancedSettings s;
    return s;
}

static int Clamp(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static float ClampF(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

void LoadSettings(const Ini& ini, EnhancedSettings* s)
{
    s->windowMode = (platform::WindowMode)Clamp(ini.GetInt("Display", "WindowMode", (int)s->windowMode), 0, 2);
    Resolution r;
    if (ParseResolution(ini.Get("Display", "Resolution"), &r)) {
        s->width = r.width;
        s->height = r.height;
    }
    s->display = Clamp(ini.GetInt("Display", "Display", s->display), 0, 15);
    s->vsync = Clamp(ini.GetInt("Display", "VSync", s->vsync), -1, 1);
    s->frameCap = Clamp(ini.GetInt("Display", "FrameCap", s->frameCap), 0, 1000);
    // FovPolicy / MaxAspect (the "Screen Shape" option of older builds) are not read: the aspect follows the window.
    s->hudSafeArea = ClampF(ini.GetFloat("Display", "HudSafeArea", s->hudSafeArea), 0.0f, 20.0f);
    s->hudMaxAspect = ClampF(ini.GetFloat("Display", "HudMaxAspect", s->hudMaxAspect), 0.0f, 8.0f);
    // Older builds saved their default, 16:9 (written "1.77778"); the default is 21:9 now and the Options
    // value can only be Full Width or the 21:9 area, so that exact value is read as the new default (and saved as such
    // on the next write). A hand-made 16:9 area can be written as 1.78.
    if (s->hudMaxAspect > 1.7775f && s->hudMaxAspect < 1.7780f)
        s->hudMaxAspect = kHudMaxAspectDefault;
    s->hudStretch = EqualsNoCase(ini.Get("Display", "HudLayout", "Anchored"), "Stretched");
    {
        std::string hs = ini.Get("Display", "HudScale", "Auto");
        s->hudScale = EqualsNoCase(hs, "Auto") ? 0 : Clamp(std::atoi(hs.c_str()), 50, 150);
    }
    s->shadows = ini.GetBool("Display", "Shadows", s->shadows);
    std::string split = ini.Get("Gameplay", "TwoPlayerSplit", "Vertical");
    s->twoPlayerSplit = EqualsNoCase(split, "Horizontal") ? SplitOrientation::Horizontal : SplitOrientation::Vertical;
    std::string three = ini.Get("Gameplay", "ThreePlayerView", "Black");
    s->threePlayerView = EqualsNoCase(three, "Overview") ? ThreePlayerView::Overview : ThreePlayerView::Black;
    s->splitScreenFull = !EqualsNoCase(ini.Get("Gameplay", "SplitScreenContent", "Full"), "Reduced");
    std::string layout = ini.Get("Controls", "NintendoButtonLayout", "ByLabel");
    s->nintendoLayout = EqualsNoCase(layout, "ByPosition") ? FaceMapping::ByPosition : FaceMapping::ByLabel;
    s->rumble = ClampF(ini.GetFloat("Controls", "Rumble", s->rumble), 0.0f, 1.0f);
    for (int i = 0; i < kMaxLocalPlayers; i++) {
        LoadBindings(ini, &s->keyboard[i]);
        LoadBindings(ini, &s->gamepad[i]);
        std::string sec = "Player" + std::to_string(i + 1);
        s->devices[i].keyboard = ini.GetBool(sec, "Keyboard", s->devices[i].keyboard);
        int pad = s->devices[i].pad;
        if (PadAssignFromName(ini.Get(sec, "Controller", PadAssignName(pad)), &pad))
            s->devices[i].pad = pad;
    }
    if (ini.GetInt("Audio", "VolumeVersion", 0) == volume::kSettingsVersion) {
        // only this scale's values; anything else is converted from the profile when it loads
        const char* keys[2] = { "MusicVolume", "SfxVolume" };
        for (int c = 0; c < 2; c++) {
            if (ini.Get("Audio", keys[c]).empty())
                continue;
            s->volume.value[c] = Clamp(ini.GetInt("Audio", keys[c], volume::kDefault), 0, volume::kMax);
            s->volume.stored[c] = true;
        }
    }
    s->definitiveContent = !EqualsNoCase(ini.Get("Content", "Mode", "Definitive"), "Original");
    language::Language lang = s->language;
    if (language::ParseLanguage(ini.Get("Content", "Language", language::LanguageSettingName(s->language)), &lang))
        s->language = lang;
    s->cheats.unlockEverything = ini.GetBool("Cheats", "UnlockEverything", s->cheats.unlockEverything);
    s->cheats.unlockTracks = ini.GetBool("Cheats", "UnlockTracks", s->cheats.unlockTracks);
    s->cheats.unlockCharacters = ini.GetBool("Cheats", "UnlockCharacters", s->cheats.unlockCharacters);
    s->gameDir = ini.Get("Paths", "GameDir", s->gameDir);
}

void SaveSettings(const EnhancedSettings& s, Ini* ini)
{
    ini->SetInt("Display", "WindowMode", (int)s.windowMode);
    Resolution r;
    r.width = s.width;
    r.height = s.height;
    ini->Set("Display", "Resolution", FormatResolution(r));
    ini->SetInt("Display", "Display", s.display);
    ini->SetInt("Display", "VSync", s.vsync);
    ini->SetInt("Display", "FrameCap", s.frameCap);
    ini->Remove("Display", "FovPolicy");   // the "Screen Shape" option of older builds
    ini->Remove("Display", "MaxAspect");
    ini->SetFloat("Display", "HudSafeArea", s.hudSafeArea);
    ini->SetFloat("Display", "HudMaxAspect", s.hudMaxAspect);
    ini->Set("Display", "HudLayout", s.hudStretch ? "Stretched" : "Anchored");
    ini->Set("Display", "HudScale", s.hudScale ? std::to_string(s.hudScale) : std::string("Auto"));
    ini->SetBool("Display", "Shadows", s.shadows);
    ini->Set("Gameplay", "TwoPlayerSplit", s.twoPlayerSplit == SplitOrientation::Horizontal ? "Horizontal" : "Vertical");
    ini->Set("Gameplay", "ThreePlayerView", s.threePlayerView == ThreePlayerView::Overview ? "Overview" : "Black");
    ini->Set("Gameplay", "SplitScreenContent", s.splitScreenFull ? "Full" : "Reduced");
    ini->Set("Controls", "NintendoButtonLayout", s.nintendoLayout == FaceMapping::ByPosition ? "ByPosition" : "ByLabel");
    ini->SetFloat("Controls", "Rumble", s.rumble);
    for (int i = 0; i < kMaxLocalPlayers; i++) {
        SaveBindings(s.keyboard[i], ini);
        SaveBindings(s.gamepad[i], ini);
        std::string sec = "Player" + std::to_string(i + 1);
        ini->SetBool(sec, "Keyboard", s.devices[i].keyboard);
        ini->Set(sec, "Controller", PadAssignName(s.devices[i].pad));
    }
    if (s.volume.Stored()) {
        ini->SetInt("Audio", "VolumeVersion", volume::kSettingsVersion);
        ini->SetInt("Audio", "MusicVolume", s.volume.value[volume::kMusic]);
        ini->SetInt("Audio", "SfxVolume", s.volume.value[volume::kSfx]);
    }
    ini->Set("Content", "Mode", s.definitiveContent ? "Definitive" : "Original");
    ini->Set("Content", "Language", language::LanguageSettingName(s.language));
    ini->SetBool("Cheats", "UnlockEverything", s.cheats.unlockEverything);
    ini->SetBool("Cheats", "UnlockTracks", s.cheats.unlockTracks);
    ini->SetBool("Cheats", "UnlockCharacters", s.cheats.unlockCharacters);
    ini->Remove("Cheats", "SuperJump");   // the removed Super Jump cheat of older builds
    if (!s.gameDir.empty())
        ini->Set("Paths", "GameDir", s.gameDir);
}

void MirrorToGameSettingsIni(const EnhancedSettings& s, Ini* g)
{
    Resolution r;
    r.width = s.width;
    r.height = s.height;
    g->Set("Display Settings", "Resolution", FormatResolution(r));
    g->SetInt("Display Settings", "BitDepth", 32);
    g->SetBool("Display Settings", "Shadows", s.shadows);
    if (g->Get("Display Settings", "Movies").empty())
        g->SetBool("Display Settings", "Movies", true);
    WritePlayerButtonMaps(s.keyboard, s.gamepad, s.devices, g);
}

void ResetBindings(EnhancedSettings* s, int player, DeviceKind device)
{
    if (player < 1 || player > kMaxLocalPlayers)
        return;
    BindingSet& set = device == DeviceKind::Keyboard ? s->keyboard[player - 1] : s->gamepad[player - 1];
    set = InitialBindings(device, player);   // the start state: players 2-4 keyboards unbound
    if (device == DeviceKind::Keyboard && s->devices[player - 1].keyboard)
        GiveKeyboardLayoutIfEmpty(&set, player);   // ... unless the player plays on the keyboard: their layout
}

bool SetPlayerKeyboard(EnhancedSettings* s, int player, bool on)
{
    if (!s || player < 1 || player > kMaxLocalPlayers)
        return false;
    s->devices[player - 1].keyboard = on;
    return on && GiveKeyboardLayoutIfEmpty(&s->keyboard[player - 1], player);
}

bool GameSettingsIniNeedsDefaults(const Ini& g)
{
    if (!g.FindSection("Display Settings"))
        return true;
    for (const Ini::Section& sec : g.Sections())
        if (sec.name.size() > 9 && EqualsNoCase(sec.name.substr(0, 9), "ButtonMap"))
            return false;
    return true;
}

bool SaveDebouncer::ShouldSave(uint64_t nowMs)
{
    if (!m_dirty || nowMs - m_last < m_quietMs)
        return false;
    m_dirty = false;
    return true;
}

} }
