#include "game/Probe.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <cstdio>

namespace pmr { namespace enh {

bool ProbeAccumulator::Frame(uint64_t wallMs, int deltaMs, const float* karts, int count, std::string* line,
                             const int* world, int worldCount, std::string* events)
{
    if (m_frames == 0) {
        m_min = m_max = deltaMs;
        m_sum = 0;
        m_zero = 0;
        m_particleSum = 0;
    }
    m_frames++;
    m_min = deltaMs < m_min ? deltaMs : m_min;
    m_max = deltaMs > m_max ? deltaMs : m_max;
    m_sum += deltaMs;
    m_zero += deltaMs == 0;
    m_gameMs += (uint64_t)(deltaMs > 0 ? deltaMs : 0);
    if (world && worldCount > kProbeParticles)
        m_particleSum += world[kProbeParticles];
    char buf[256];
    if (events) {
        auto ev = [&](const char* what) {
            std::snprintf(buf, sizeof(buf), "ev wall %llu game %llu %s\n", (unsigned long long)wallMs,
                          (unsigned long long)m_gameMs, what);
            *events += buf;
        };
        char what[128];
        for (int k = 0; karts && k < count; k++) {
            const float* v = karts + (size_t)k * kProbeKartValues;
            int id = (int)v[kProbeId];
            KartState now;
            now.air = v[kProbeWheels] == 0.0f;
            now.turbo = (int)v[kProbeTurbo];
            now.respawn = (int)v[kProbeRespawn];
            now.lap = (int)v[kProbeLaps];
            now.weapon = (int)v[kProbeWeapon];
            now.slide = (int)v[kProbeSlide];
            now.teleport = (int)v[kProbeTeleport];
            for (int i = 0; i < kProbeKartValues; i++)
                now.nonfinite |= !std::isfinite(v[i]);
            if (!m_raceStarted && v[kProbeLocal] != 0.0f && v[kProbeRaceTime] > 0.0f) {
                m_raceStarted = true;
                ev("race start");
            }
            auto it = m_karts.find(id);
            if (it == m_karts.end()) {
                m_karts[id] = now;
                continue;
            }
            KartState& was = it->second;
            const char* tag = v[kProbeLocal] != 0.0f ? "*" : "";
            if (now.air != was.air) {
                std::snprintf(what, sizeof(what), "k%d%s air %d y %.2f vy %.3f", id, tag, now.air, v[kProbeY], v[kProbeVY]);
                ev(what);
            }
            if ((now.turbo != 0) != (was.turbo != 0)) {
                std::snprintf(what, sizeof(what), "k%d%s turbo %d", id, tag, now.turbo);
                ev(what);
            }
            if ((now.respawn > 0) != (was.respawn > 0) || now.respawn > was.respawn) {
                std::snprintf(what, sizeof(what), "k%d%s respawn %d", id, tag, now.respawn > 0 ? now.respawn : 0);
                ev(what);
            }
            if (now.teleport != was.teleport) {
                std::snprintf(what, sizeof(what), "k%d%s teleport %d", id, tag, now.teleport);
                ev(what);
            }
            if (now.nonfinite != was.nonfinite) {
                std::snprintf(what, sizeof(what), "k%d%s %s", id, tag, now.nonfinite ? "NONFINITE" : "finite");
                ev(what);
            }
            if (now.lap != was.lap) {
                std::snprintf(what, sizeof(what), "k%d%s lap %d t %d", id, tag, now.lap, (int)v[kProbeRaceTime]);
                ev(what);
            }
            if (now.weapon != was.weapon) {
                std::snprintf(what, sizeof(what), "k%d%s weapon %d", id, tag, now.weapon);
                ev(what);
            }
            if (now.slide != was.slide) {
                std::snprintf(what, sizeof(what), "k%d%s slide %d", id, tag, now.slide);
                ev(what);
            }
            was = now;
        }
        auto items = [&](int first, const char* name, std::vector<int>* prev) {
            if (!world || worldCount < first + kProbeItemSlots)
                return;
            if ((int)prev->size() != kProbeItemSlots)
                prev->assign((size_t)kProbeItemSlots, 0);
            for (int i = 0; i < kProbeItemSlots; i++) {
                int t = world[first + i];
                t = t > 0 ? t : 0;
                if ((t > 0) != ((*prev)[i] > 0) || t > (*prev)[i]) {
                    std::snprintf(what, sizeof(what), "item %d %s %d", i, name, t);
                    ev(what);
                }
                (*prev)[i] = t;
            }
        };
        items(kProbeItemsFirst, "respawn", &m_items);
        items(kProbeItemLifeFirst, "life", &m_life);
        if (world && worldCount >= kProbeItemTileFirst + kProbeItemSlots) {
            std::vector<int> now;
            for (int i = 0; i < kProbeItemSlots; i++)
                if (world[kProbeItemTileFirst + i] >= 0)
                    now.push_back(world[kProbeItemTileFirst + i]);
            std::sort(now.begin(), now.end());
            now.erase(std::unique(now.begin(), now.end()), now.end());
            if (m_tilesSeen) {
                std::vector<int> gone, back;
                std::set_difference(m_tiles.begin(), m_tiles.end(), now.begin(), now.end(), std::back_inserter(gone));
                std::set_difference(now.begin(), now.end(), m_tiles.begin(), m_tiles.end(), std::back_inserter(back));
                for (int t : gone) {
                    std::snprintf(what, sizeof(what), "tile %d hidden 1", t);
                    ev(what);
                }
                for (int t : back) {
                    std::snprintf(what, sizeof(what), "tile %d hidden 0", t);
                    ev(what);
                }
            }
            m_tiles.swap(now);
            m_tilesSeen = true;
        }
    }
    if (m_gameMs < m_nextMs)
        return false;
    m_nextMs = (m_gameMs / m_period + 1) * m_period;
    std::snprintf(buf, sizeof(buf), "wall %llu game %llu frames %d dt %d %d %.3f zero %d karts %d",
                  (unsigned long long)wallMs, (unsigned long long)m_gameMs, m_frames, m_min, m_max,
                  (double)m_sum / m_frames, m_zero, count);
    std::string out = buf;
    if (world && worldCount > kProbeParticles) {
        int hidden = 0;
        for (int i = kProbeItemsFirst; i < kProbeItemsFirst + kProbeItemSlots && i < worldCount; i++)
            hidden += world[i] > 0;
        std::snprintf(buf, sizeof(buf), " parts %.1f hidden %d tiles %d", (double)m_particleSum / m_frames, hidden,
                      (int)m_tiles.size());
        out += buf;
    }
    for (int k = 0; karts && k < count; k++) {
        const float* v = karts + (size_t)k * kProbeKartValues;
        bool finite = true;
        for (int i = 0; i < kProbeKartValues; i++)
            finite = finite && std::isfinite(v[i]);
        float speed = std::sqrt(v[kProbeVX] * v[kProbeVX] + v[kProbeVY] * v[kProbeVY] + v[kProbeVZ] * v[kProbeVZ]);
        std::snprintf(buf, sizeof(buf), " | k%d%s pos %d lap %d t %d xyz %.2f %.2f %.2f v %.3f turbo %d wpn %d slide %d anim %d"
                      " air %d resp %d%s",
                      (int)v[kProbeId], v[kProbeLocal] != 0.0f ? "*" : "", (int)v[kProbeRacePos], (int)v[kProbeLaps],
                      (int)v[kProbeRaceTime], v[kProbeX], v[kProbeY], v[kProbeZ], speed, (int)v[kProbeTurbo],
                      (int)v[kProbeWeapon], (int)v[kProbeSlide], (int)v[kProbeAnim], (int)(v[kProbeWheels] == 0.0f),
                      (int)v[kProbeRespawn], finite ? "" : " NONFINITE");
        out += buf;
    }
    m_frames = 0;
    *line = out;
    return true;
}

} }
