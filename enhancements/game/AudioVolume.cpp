#include "game/AudioVolume.h"

#include <atomic>
#include <cmath>
#include <cstdlib>

namespace pmr { namespace enh { namespace volume {

namespace {

int Clamp(int v, int lo, int hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

int Ch(int channel)
{
    return channel == kSfx ? kSfx : kMusic;
}

std::atomic<float> g_userGain[2] = { { 1.0f }, { 1.0f } };

}

float Gain(int v)
{
    float f = (float)Clamp(v, 0, kMax) / (float)kMax;
    return f * f;
}

int ProfilePercent(int v)
{
    v = Clamp(v, 0, kMax);
    if (v == 0)
        return 0;
    int p = (v * v + kMax / 2) / kMax;   // v^2 / 100, rounded
    return p < 1 ? 1 : p;
}

int NearestVolume(int percent)
{
    percent = Clamp(percent, 0, 100);
    int best = 0;
    double bestErr = 1e9;
    for (int v = 0; v <= kMax; v++) {
        double err = std::fabs((double)v * v / kMax - percent);
        if (err < bestErr) {   // ties keep the lower value
            bestErr = err;
            best = v;
        }
    }
    return best;
}

bool Matches(int percent, int v)
{
    return ProfilePercent(v) == percent || NearestVolume(percent) == Clamp(v, 0, kMax);
}

int Step(int value, int delta)
{
    value = Clamp(value, 0, kMax);
    if (delta == 0)
        return value;
    if (delta >= 50 || delta <= -50)
        return kDefault;
    if (delta > 0)
        return Clamp((value / kStep + 1) * kStep, 0, kMax);
    return Clamp(value % kStep ? value / kStep * kStep : value - kStep, 0, kMax);
}

bool RepeatStops(int value, int delta)
{
    return delta == 0 || delta >= 50 || delta <= -50 || Step(value, delta) == Clamp(value, 0, kMax);
}

int PercentFromMaster(unsigned master)
{
    for (int p = 0; p <= 100; p++)
        if ((unsigned)(int)((float)(p * 0x7FFF) * 0.01f) == master)   // the original's conversion, bit for bit
            return p;
    return Clamp((int)std::lround((double)master * 100.0 / 32767.0), 0, 100);
}

const char* SourceName(Source s)
{
    switch (s) {
    case Source::Stored: return "stored";
    case Source::NewDefault: return "nothing stored: default";
    case Source::FromSettingsIni: return "converted from Settings.ini";
    case Source::Migrated: return "converted from the profile";
    case Source::OldDefaults: return "old defaults -> 50";
    }
    return "?";
}

namespace {

bool OriginalDefaults(const int percent[2])
{
    return percent[kMusic] == kOriginalDefault[kMusic] && percent[kSfx] == kOriginalDefault[kSfx];
}

}

void OnProfileDefaults(State* s, int percent[2], Source why[2])
{
    for (int c = 0; c < 2; c++)
        percent[c] = Clamp(percent[c], 0, 100);
    bool defaults = OriginalDefaults(percent);
    for (int c = 0; c < 2; c++) {
        if (s->stored[c]) {
            why[c] = Source::Stored;
            percent[c] = ProfilePercent(s->value[c]);
            continue;
        }
        s->stored[c] = true;
        if (!defaults) {
            // Settings.ini sets volumes of its own (the original launcher's [Audio]): keep their loudness.
            s->value[c] = NearestVolume(percent[c]);
            why[c] = Source::FromSettingsIni;
            continue;
        }
        s->value[c] = kDefault;
        why[c] = Source::NewDefault;
        percent[c] = ProfilePercent(kDefault);
    }
}

void OnProfileLoaded(State* s, int percent[2], Source why[2])
{
    for (int c = 0; c < 2; c++)
        percent[c] = Clamp(percent[c], 0, 100);
    bool own = true;
    for (int c = 0; c < 2; c++)
        own = own && s->stored[c] && Matches(percent[c], s->value[c]);
    if (OriginalDefaults(percent) && !own) {
        // The save still holds the original's built-in defaults, never changed: the new default. The profile gets its
        // percent, so the next load matches (a percent of 80 is never written for a fine value).
        for (int c = 0; c < 2; c++) {
            s->value[c] = kDefault;
            s->stored[c] = true;
            why[c] = Source::OldDefaults;
            percent[c] = ProfilePercent(kDefault);
        }
        return;
    }
    for (int c = 0; c < 2; c++) {
        if (s->stored[c] && Matches(percent[c], s->value[c])) {
            why[c] = Source::Stored;
            continue;
        }
        s->value[c] = NearestVolume(percent[c]);
        s->stored[c] = true;
        why[c] = Source::Migrated;
    }
}

int OnRead(State* s, int channel, int percent, bool* changed)
{
    int c = Ch(channel);
    *changed = false;
    if (!Matches(Clamp(percent, 0, 100), s->value[c])) {
        s->value[c] = NearestVolume(percent);
        s->stored[c] = true;
        *changed = true;
    }
    return s->value[c];
}

int OnSet(State* s, int channel, int value)
{
    int c = Ch(channel);
    s->value[c] = Clamp(value, 0, kMax);
    s->stored[c] = true;
    return ProfilePercent(s->value[c]);
}

void SetUserGain(int channel, float gain)
{
    g_userGain[Ch(channel)].store(gain < 0.0f ? 0.0f : (gain > 1.0f ? 1.0f : gain), std::memory_order_relaxed);
}

float UserGain(int channel)
{
    return g_userGain[Ch(channel)].load(std::memory_order_relaxed);
}

bool MenuRepeat::Go(const void* rule, int state, uint64_t nowMs, bool stop)
{
    if (state == 3) {   // pressed this frame: the original's own trigger
        m_rule = rule;
        m_next = nowMs + kRepeatDelayMs;
        return true;
    }
    if (rule != m_rule)
        return false;
    if (state != 2) {   // released
        m_rule = nullptr;
        return false;
    }
    if (nowMs < m_next || stop)
        return false;
    m_next = nowMs + kRepeatIntervalMs;
    return true;
}

} } }
