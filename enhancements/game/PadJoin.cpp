#include "game/PadJoin.h"

#include <algorithm>
#include <cmath>

namespace pmr { namespace enh { namespace join {

void MenuTracker::Created(const void* page, bool selectable)
{
    if (page && selectable)
        m_pages.push_back(page);
}

void MenuTracker::Released(const void* page)
{
    std::vector<const void*>::iterator it = std::find(m_pages.begin(), m_pages.end(), page);
    if (it != m_pages.end())
        m_pages.erase(it);
}

MenuTracker& Menus()
{
    static MenuTracker m;
    return m;
}

void JoinTargets(const EnhancedSettings& s, const int routed[kMaxLocalPlayers], int slot, int* primary, int* second)
{
    *primary = 0;
    *second = 0;
    // A device of the player's own, not counting this controller.
    auto ownPad = [&](int p) {
        return (s.devices[p].pad > 0 && s.devices[p].pad != slot + 1) || (routed[p] >= 0 && routed[p] != slot);
    };
    auto hasDevice = [&](int p) { return s.devices[p].keyboard || ownPad(p); };
    bool others = false;
    for (int p = 1; p < kMaxLocalPlayers; p++)
        others |= hasDevice(p);
    if (!ownPad(0) && !others) {
        *primary = 1;
        *second = s.devices[0].keyboard ? 2 : 0;
        return;
    }
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (!hasDevice(p)) {
            *primary = p + 1;
            return;
        }
}

bool PadJoin::Claimed(const EnhancedSettings& s, int slot)
{
    for (int p = 0; p < kMaxLocalPlayers; p++)
        if (s.devices[p].pad == slot + 1)
            return true;
    return false;
}

void PadJoin::Info(ToastKind kind, int slot, int player, const std::string& name, uint64_t nowMs)
{
    // One toast per controller: a newer one replaces an older one (a quick unplug / replug shows the last state).
    for (size_t i = 0; i < m_infos.size(); i++)
        if (m_infos[i].slot == slot) {
            m_infos.erase(m_infos.begin() + (long)i);
            break;
        }
    Toast t;
    t.kind = kind;
    t.slot = slot;
    t.player = player;
    t.name = name;
    t.start = nowMs;
    t.end = nowMs + kInfoMs;
    m_infos.push_back(t);
    if (m_infos.size() > 4)
        m_infos.erase(m_infos.begin());
}

void PadJoin::Update(uint64_t nowMs, const SlotView pads[kMaxLocalPlayers], const EnhancedSettings& s,
                     const int routed[kMaxLocalPlayers], bool offersAllowed)
{
    for (int slot = 0; slot < kMaxLocalPlayers; slot++) {
        const bool c = pads[slot].connected;
        if (c && !m_connected[slot]) {
            m_names[slot] = pads[slot].name;
            int owner = 0;
            for (int p = 0; p < kMaxLocalPlayers && !owner; p++)
                if (s.devices[p].pad == slot + 1)
                    owner = p + 1;
            // An Auto player's controller back in its slot drives that player again (ResolvePadSlots `held`).
            const int lost = m_lostBy[slot];
            m_lostBy[slot] = 0;
            if (!owner && lost && routed[lost - 1] == slot)
                owner = lost;
            if (owner) {
                Info(ToastKind::Reconnected, slot, owner, m_names[slot], nowMs);
                Event("reconnected player " + std::to_string(owner) + " slot " + std::to_string(slot + 1));
            } else if (std::find(m_queue.begin(), m_queue.end(), slot) == m_queue.end()) {
                m_queue.push_back(slot);
                Event(std::string(m_started ? "connected" : "connected at start") + " slot " + std::to_string(slot + 1) +
                      ", offer waits");
            }
        } else if (!c && m_connected[slot]) {
            int player = 0;
            for (int p = 0; p < kMaxLocalPlayers && !player; p++)
                if (m_lastRouted[p] == slot)
                    player = p + 1;
            if (player)
                Info(ToastKind::Disconnected, slot, player, m_names[slot], nowMs);
            m_lostBy[slot] = player;
            m_queue.erase(std::remove(m_queue.begin(), m_queue.end(), slot), m_queue.end());
            if (m_offer.slot == slot)
                m_offer = Toast();
            m_hold[slot] = false;
            Event("disconnected slot " + std::to_string(slot + 1) + (player ? ", player " + std::to_string(player) : std::string()));
        }
        m_connected[slot] = c;
    }
    m_started = true;
    // Offers whose controller a player chose some other way (the Controls screen) go.
    for (size_t i = 0; i < m_queue.size();)
        if (Claimed(s, m_queue[i]))
            m_queue.erase(m_queue.begin() + (long)i);
        else
            i++;
    if (m_offer.slot >= 0) {
        if (Claimed(s, m_offer.slot)) {
            m_offer = Toast();
        } else if (nowMs >= m_offer.end) {
            Event("offer slot " + std::to_string(m_offer.slot + 1) + " ignored");
            m_offer = Toast();
        } else if (!offersAllowed) {   // a race started (or the Controls screen opened): it comes back in a menu
            m_queue.insert(m_queue.begin(), m_offer.slot);
            Event("offer slot " + std::to_string(m_offer.slot + 1) + " put back (no menu)");
            m_offer = Toast();
        }
    }
    while (m_offer.slot < 0 && offersAllowed && !m_queue.empty()) {
        const int slot = m_queue.front();
        m_queue.erase(m_queue.begin());
        int primary = 0, second = 0;
        JoinTargets(s, routed, slot, &primary, &second);
        if (!primary) {
            Event("connected slot " + std::to_string(slot + 1) + ": every player has a device, no offer");
            continue;
        }
        m_offer.kind = ToastKind::Offer;
        m_offer.slot = slot;
        m_offer.player = primary;
        m_offer.second = second;
        m_offer.name = m_names[slot];
        m_offer.start = nowMs;
        m_offer.end = nowMs + kOfferMs;
        Event("offer slot " + std::to_string(slot + 1) + " to player " + std::to_string(primary) +
              (second ? " (Y: player " + std::to_string(second) + ")" : std::string()));
    }
    for (size_t i = 0; i < m_infos.size();)
        if (nowMs >= m_infos[i].end)
            m_infos.erase(m_infos.begin() + (long)i);
        else
            i++;
    for (int p = 0; p < kMaxLocalPlayers; p++)
        m_lastRouted[p] = routed[p];
}

bool PadJoin::OnPadButton(int slot, PadButton x, uint64_t nowMs, EnhancedSettings* s)
{
    if (m_offer.slot < 0 || slot != m_offer.slot)
        return false;
    int player = 0;
    if (x == PadButton::South)
        player = m_offer.player;
    else if (x == PadButton::North && m_offer.second)
        player = m_offer.second;
    if (!player)
        return false;
    AssignPad(s->devices, player, slot + 1);
    if (s->gamepad[player - 1].Empty())
        ResetBindings(s, player, DeviceKind::Gamepad);   // a controller with nothing bound would do nothing
    const std::string name = m_offer.name;
    m_offer = Toast();
    m_hold[slot] = true;
    Info(ToastKind::Joined, slot, player, name, nowMs);
    Event("joined player " + std::to_string(player) + " slot " + std::to_string(slot + 1));
    return true;
}

bool PadJoin::Masks(int slot, PadButton x) const
{
    if (slot < 0 || slot >= kMaxLocalPlayers)
        return false;
    if (m_hold[slot] && (x == PadButton::South || x == PadButton::North))
        return true;
    return m_offer.slot == slot && (x == PadButton::South || (x == PadButton::North && m_offer.second));
}

void PadJoin::ReleaseInput(int slot, bool anyDown)
{
    if (slot >= 0 && slot < kMaxLocalPlayers && !anyDown)
        m_hold[slot] = false;
}

PadJoin& Join()
{
    static PadJoin j;
    return j;
}

// ---- toasts ------------------------------------------------------------------------------------------------------

namespace {

const OverlayColor kGold(255, 214, 58), kOrange(240, 132, 16), kCream(255, 246, 214), kMuted(172, 180, 222);
const OverlayColor kGreen(90, 226, 110), kRed(240, 90, 80), kKeyCap(70, 78, 120);

OverlayColor Fade(OverlayColor c, float f)
{
    return c.WithAlpha((unsigned char)std::lround(c.a * f));
}

std::string ShownName(const std::string& name, int slot)
{
    std::string n = SanitizeOverlayText(name);
    while (!n.empty() && n.back() == ' ')
        n.pop_back();
    return n.empty() ? "CONTROLLER " + std::to_string(slot + 1) : n;
}

// A button of the toast's controller as its image (or a text key cap), height h; returns the width.
float Button(OverlayCanvas* c, const controls::PadView& pad, FaceMapping mapping, const GlyphAtlas* atlas, PadButton b,
             float x, float y, float h, float fade)
{
    Binding bind;
    bind.kind = Binding::Button;
    bind.button = b;
    const controls::BindingGlyph g = controls::PadBindingGlyph(bind, pad, mapping, atlas);
    if (!g.image.empty()) {
        c->Image(OverlayRect(x, y, h * g.aspect, h), g.image, OverlayColor(255, 255, 255, (unsigned char)std::lround(255 * fade)));
        return h * g.aspect;
    }
    const float ts = h * 0.5f;
    const float w = std::max(h, c->TextWidth(g.label, ts) + h * 0.5f);
    c->Rect(OverlayRect(x, y, w, h), h * 0.5f, Fade(kKeyCap, fade));
    c->Text(x + w * 0.5f, y + (h - ts) * 0.5f, ts, g.label, Fade(kCream, fade), OverlayAlign::Center);
    return w;
}

}

int BuildToasts(const PadJoin& j, const controls::DeviceView& dv, const GlyphAtlas* atlas, int width, int height,
                float hud, uint64_t nowMs, OverlayCanvas* canvas, std::vector<OverlayRect>* boxes, float displayScale)
{
    canvas->Clear();
    if (boxes)
        boxes->clear();
    if (width <= 0 || height <= 0)
        return 0;
    const float W = (float)width, H = (float)height;
    // The HUD's unit, but never so small that the cards' smallest text (7 units) is under kMinTextPx logical pixels,
    // as long as a card (270 units and its two 10-unit margins) still fits the window's width.
    const float minU = std::min(kMinTextPx * (displayScale > 0 ? displayScale : 1.0f) / 7.0f, W / 290.0f);
    const float u = std::max(std::max(0.25f, H / 480.0f * (hud > 0 ? hud : 1.0f)), minU);
    canvas->SetLightBelow(controls::kLightBelow * u);
    const float margin = 10 * u;
    const float tw = std::min(W - 2 * margin, 270 * u);
    const float x = W - margin - tw;
    float y = margin;
    int drawn = 0;
    auto fadeOf = [&](const Toast& t) {
        const float in = std::min(1.0f, (float)(nowMs - std::min(nowMs, t.start)) / 150.0f);
        const float out = t.end > nowMs ? std::min(1.0f, (float)(t.end - nowMs) / 300.0f) : 0.0f;
        return std::max(0.0f, std::min(in, out));
    };
    auto card = [&](const OverlayRect& r, OverlayColor accent, float f) {
        canvas->Rect(OverlayRect(r.x + 2 * u, r.y + 3 * u, r.w, r.h), 8 * u, Fade(OverlayColor(0, 0, 20, 110), f));
        canvas->Rect(r, 8 * u, Fade(accent, f));
        canvas->Rect(OverlayRect(r.x + 1.5f * u, r.y + 1.5f * u, r.w - 3 * u, r.h - 3 * u), 6.5f * u,
                     Fade(OverlayColor(18, 24, 66, 240), f), Fade(OverlayColor(6, 8, 30, 240), f));
    };
    if (const Toast* o = j.Offer()) {
        const float f = fadeOf(*o);
        const controls::PadView& pad = dv.pads[o->slot];
        const OverlayRect r(x, y, tw, 66 * u);
        card(r, kGold, f);
        const float tx = r.x + 10 * u, tr = r.Right() - 10 * u;
        // "CONTROLLER CONNECTED", its name, "(A) JOIN AS PLAYER 1   (Y) PLAYER 2", the time left.
        canvas->Text(tx, r.y + 7 * u, 7 * u, "CONTROLLER CONNECTED", Fade(kMuted, f));
        canvas->Text(tx, r.y + 19 * u, 9 * u, canvas->Fit(ShownName(o->name, o->slot), 9 * u, tr - tx), Fade(kGold, f));
        const float bh = 18 * u, by = r.y + 34 * u, ts = 8.5f * u;
        float bx = tx;
        bx += Button(canvas, pad, dv.faceMapping, atlas, PadButton::South, bx, by, bh, f) + 4 * u;
        bx += canvas->Text(bx, by + (bh - ts) * 0.5f, ts, "JOIN AS PLAYER " + std::to_string(o->player), Fade(kCream, f));
        if (o->second) {
            bx += 10 * u;
            bx += Button(canvas, pad, dv.faceMapping, atlas, PadButton::North, bx, by, bh, f) + 4 * u;
            canvas->Text(bx, by + (bh - ts) * 0.5f, ts, "PLAYER " + std::to_string(o->second), Fade(kCream, f));
        }
        // Time left.
        const float left = o->end > nowMs ? (float)(o->end - nowMs) / (float)PadJoin::kOfferMs : 0.0f;
        canvas->Rect(OverlayRect(tx, r.Bottom() - 8 * u, (tr - tx) * std::min(1.0f, left), 2 * u), 1 * u, Fade(kOrange, f));
        if (boxes)
            boxes->push_back(r);
        y += r.h + 6 * u;
        drawn++;
    }
    for (size_t i = j.Infos().size(); i-- > 0;) {   // newest first
        const Toast& t = j.Infos()[i];
        const float f = fadeOf(t);
        const OverlayRect r(x, y, tw, 36 * u);
        const OverlayColor accent = t.kind == ToastKind::Disconnected ? kRed : t.kind == ToastKind::Joined ? kGreen : kGold;
        card(r, accent, f);
        const float tx = r.x + 20 * u, tr = r.Right() - 10 * u;
        canvas->Rect(OverlayRect(r.x + 8 * u, r.y + 8.5f * u, 6 * u, 6 * u), 3 * u, Fade(accent, f));
        // "PLAYER 2  DISCONNECTED" over the controller's name.
        const char* what = t.kind == ToastKind::Joined ? "JOINED" : t.kind == ToastKind::Reconnected ? "RECONNECTED" : "DISCONNECTED";
        const float pw = canvas->Text(tx, r.y + 7 * u, 9 * u, "PLAYER " + std::to_string(t.player), Fade(kCream, f));
        canvas->Text(tx + pw + 6 * u, r.y + 7 * u, 9 * u, what, Fade(accent, f));
        canvas->Text(tx, r.y + 21 * u, 7 * u, canvas->Fit(ShownName(t.name, t.slot), 7 * u, tr - tx), Fade(kMuted, f));
        if (boxes)
            boxes->push_back(r);
        y += r.h + 6 * u;
        drawn++;
    }
    return drawn;
}

} } }
