#include "game/CpuRoster.h"
#include "game/DevLog.h"

#include <cstdio>
#include <string>

namespace pmr { namespace enh {

void PickCpuKartsOriginal(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out)
{
    for (uint32_t a = 0; a < slots; a++) {
        uint32_t sel = 0;
        bool done = false;
        for (uint32_t j = 0; j < count && !done; j++) {
            if (ids[j] > 100) {
                sel = j;
                if (!taken[j]) {
                    out[a] = ids[j];
                    taken[j] = 1;
                    done = true;
                }
            }
        }
        if (!done)
            out[a] = ids[sel];   // more slots than free AI karts: the last AI kart again (original)
    }
}

namespace {

// Developer log (game/DevLog.h): "cpu-roster seed S slots N pack (* = taken) [id id* ...] -> [id ...]".
void LogPick(const char* what, const uint32_t* ids, uint32_t count, const char* takenBefore, uint32_t slots,
             const uint32_t* out, uint32_t seed)
{
    if (!devlog::Enabled())
        return;
    std::string line;
    char b[32];
    for (uint32_t j = 0; j < count; j++) {
        std::snprintf(b, sizeof b, "%s%u%s", j ? " " : "", ids[j], takenBefore[j] ? "*" : "");
        line += b;
    }
    line += "] -> [";
    for (uint32_t a = 0; a < slots; a++) {
        std::snprintf(b, sizeof b, "%s%u", a ? " " : "", out[a]);
        line += b;
    }
    devlog::Printf("%s seed %u slots %u pack (* = taken) [%s]", what, seed, slots, line.c_str());
}

}

void PickCpuKarts(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out, uint32_t seed)
{
    std::string before(taken, taken + count);
    PickCpuKartsImpl(ids, count, taken, slots, out, seed);
    LogPick("cpu-roster", ids, count, before.data(), slots, out, seed);
}

void PickCpuKartsImpl(const uint32_t* ids, uint32_t count, char* taken, uint32_t slots, uint32_t* out, uint32_t seed)
{
    // Small LCG (Numerical Recipes constants) seeded from the game's generator.
    uint32_t state = seed * 2654435761u + 0x9E3779B9u;
    auto next = [&state](uint32_t n) -> uint32_t {
        state = state * 1664525u + 1013904223u;
        return n ? (uint32_t)(((uint64_t)(state >> 8) * n) >> 24) : 0;
    };
    uint32_t last = 0;
    bool anyAi = false;
    for (uint32_t j = 0; j < count; j++)
        if (ids[j] > 100) {
            last = j;
            anyAi = true;
        }
    for (uint32_t a = 0; a < slots; a++) {
        uint32_t free = 0;
        for (uint32_t j = 0; j < count; j++)
            if (ids[j] > 100 && !taken[j])
                free++;
        if (free == 0) {
            out[a] = anyAi ? ids[last] : (count ? ids[0] : 0);   // original fallback
            continue;
        }
        uint32_t k = next(free);
        for (uint32_t j = 0; j < count; j++) {
            if (ids[j] > 100 && !taken[j]) {
                if (k == 0) {
                    out[a] = ids[j];
                    taken[j] = 1;
                    break;
                }
                k--;
            }
        }
    }
}

} }
