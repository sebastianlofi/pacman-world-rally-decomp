#include "game/AutoDrive.h"
#include "game/Probe.h"

#include <cmath>
#include <cstdio>
#include <sstream>

namespace pmr { namespace enh {

void AutoDrive::ResetRace()
{
    m_trail.clear();
    m_guideId = -1;
    m_sinceSample = 0;
    m_near = 0;
    m_hist.clear();
    m_histMs = m_raceMs = 0;
    m_backMs = 0;
    m_lastSteer = 0.0f;
    m_lastRaceTime = -1.0f;
    m_stillMs = 0;
    m_finished = false;
    m_out = AutoDriveOutput();
}

void AutoDrive::Reset()
{
    ResetRace();
}

std::string AutoDrive::TrailText() const
{
    std::string out;
    char line[64];
    for (const Pt& p : m_trail) {
        std::snprintf(line, sizeof line, "%.2f %.2f\n", p.x, p.z);
        out += line;
    }
    return out;
}

bool AutoDrive::LoadTrailText(const std::string& text)
{
    m_fixed.clear();
    std::istringstream in(text);
    float x = 0.0f, z = 0.0f;
    while (in >> x >> z)
        m_fixed.push_back({ x, z });
    m_guideId = -1;   // the next frame chooses its guide again
    return !m_fixed.empty();
}

void AutoDrive::Feed(int deltaMs, const float* karts, int count)
{
    m_out = AutoDriveOutput();
    if (!karts || count <= 0)
        return;
    const float* locals[16];
    int localCount = 0;
    const float* guide = nullptr;
    const float* best = nullptr;
    for (int i = 0; i < count; i++) {
        const float* k = karts + i * kProbeKartValues;
        if (k[kProbeLocal] != 0.0f) {
            if (localCount < 16) {   // ascending player id
                int j = localCount++;
                while (j > 0 && locals[j - 1][kProbeId] > k[kProbeId]) {
                    locals[j] = locals[j - 1];
                    j--;
                }
                locals[j] = k;
            }
            continue;
        }
        if ((int)k[kProbeId] == m_guideId)
            guide = k;
        if (!best || k[kProbeRacePos] < best[kProbeRacePos])
            best = k;
    }
    if (m_local >= localCount)
        return;
    const float* me = locals[m_local];
    // A new race (retry, next race of a cup): the race time went back.
    const float raceTime = me[kProbeRaceTime];
    if (m_lastRaceTime > 0.0f && raceTime < m_lastRaceTime) {
        ResetRace();
        guide = nullptr;
    }
    const bool useFixed = !best && !m_fixed.empty();
    if (!best && !useFixed)
        return;
    if (useFixed) {
        if (m_guideId != kFixedGuide) {   // no CPU kart: follow the loaded trail from its start
            ResetRace();
            m_guideId = kFixedGuide;
        }
    } else if (!guide) {   // first frame of a race (or the guide left): the best-placed CPU kart, a new trail
        ResetRace();
        guide = best;
        m_guideId = (int)best[kProbeId];
    }
    // Finished: the kart's race time has stopped (it freezes at the finish line) -> nothing held any more.
    if (raceTime > 0.0f && raceTime == m_lastRaceTime) {
        m_stillMs += deltaMs > 0 ? deltaMs : 0;
        if (m_stillMs >= kFinishedMs)
            m_finished = true;
    } else {
        m_stillMs = 0;
        m_finished = false;   // running again (a pause also stops the race time)
    }
    m_lastRaceTime = raceTime;
    if (m_finished)
        return;
    if (!useFixed) {
        m_sinceSample += deltaMs > 0 ? deltaMs : 0;
        if (m_trail.empty() || m_sinceSample >= kSampleMs) {
            m_trail.push_back({ guide[kProbeX], guide[kProbeZ] });
            m_sinceSample = 0;
        }
    }
    const std::vector<Pt>& trail = useFixed ? m_fixed : m_trail;
    m_out.valid = true;
    m_out.accelerate = true;

    float px = me[kProbeX], pz = me[kProbeZ];
    float vx = me[kProbeVX], vz = me[kProbeVZ];
    float speed = std::sqrt(vx * vx + vz * vz);

    // Nearest trail point, searched forward from the last one (the trail only grows ahead of us).
    size_t end = trail.size();
    size_t from = m_near, to = m_near + 200 < end ? m_near + 200 : end;
    float bestD = 1e30f;
    for (size_t i = from; i < to; i++) {
        float dx = trail[i].x - px, dz = trail[i].z - pz;
        float d = dx * dx + dz * dz;
        if (d < bestD) {
            bestD = d;
            m_near = i;
        }
    }
    size_t ahead = m_near + kLookAheadMs / kSampleMs;
    float tx, tz;
    if (ahead < end) {
        tx = trail[ahead].x;
        tz = trail[ahead].z;
    } else if (guide) {
        float gx = guide[kProbeX] - px, gz = guide[kProbeZ] - pz;
        if (end >= 2 && gx * gx + gz * gz < kCatchUpDistance * kCatchUpDistance) {
            // Caught up with the guide: coast on along its last heading and let it lead (steering at the
            // guide itself would turn a kart that drew level round towards it, the wrong way up the track).
            float sx = trail[end - 1].x - trail[end - 2].x, sz = trail[end - 1].z - trail[end - 2].z;
            float sl = std::sqrt(sx * sx + sz * sz);
            if (sl < 1e-4f) {
                sx = vx;
                sz = vz;
                sl = std::sqrt(sx * sx + sz * sz) + 1e-6f;
            }
            tx = trail[end - 1].x + sx / sl * kCatchUpDistance;
            tz = trail[end - 1].z + sz / sl * kCatchUpDistance;
            m_out.accelerate = false;
        } else {
            tx = guide[kProbeX];
            tz = guide[kProbeZ];
        }
    } else {   // past the end of a loaded trail: its last point
        tx = trail[end - 1].x;
        tz = trail[end - 1].z;
    }

    // Stuck: hardly moved in the last kStuckMs of race time -> back up with the steering at full lock the
    // other way.
    if (m_backMs > 0) {
        m_backMs -= deltaMs;
        m_out.accelerate = false;
        m_out.reverse = true;
        m_out.steer = m_lastSteer >= 0.0f ? -1.0f : 1.0f;
        if (m_backMs <= 0)
            m_hist.clear();
        return;
    }
    if (me[kProbeRaceTime] > 0.0f) {
        m_raceMs += deltaMs;
        m_histMs += deltaMs;
        if (m_histMs >= kSampleMs) {
            m_histMs = 0;
            m_hist.push_back({ px, pz });
            if (m_hist.size() > (size_t)(kStuckMs / kSampleMs))
                m_hist.erase(m_hist.begin());
        }
        if (m_hist.size() == (size_t)(kStuckMs / kSampleMs)) {
            float dx = px - m_hist.front().x, dz = pz - m_hist.front().z;
            if (dx * dx + dz * dz < kStuckDistance * kStuckDistance) {
                m_backMs = kBackMs;
                m_hist.clear();
            }
        }
    }
    if (speed < 0.5f) {
        m_out.steer = 0.0f;
        return;
    }
    float hx = vx / speed, hz = vz / speed;
    float dx = tx - px, dz = tz - pz;
    float dl = std::sqrt(dx * dx + dz * dz);
    if (dl < 1e-4f)
        return;
    dx /= dl;
    dz /= dl;
    float cross = hx * dz - hz * dx;
    float dot = hx * dx + hz * dz;
    float angle = std::atan2(cross, dot);   // radians, positive = target to one side
    float s = m_sign * angle * 2.5f;
    s = s < -1.0f ? -1.0f : (s > 1.0f ? 1.0f : s);
    m_out.steer = s;
    m_lastSteer = s;
}

AutoDrive& GetAutoDrive(int player)
{
    static AutoDrive a[kAutoDrivePlayers];
    static bool init = false;
    if (!init) {
        for (int i = 0; i < kAutoDrivePlayers; i++)
            a[i].SetLocal(i);
        init = true;
    }
    return a[player < 0 || player >= kAutoDrivePlayers ? 0 : player];
}

void FeedAutoDrives(int deltaMs, const float* karts, int count)
{
    for (int i = 0; i < kAutoDrivePlayers; i++)
        GetAutoDrive(i).Feed(deltaMs, karts, count);
}

} }
