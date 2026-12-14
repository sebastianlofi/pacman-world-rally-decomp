// Developer-only autopilot for scripted runs (PMR_ENH_DEVELOPER builds; input script command
// "autodrive on [pad]" / "autodrive off"): drives the local player's kart through a virtual gamepad so a
// whole race, its finish and the results screens can be reached without a person.
//
// Rule: the karts of a race are handed over every game frame by the dev-probe hook (game/Probe.h layout).
// The CPU kart placed best is the guide; its positions are recorded as a trail (one point per 100 ms of game
// time). The local kart steers towards the trail point about kLookAheadMs of the guide's travel beyond the
// point nearest to it (pure pursuit on the guide's line), or straight at the guide while it is still far ahead; once
// it has caught up (within kCatchUpDistance at the trail's end) it coasts along the guide's heading and lets it lead.
// Heading = the kart's own velocity on the ground plane (x / z). It always accelerates; when it has moved
// less than kStuckDistance in kStuckMs of race time (pressed against a wall), it backs
// up for kBackMs with the steering at full lock the other way, then drives on.
//
// Several local players: one instance per player
// (GetAutoDrive(player)); instance n drives the n-th local kart (ascending player id). A race without CPU karts
// (Versus) has no guide: a trail saved from another race on the same track ("autodrive trail save <file>", the CPU
// guide's line) is loaded with "autodrive trail load <file>" and followed instead. A kart whose race time has stopped
// for kFinishedMs has finished: the output is no longer valid (nothing held), so a player whose accelerate is also a
// menu button (a controller's South = Interface Accept) does not press through the results pages.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh {

struct AutoDriveOutput
{
    float steer = 0.0f;     // -1 (left) .. 1 (right): left stick x
    bool accelerate = false;
    bool reverse = false;
    bool valid = false;     // a race is running (karts seen this frame)
};

class AutoDrive
{
public:
    // One game frame: deltaMs and kProbeKartValues floats per kart (game/Probe.h).
    void Feed(int deltaMs, const float* karts, int count);
    AutoDriveOutput Output() const { return m_out; }
    void Reset();
    // +1 or -1: which way a positive cross product turns (the engine's handedness; flips the steering).
    void SetSteerSign(float s) { m_sign = s < 0.0f ? -1.0f : 1.0f; }
    // Which local kart this instance drives: 0 = the local kart with the lowest player id, 1 the next, ...
    void SetLocal(int index) { m_local = index < 0 ? 0 : index; }
    int Local() const { return m_local; }
    // The guide's trail so far as text ("x z" per line) / a trail to follow when there is no CPU kart.
    std::string TrailText() const;
    bool LoadTrailText(const std::string& text);   // false (and no fixed trail) if it holds no point
    size_t FixedTrailSize() const { return m_fixed.size(); }
    bool Finished() const { return m_finished; }

    static const int kSampleMs = 100;
    static const int kLookAheadMs = 700;
    static const int kStuckMs = 2000;
    static const int kBackMs = 1500;
    static constexpr float kStuckDistance = 60.0f;   // game units (karts drive ~250 units/s)
    static const int kFinishedMs = 600;
    static constexpr float kCatchUpDistance = 120.0f;   // closer to the guide than this at the trail's end: coast
    static const int kFixedGuide = -2;   // m_guideId while a loaded trail is followed

private:
    struct Pt { float x, z; };
    void ResetRace();
    std::vector<Pt> m_trail;
    std::vector<Pt> m_fixed;    // loaded trail (races without a CPU guide)
    int m_local = 0;
    float m_lastRaceTime = -1.0f;
    int m_stillMs = 0;
    bool m_finished = false;
    int m_guideId = -1;
    int m_sinceSample = 0;
    size_t m_near = 0;
    std::vector<Pt> m_hist;     // own position per kSampleMs, the last kStuckMs
    int m_histMs = 0;
    int m_raceMs = 0;
    int m_backMs = 0;
    float m_sign = 1.0f;
    float m_lastSteer = 0.0f;
    AutoDriveOutput m_out;
};

const int kAutoDrivePlayers = 4;
AutoDrive& GetAutoDrive(int player = 0);   // player 0-3 (instance n drives local kart n)
// One game frame for every instance (the dev-probe hook).
void FeedAutoDrives(int deltaMs, const float* karts, int count);

} }
