// Every function of game/HookApi.h as one list, for builds where the game and the enhancements are
// compiled by different compilers (port/win32: the game's objects by clang-cl in the MSVC ABI, the
// enhancements by MinGW gcc into pmr_enh.dll). The DLL exports each function as the C function
// `pmr_enh_<Name>` (port/win32/EnhDll.cpp); the game side defines `pmr::enh::hooks::<Name>` with the
// MSVC ABI and forwards to it (port/win32/HookBridge.cpp). Only plain C types cross: pointers, int,
// unsigned, float, bool (1 byte in both ABIs), unsigned long long (edx:eax), cdecl.
//
// X(return type, name, (parameters), (arguments)). Keep in step with game/HookApi.h.
#pragma once

#define PMR_ENH_HOOK_LIST(X) \
    X(bool, Startup, (const char* cmdLine), (cmdLine)) \
    X(const char*, CommandLine, (int argc, char** argv), (argc, argv)) \
    X(void, Shutdown, (), ()) \
    X(const char*, SaveRoot, (), ()) \
    X(bool, PumpEvents, (), ()) \
    X(const char*, ResolveFilePath, (const char* name, bool forWrite, char* buf, int bufSize), (name, forWrite, buf, bufSize)) \
    X(void*, CreateGameWindow, (int width, int height, int bpp, bool fullscreen), (width, height, bpp, fullscreen)) \
    X(void, DestroyGameWindow, (), ()) \
    X(void, Present, (), ()) \
    X(float, WindowAspect, (int width, int height), (width, height)) \
    X(bool, TakeDisplayResize, (int* width, int* height, float* engineAspect), (width, height, engineAspect)) \
    X(bool, KeepWindowAspect, (), ()) \
    X(bool, ViewProjection, (float designHalfFov43, int viewW, int viewH, float* halfFovX, float* scaleX, float* scaleY), \
      (designHalfFov43, viewW, viewH, halfFovX, scaleX, scaleY)) \
    X(void, FrustumHalfAngles, (float designHalf, float scaleX, float scaleY, float* halfX, float* halfY), \
      (designHalf, scaleX, scaleY, halfX, halfY)) \
    X(void, ScreenProjectionScales, (float scaleX, float scaleY, int viewW, int viewH, float pixelsPerUnitX, \
                                     float pixelsPerUnitY, float* rowX, float* rowY), \
      (scaleX, scaleY, viewW, viewH, pixelsPerUnitX, pixelsPerUnitY, rowX, rowY)) \
    X(void, NoteScreen2DView, (int viewW, int viewH, float pixelsPerUnitX, float pixelsPerUnitY), \
      (viewW, viewH, pixelsPerUnitX, pixelsPerUnitY)) \
    X(void, Screen2DBounds, (float* bounds), (bounds)) \
    X(int, SplitLayoutForPlayers, (int humans), (humans)) \
    X(int, SplitHudForSlot, (int storedLayout, int slot, int* offsetX, int* offsetY), (storedLayout, slot, offsetX, offsetY)) \
    X(bool, SplitOverviewView, (int layout), (layout)) \
    X(int, OverviewKartFor, (const int* positions, const unsigned char* human, int count, unsigned nowMs), \
      (positions, human, count, nowMs)) \
    X(int, ButtonMapGroup, (const char* section), (section)) \
    X(int, ButtonMapForDevice, (int set, int deviceType, const char* deviceName), (set, deviceType, deviceName)) \
    X(int, KeyboardInputSets, (), ()) \
    X(bool, UseBuiltInButtonMaps, (), ()) \
    X(unsigned, LocalPlayersWithDevices, (), ()) \
    X(int, InterfaceMultiplayerVar, (const void* script), (script)) \
    X(int, InterfaceMultiplayerValue, (int value), (value)) \
    X(bool, TakeButtonMapReload, (), ()) \
    X(bool, ButtonMapLine, (int i, const char** section, const char** key, const char** value), (i, section, key, value)) \
    X(void, ProbeViews, (int playerMode, int cameras, const int* views, int viewCount), (playerMode, cameras, views, viewCount)) \
    X(void, WaitFrame, (int ms), (ms)) \
    X(unsigned, FrameDeltaMs, (), ()) \
    X(bool, LogicFrame, (), ()) \
    X(bool, DrawOnlyFrame, (), ()) \
    X(unsigned long long, TicksNs, (), ()) \
    X(void, InterpFrameBegin, (), ()) \
    X(void, InterpFrameEnd, (), ()) \
    X(void, InterpThingBegin, (const void* thing, const float* matrix), (thing, matrix)) \
    X(void, InterpThingEnd, (), ()) \
    X(void, InterpTagState, (const void* state), (state)) \
    X(const void*, InterpWorldMatrix, (const void* state, const void* matrix), (state, matrix)) \
    X(bool, InterpCamera, (int view, const float* camera, float* out), (view, camera, out)) \
    X(void, PollKeyboard, (unsigned char state[256]), (state)) \
    X(bool, PollJoystick, (int slot, void* diJoyState), (slot, diJoyState)) \
    X(unsigned, ConnectedPadMask, (), ()) \
    X(void, RumbleConstant, (int slot, int force, unsigned durationMs), (slot, force, durationMs)) \
    X(void, RumbleStop, (int slot), (slot)) \
    X(bool, SetCodeVariable, (unsigned code, unsigned index, unsigned value), (code, index, value)) \
    X(bool, GetCodeVariable, (unsigned code, unsigned index, unsigned* out), (code, index, out)) \
    X(unsigned, AudioVolumeSet, (int channel, unsigned value), (channel, value)) \
    X(unsigned, AudioVolumeGet, (int channel, unsigned percent), (channel, percent)) \
    X(void, AudioVolumeProfiles, (unsigned char* music, unsigned char* sfx, bool loaded), (music, sfx, loaded)) \
    X(int, AudioVolumeStep, (int channel, int value, int delta), (channel, value, delta)) \
    X(float, AudioMasterVolume, (int fromProfile, int channel, unsigned volume), (fromProfile, channel, volume)) \
    X(bool, MenuButtonGo, (const void* rule, int firstAction, int state), (rule, firstAction, state)) \
    X(void, LogicalScale, (int viewW, int viewH, float* scaleX, float* scaleY), (viewW, viewH, scaleX, scaleY)) \
    X(void, AddLogicalOrigin, (int viewW, int viewH, float scaleX, float scaleY, float* originX, float* originY), \
      (viewW, viewH, scaleX, scaleY, originX, originY)) \
    X(bool, HudPlace, (const void* element, const void* groupElement, const void* iface, int kind, int menu, \
                       int hasOffset, float offX, float offY, const float in[4], float out[4]), \
      (element, groupElement, iface, kind, menu, hasOffset, offX, offY, in, out)) \
    X(bool, MenuElementDimmed, (const void* element), (element)) \
    X(bool, RaceMapOffsets, (int mode, float a4, float a8, float drawn[2], float authored[2]), (mode, a4, a8, drawn, authored)) \
    X(bool, SkipRequested, (int kind, unsigned id), (kind, id)) \
    X(void, SkipScriptTimer, (const void* script, int* vars, unsigned varCount, unsigned id), (script, vars, varCount, id)) \
    X(void, TitleScreenStarted, (), ()) \
    X(bool, MovieInit, (const char* name, float aspect, int displayScale, int flags), (name, aspect, displayScale, flags)) \
    X(int, MovieHeartbeat, (), ()) \
    X(void, MovieRelease, (), ()) \
    X(const void*, OverlayInterface, (const void* script), (script)) \
    X(void, InterfacePackReleased, (const void* begin, unsigned size), (begin, size)) \
    X(void, PickCpuKarts, (const unsigned* ids, unsigned count, char* taken, unsigned slots, unsigned* out, unsigned seed), \
      (ids, count, taken, slots, out, seed)) \
    X(bool, DefinitiveContent, (), ()) \
    X(int, ApplyContentUnlocks, (pmr::enh::hooks::CodeVariableGet get, pmr::enh::hooks::CodeVariableSet set, void* settings), \
      (get, set, settings)) \
    X(int, InterfacePlatformVar, (const void* script), (script)) \
    X(int, InterfacePlatform, (const void* script, const void* element, int pcValue), (script, element, pcValue)) \
    X(bool, InterfaceElementHidden, (const void* element), (element)) \
    X(const char*, LocalizeText, (const char* text), (text)) \
    X(bool, FontLayout, (unsigned slot, int style, int texW, int texH, float charW, float charH, float glyphW, \
                         const unsigned short* originalMap, const unsigned short** map, const void** glyphs, \
                         unsigned* glyphCount), \
      (slot, style, texW, texH, charW, charH, glyphW, originalMap, map, glyphs, glyphCount)) \
    X(const void*, TextureOverride, (const void* header, unsigned headerSize, const char* name, unsigned dataOffset), \
      (header, headerSize, name, dataOffset)) \
    X(const char*, ExpandPromptText, (const char* text, int player), (text, player)) \
    X(const void*, ResolvePromptText, (const void* text, bool wide, bool keepArt), (text, wide, keepArt)) \
    X(bool, PromptFont, (unsigned font), (font)) \
    X(void, FontSlotCleared, (unsigned slot), (slot)) \
    X(bool, PromptGlyphArt, (unsigned c), (c)) \
    X(void, QueuePromptGlyph, (unsigned c, const float cell[4], float scaleX, float scaleY, float originX, float originY, \
                               int viewW, int viewH), \
      (c, cell, scaleX, scaleY, originX, originY, viewW, viewH)) \
    X(bool, HudEmitterBegin, (const void* element, const void* groupElement, const void* iface, int menu, int hasOffset, \
                              float offX, float offY, float x, float y), \
      (element, groupElement, iface, menu, hasOffset, offX, offY, x, y)) \
    X(void, HudEmitterEnd, (), ()) \
    X(void, HudEmitterPoint, (float* x, float* y), (x, y)) \
    X(void, SetKartPacks, (pmr::enh::hooks::KartPackLoadFn load, pmr::enh::hooks::KartPackScriptFn script, \
                           pmr::enh::hooks::KartPackReleaseFn release), \
      (load, script, release)) \
    X(void, InterfaceReleased, (const void* script), (script)) \
    X(unsigned, CheatLockValue, (unsigned code, unsigned index, unsigned difficulty, unsigned value, \
                                 pmr::enh::hooks::CodeVariableGet get, void* settings), \
      (code, index, difficulty, value, get, settings)) \
    X(void, BeginLockTruth, (), ()) \
    X(void, EndLockTruth, (), ()) \
    X(bool, SplitScreenCut, (int site), (site)) \
    X(unsigned, RaceKartLimit, (unsigned humans), (humans)) \
    X(void, BeginLevelConditions, (bool singlePlayerOnly), (singlePlayerOnly)) \
    X(void, EndLevelConditions, (), ()) \
    X(float, LevelCodeValue, (unsigned code, float value), (code, value)) \
    X(bool, LevelCodeSinglePlayerOnly, (unsigned code), (code)) \
    X(void, NoteSplitScreenContent, (const char* when), (when)) \
    X(unsigned, RandomSeed, (unsigned timeSeed), (timeSeed)) \
    X(void, ProbeRace, (int deltaMs, const float* karts, int count, const int* world, int worldCount), \
      (deltaMs, karts, count, world, worldCount))
