// Controller detection and join: toasts in the top-right corner when a controller comes or
// goes, and an offer to give a newly connected controller to a player with one button press.
//
// Rules (also in the round's notes):
//   - A controller connects that no player has chosen explicitly (PlayerDevices::pad = its slot): an offer
//     "<NAME> CONNECTED - PRESS (A) TO JOIN AS PLAYER N" for 8 s. N is the first player without a device of their own
//     (keyboard on, an explicit controller, or another controller Auto feeds them); Player 1 when Player 1 has no
//     controller of their own and no other player has a device. In that case a second choice, (Y) for Player 2, is
//     offered too when Player 1 uses the keyboard (someone on the keyboard hands the pad to a friend).
//     All four players have devices: no offer. (A) / (Y) are the buttons labelled so (Xbox positions South / North
//     after undoing the face mapping); only that controller answers.
//   - Pressing it gives the player that controller (input/Bindings.h AssignPad: explicit, someone who had chosen it
//     goes back to Any), with the default controller bindings if the player has none; a toast "PLAYER N: <NAME>"
//     confirms. Ignoring it changes nothing (Auto keeps routing pads as before).
//   - Offers show only in menus (a game page with a selectable element has been live for 0.75 s: MenuTracker; the
//     runtime waits that long so pages that flash by during start-up and loading do not count) and not while the
//     Controls screen is open; one at a time, in connection order; an offer waits until then. Controllers already
//     connected at start get theirs on the title / main menu the same way. An offer goes away when its controller
//     disconnects or a player chooses it some other way.
//   - A controller a player has chosen explicitly connects again (also one remembered from an earlier session):
//     nothing to answer, a toast "PLAYER N: <NAME> RECONNECTED". The same for a controller that comes back to the
//     Auto player it drove when it disconnected (the routing kept its slot for that player: ResolvePadSlots `held`).
//   - A controller that drove a player disconnects: "PLAYER N: <NAME> DISCONNECTED"; the player keeps the choice.
//   - Info toasts show anywhere (also in a race) for 4 s; nothing pauses.
//   - While an offer is shown, its buttons on that controller do not reach the game (the menu would also confirm),
//     and after it is answered not until they are released.
#pragma once

#include "game/ControlsScreen.h"
#include "game/Settings.h"
#include "gfx/OverlayCanvas.h"
#include "input/Bindings.h"
#include "input/PadButton.h"

#include <cstdint>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace join {

// The live game pages that have a selectable element (menus; the race HUD has none).
class MenuTracker
{
public:
    void Created(const void* page, bool selectable);
    void Released(const void* page);
    bool InMenu() const { return !m_pages.empty(); }
    size_t Count() const { return m_pages.size(); }
private:
    std::vector<const void*> m_pages;
};
MenuTracker& Menus();

struct SlotView
{
    bool connected = false;
    std::string name;
};

enum class ToastKind { Offer, Joined, Reconnected, Disconnected };

struct Toast
{
    ToastKind kind = ToastKind::Offer;
    int slot = -1;          // controller slot, 0-based
    int player = 0;         // 1-based (Offer: the first choice)
    int second = 0;         // Offer: the second choice (Y), 0 = none
    std::string name;       // the controller's name as connected
    uint64_t start = 0, end = 0;
};

// The players an offer names for controller `slot` (0-based): *primary 0 = no offer.
void JoinTargets(const EnhancedSettings& s, const int routed[kMaxLocalPlayers], int slot, int* primary, int* second);

class PadJoin
{
public:
    static const uint32_t kOfferMs = 8000, kInfoMs = 4000;

    // Once per frame, after the pads and the routing are updated. `offersAllowed`: a menu is live and the Controls
    // screen is closed.
    void Update(uint64_t nowMs, const SlotView pads[kMaxLocalPlayers], const EnhancedSettings& s,
                const int routed[kMaxLocalPlayers], bool offersAllowed);
    // A button newly pressed on controller `slot` (Xbox position). True = it answered the visible offer (`s` changed:
    // the routing and the saved settings must follow).
    bool OnPadButton(int slot, PadButton xboxPosition, uint64_t nowMs, EnhancedSettings* s);

    const Toast* Offer() const { return m_offer.slot >= 0 ? &m_offer : nullptr; }
    const std::vector<Toast>& Infos() const { return m_infos; }
    size_t Waiting() const { return m_queue.size(); }
    // The game must not see this button of this controller (Xbox position) now.
    bool Masks(int slot, PadButton xboxPosition) const;
    // Once per frame: whether any button of `slot` is down (ends the hold after an answer).
    void ReleaseInput(int slot, bool anyDown);
    // What happened last, for the developer log ("offer slot 2 to player 2 (Y: -)", "joined player 2 slot 2", ...).
    const std::string& LastEvent() const { return m_event; }
    unsigned Events() const { return m_events; }

private:
    void Info(ToastKind kind, int slot, int player, const std::string& name, uint64_t nowMs);
    void Event(const std::string& e) { m_event = e; m_events++; }
    static bool Claimed(const EnhancedSettings& s, int slot);

    bool m_started = false;
    bool m_connected[kMaxLocalPlayers] = {};
    std::string m_names[kMaxLocalPlayers];
    int m_lastRouted[kMaxLocalPlayers] = { -1, -1, -1, -1 };
    int m_lostBy[kMaxLocalPlayers] = {};   // per slot: the player its controller drove when it disconnected (0 none)
    std::vector<int> m_queue;           // slots waiting for their offer
    Toast m_offer;                      // slot -1 = none shown
    std::vector<Toast> m_infos;
    bool m_hold[kMaxLocalPlayers] = {};  // answered: South / North masked until released
    std::string m_event;
    unsigned m_events = 0;
};

PadJoin& Join();   // the one the runtime uses

// The cards' smallest text (a capital, in logical pixels: drawable pixels / the display scale) at any HUD size; the
// cards grow to keep it, up to the window's width (a card is 290 units with its margins).
const float kMinTextPx = 13.0f;

// Lays the toasts out in the top-right corner (newest info toasts under the offer), scaled like the Controls screen but
// never smaller than kMinTextPx allows (`displayScale`: drawable pixels per logical pixel). Small text is light
// (controls::kLightBelow). Returns the number of toasts drawn; `boxes` (optional) gets their rectangles.
int BuildToasts(const PadJoin& j, const controls::DeviceView& dv, const GlyphAtlas* atlas, int width, int height,
                float hud, uint64_t nowMs, OverlayCanvas* canvas, std::vector<OverlayRect>* boxes = nullptr,
                float displayScale = 1.0f);

} } }
