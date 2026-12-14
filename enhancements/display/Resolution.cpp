#include "display/Resolution.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

namespace pmr { namespace enh {

bool ParseResolution(const std::string& text, Resolution* out)
{
    const char* p = text.c_str();
    char* end = nullptr;
    long w = std::strtol(p, &end, 10);
    if (end == p)
        return false;
    p = end;
    while (*p == ' ' || *p == '\t')
        p++;
    if (*p != 'x' && *p != 'X')
        return false;
    p++;
    long h = std::strtol(p, &end, 10);
    if (end == p || w <= 0 || h <= 0 || w > 16384 || h > 16384)
        return false;
    out->width = (int)w;
    out->height = (int)h;
    return true;
}

std::string FormatResolution(const Resolution& r)
{
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d X %d", r.width, r.height);
    return buf;
}

static int Gcd(int a, int b)
{
    while (b) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}

std::string AspectLabel(int w, int h)
{
    if (w <= 0 || h <= 0)
        return "?";
    float a = (float)w / (float)h;
    struct Named { float aspect; const char* name; };
    static const Named named[] = {
        { 4.0f / 3.0f, "4:3" }, { 5.0f / 4.0f, "5:4" }, { 16.0f / 10.0f, "16:10" },
        { 16.0f / 9.0f, "16:9" }, { 21.0f / 9.0f, "21:9" }, { 32.0f / 9.0f, "32:9" },
    };
    for (const Named& n : named)
        if (std::fabs(a - n.aspect) < 0.02f)
            return n.name;
    // "21:9" monitors are really 64:27 (2560x1080) or 43:18 (3440x1440).
    if (a > 2.3f && a < 2.45f)
        return "21:9";
    int g = Gcd(w, h);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "%d:%d", w / g, h / g);
    return buf;
}

std::vector<Resolution> BuildResolutionList(const std::vector<Resolution>& displayModes, int maxW, int maxH)
{
    static const Resolution common[] = {
        { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1280, 960 }, { 1600, 1200 },      // 4:3
        { 1280, 800 }, { 1440, 900 }, { 1680, 1050 }, { 1920, 1200 }, { 2560, 1600 },  // 16:10
        { 1280, 720 }, { 1366, 768 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 },  // 16:9
        { 2560, 1080 }, { 3440, 1440 }, { 5120, 2160 },                                 // 21:9
        { 3840, 1080 }, { 5120, 1440 },                                                 // 32:9
    };
    std::vector<Resolution> all;
    for (const Resolution& r : common)
        if ((maxW <= 0 || r.width <= maxW) && (maxH <= 0 || r.height <= maxH))
            all.push_back(r);
    for (const Resolution& r : displayModes)
        all.push_back(r);
    std::sort(all.begin(), all.end(), [](const Resolution& a, const Resolution& b) {
        return a.width != b.width ? a.width < b.width : a.height < b.height;
    });
    all.erase(std::unique(all.begin(), all.end()), all.end());
    std::vector<Resolution> out;
    const Resolution* largest = nullptr;
    for (const Resolution& r : all) {
        if (r.width >= kMinListedWidth && r.height >= kMinListedHeight)
            out.push_back(r);
        if (!largest || (int64_t)r.width * r.height > (int64_t)largest->width * largest->height)
            largest = &r;
    }
    if (out.empty() && largest)
        out.push_back(*largest);
    return out;
}

} }
