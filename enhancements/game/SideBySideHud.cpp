#include "game/SideBySideHud.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace pmr { namespace enh {

namespace {

const float kTouch = 4.0f;       // parts this close (design units) belong together: the fruit row's gaps are 2.6 / 3.5
const float kTextTouch = 20.0f;  // text points ("LAP", "5", "/", "5": 17 units apart)
const float kMaxShift = 320.0f;  // at most across the half (the drift meter's bar: 186 units)

float Gap(const RectF& a, const RectF& b)
{
    float gx = std::max(0.0f, std::max(a.x - b.Right(), b.x - a.Right()));
    float gy = std::max(0.0f, std::max(a.y - b.Bottom(), b.y - a.Bottom()));
    return std::max(gx, gy);
}

int Order(const RectF& a, const RectF& b)
{
    float d = a.CenterX() - b.CenterX();
    return std::fabs(d) < 0.5f ? 0 : (d < 0.0f ? -1 : 1);
}

RectF Union(const RectF& a, const RectF& b)
{
    float x0 = std::min(a.x, b.x), y0 = std::min(a.y, b.y);
    return RectF(x0, y0, std::max(a.Right(), b.Right()) - x0, std::max(a.Bottom(), b.Bottom()) - y0);
}

int Find(std::vector<int>& p, int i)
{
    while (p[i] != i)
        i = p[i] = p[p[i]];
    return i;
}

}

std::string MirrorKey(const char* container, const char* name)
{
    return std::string(container ? container : "") + "/" + (name ? name : "");
}

bool IsLapTimeText(const char* name)
{
    if (!name)
        return false;
    static const char* const kNames[] = { "firstLap_time", "secondLap_time", "thirdLap_time", "fourthLap_time", "fifthLap_time" };
    for (const char* n : kNames)
        if (!std::strcmp(name, n))
            return true;
    return false;
}

std::map<std::string, float> MirrorShifts(const std::vector<MirrorPart>& parts)
{
    std::map<std::string, float> out;
    const int n = (int)parts.size();
    std::vector<int> parent(n);
    for (int i = 0; i < n; i++)
        parent[i] = i;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++) {
            const MirrorPart& a = parts[i];
            const MirrorPart& b = parts[j];
            if (a.container != b.container || a.text != b.text)
                continue;
            float tol = a.text ? kTextTouch : kTouch;
            // Together: touching in both variants and in the same left / right order (not mirrored by the right-hand
            // variant): the place number and its suffix, the fruit row, a meter's bar and caps, the lap counter's texts.
            if (Gap(a.p1, b.p1) <= tol && Gap(a.p2, b.p2) <= tol && Order(a.p1, b.p1) == Order(a.p2, b.p2))
                parent[Find(parent, i)] = Find(parent, j);
        }
    std::map<int, std::pair<RectF, RectF>> boxes;
    for (int i = 0; i < n; i++) {
        int r = Find(parent, i);
        auto it = boxes.find(r);
        if (it == boxes.end())
            boxes[r] = std::make_pair(parts[i].p1, parts[i].p2);
        else
            it->second = std::make_pair(Union(it->second.first, parts[i].p1), Union(it->second.second, parts[i].p2));
    }
    for (int i = 0; i < n; i++) {
        const std::pair<RectF, RectF>& b = boxes[Find(parent, i)];
        // Player 1's group box [x0, x1] mirrors to [640 - x1, 640 - x0]: player 2's group goes there as it is, with
        // the edge toward the nearer side of the cell (outer / inner) matched when the two variants' boxes differ in width.
        bool outer = b.first.CenterX() < kSideBySideMirror * 0.25f;
        float dx = outer ? (kSideBySideMirror - b.first.x) - b.second.Right() : (kSideBySideMirror - b.first.Right()) - b.second.x;
        if (std::fabs(dx) <= kMaxShift)
            out[MirrorKey(parts[i].container.c_str(), parts[i].name.c_str())] = dx;
    }
    return out;
}

} }
