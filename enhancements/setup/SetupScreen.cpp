#include "setup/SetupScreen.h"
#include "setup/BubbleFont.h"
#include "game/DevLog.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>

namespace pmr { namespace enh { namespace setup {

using namespace pmr::enh::import;

namespace {

// Logical canvas; SDL scales it by whole steps (crisp 8x8 debug font).
const float kW = 720.0f, kH = 460.0f;
const float kChar = (float)SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;

// Colours, after the game's front end: royal blue, gold lettering with a brown edge, red / gold stars.
const SDL_Color kBgLight = { 40, 78, 255, 255 };
const SDL_Color kBgDark = { 10, 22, 150, 255 };
const SDL_Color kBgGlow = { 90, 130, 255, 255 };
const SDL_Color kBgStar = { 120, 160, 255, 255 };
const SDL_Color kBoxFill = { 8, 18, 92, 235 };
const SDL_Color kBoxEdge = { 150, 200, 255, 255 };
const SDL_Color kGoldTop = { 255, 226, 84, 255 };
const SDL_Color kGoldBottom = { 240, 132, 16, 255 };
const SDL_Color kGoldDeep = { 255, 196, 30, 255 };
const SDL_Color kCream = { 255, 252, 220, 255 };
const SDL_Color kBrown = { 56, 26, 4, 255 };
const SDL_Color kStarRed = { 226, 40, 24, 255 };
const SDL_Color kStarLight = { 255, 120, 80, 255 };
const SDL_Color kStarEdge = { 70, 20, 0, 255 };
const SDL_Color kGlowPink = { 255, 150, 230, 255 };
const SDL_Color kWhite = { 255, 255, 255, 255 };
const SDL_Color kPaleBlue = { 200, 220, 255, 255 };
const SDL_Color kInk = { 6, 10, 50, 255 };
const SDL_Color kOffTop = { 140, 150, 190, 255 };
const SDL_Color kOffBottom = { 90, 100, 150, 255 };
const SDL_Color kOkTop = { 170, 255, 140, 255 };
const SDL_Color kOkBottom = { 40, 200, 70, 255 };
const SDL_Color kBadTop = { 255, 150, 130, 255 };
const SDL_Color kBadBottom = { 230, 40, 30, 255 };

struct DialogRequest
{
    SetupScreen* screen;
    Uint32 eventType;
    int slot;
};

std::string ReasonText(const std::string& reason)
{
    if (reason.compare(0, 16, "pc-data-damaged:") == 0)
        return "Some game files are missing from the game data folder (" + reason.substr(16) + "). Please add your game again.";
    if (reason == "no-pc-data")
        return "The PC game data has not been added yet.";
    return std::string();
}

}

class SetupScreen::Observer : public ImportObserver
{
public:
    explicit Observer(SetupScreen* s) : m_s(s) {}
    void OnProgress(uint64_t done, uint64_t total, const std::string& file) override
    {
        m_s->m_done = done;
        m_s->m_total = total;
        std::lock_guard<std::mutex> lock(m_s->m_fileMutex);
        m_s->m_currentFile = file;
    }
private:
    SetupScreen* m_s;
};

SetupScreen::SetupScreen(const SetupOptions& opt) : m_opt(opt)
{
    m_slots.push_back(Slot{ "Basegame", Platform::Pc, true, nullptr });
    m_slots.push_back(Slot{ "Extra content", Platform::Psp, false, nullptr });
    ImportPaths paths{ opt.userData };
    m_haveExisting = m_existing.Load(paths.ManifestPath());
    m_message = ReasonText(opt.reason);
    RefreshHidden();
}

void SetupScreen::RefreshHidden()
{
    m_hidden.assign((size_t)kContentItemCount, false);
    for (int i = 0; i < kContentItemCount; i++)
        m_hidden[(size_t)i] = WaitsForMissingProgram((ContentItem)i);
}

SetupScreen::~SetupScreen()
{
    m_cancel = true;
    if (m_job.valid())
        m_job.wait();
    for (Pending& p : m_pending)
        if (p.future.valid())
            p.future.wait();
    for (SDL_Gamepad* g : m_pads)
        SDL_CloseGamepad(g);
    if (m_fontOuter)
        SDL_DestroyTexture(m_fontOuter);
    if (m_fontFill)
        SDL_DestroyTexture(m_fontFill);
    if (m_renderer)
        SDL_DestroyRenderer(m_renderer);
    if (m_window)
        SDL_DestroyWindow(m_window);
}

bool SetupScreen::Init(std::string* error)
{
    const char* title = m_opt.mode == SetupMode::Manage ? "Pac-Man World Rally - Game files" : "Pac-Man World Rally";
    if (!SDL_CreateWindowAndRenderer(title, (int)kW * 2, (int)kH * 2, SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY, &m_window, &m_renderer)) {
        if (error)
            *error = SDL_GetError();
        return false;
    }
    SDL_SetWindowMinimumSize(m_window, (int)kW, (int)kH);
    SDL_SetRenderLogicalPresentation(m_renderer, (int)kW, (int)kH, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderVSync(m_renderer, 1);
    BuildFont();
    m_dialogEvent = SDL_RegisterEvents(1);
    Layout();
    return true;
}

std::vector<Platform> SetupScreen::AddedPlatforms() const
{
    std::vector<Platform> out;
    for (const Slot& s : m_slots)
        if (s.report && s.report->Usable())
            out.push_back(s.report->platform);
    return out;
}

bool SetupScreen::Busy() const
{
    return !m_pending.empty() || m_state == State::Importing;
}

int SetupScreen::SlotFor(Platform p) const
{
    for (size_t i = 0; i < m_slots.size(); i++)
        if (m_slots[i].platform == p)
            return (int)i;
    return -1;
}

void SetupScreen::AddPath(const std::string& path)
{
    if (m_state != State::Sources || path.empty())
        return;
    m_message.clear();
    m_pending.push_back(Pending{ -1, std::async(std::launch::async, [path]() { return Identify(path); }) });
}

void SDLCALL SetupScreen::OnDialog(void* userdata, const char* const* files, int filter)
{
    (void)filter;
    DialogRequest* req = (DialogRequest*)userdata;
    if (files && files[0]) {
        SDL_Event e;
        SDL_zero(e);
        e.type = req->eventType;
        e.user.code = req->slot;
        e.user.data1 = SDL_strdup(files[0]);
        SDL_PushEvent(&e);
    }
    delete req;
}

void SetupScreen::OpenDialog(int slot, bool folder)
{
    DialogRequest* req = new DialogRequest{ this, m_dialogEvent, slot };
    if (folder) {
        SDL_ShowOpenFolderDialog(&SetupScreen::OnDialog, req, m_window, nullptr, false);
        return;
    }
    static const SDL_DialogFileFilter pcFilters[] = {
        { "Disc images, archives, the game's programs", "iso;bin;cue;img;zip;7z;exe" },
        { "All files", "*" },
    };
    static const SDL_DialogFileFilter pspFilters[] = {
        { "PSP disc images and archives", "iso;cso;zip;7z" },
        { "All files", "*" },
    };
    const SDL_DialogFileFilter* f = slot == 0 ? pcFilters : pspFilters;
    SDL_ShowOpenFileDialog(&SetupScreen::OnDialog, req, m_window, f, 2, nullptr, false);
}

bool SetupScreen::CanImport() const
{
    if (!m_pending.empty())
        return false;
    bool any = false;
    for (const Slot& s : m_slots)
        if (s.report && s.report->Usable())
            any = true;
    bool havePc = (m_slots[0].report && m_slots[0].report->Usable()) || (m_haveExisting && m_existing.content.Has(ContentItem::PcBase));
    return any && havePc;
}

void SetupScreen::StartImport()
{
    if (!CanImport())
        return;
    m_jobSources.clear();
    for (const Slot& s : m_slots)
        if (s.report && s.report->Usable())
            m_jobSources.push_back(*s.report);
    m_cancel = false;
    m_done = 0;
    m_total = 1;
    m_state = State::Importing;
    m_focus = 0;
    ImportPaths paths{ m_opt.userData };
    std::vector<SourceReport>* src = &m_jobSources;
    m_job = std::async(std::launch::async, [this, paths, src]() {
        Observer obs(this);
        return RunImport(paths, *src, &obs, &m_cancel);
    });
}

void SetupScreen::Press(int id)
{
    switch (id) {
    case kPcFolder: OpenDialog(0, true); break;
    case kPcFile: OpenDialog(0, false); break;
    case kPspFile: OpenDialog(1, false); break;
    case kPspFolder: OpenDialog(1, true); break;
    case kPcRemove: m_slots[0].report.reset(); break;
    case kPspRemove: m_slots[1].report.reset(); break;
    case kImport: StartImport(); break;
    case kCancel: m_cancel = true; break;
    case kQuit:
        // Manage mode: back to the game with what is installed; first launch: leave the program.
        m_outcome = m_opt.mode == SetupMode::Manage && m_haveExisting && m_existing.content.Has(ContentItem::PcBase) ? SetupOutcome::StartGame
                                                                                                            : SetupOutcome::Quit;
        break;
    case kStart: m_outcome = SetupOutcome::StartGame; break;
    case kBackToSources:
        m_state = State::Sources;
        m_focus = 0;
        break;
    default: break;
    }
    Layout();
}

void SetupScreen::HandleEvent(const SDL_Event& ev)
{
    SDL_Event e = ev;
    if (m_renderer)
        SDL_ConvertEventToRenderCoordinates(m_renderer, &e);
    if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
        m_cancel = true;
        m_outcome = m_opt.mode == SetupMode::Manage && m_haveExisting ? SetupOutcome::StartGame : SetupOutcome::Quit;
        return;
    }
    if (m_dialogEvent && e.type == m_dialogEvent) {
        char* path = (char*)e.user.data1;
        if (path) {
            AddPath(path);
            SDL_free(path);
        }
        return;
    }
    switch (e.type) {
    case SDL_EVENT_DROP_FILE:
        if (e.drop.data)
            AddPath(e.drop.data);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        for (size_t i = 0; i < m_buttons.size(); i++) {
            SDL_FPoint p = { e.motion.x, e.motion.y };
            if (m_buttons[i].enabled && SDL_PointInRectFloat(&p, &m_buttons[i].rect))
                m_focus = (int)i;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e.button.button == SDL_BUTTON_LEFT) {
            SDL_FPoint p = { e.button.x, e.button.y };
            for (const Button& b : m_buttons)
                if (b.enabled && SDL_PointInRectFloat(&p, &b.rect)) {
                    Press(b.id);
                    break;
                }
        }
        break;
    case SDL_EVENT_KEY_DOWN:
        switch (e.key.key) {
        case SDLK_UP:
        case SDLK_LEFT: MoveFocus(-1); break;
        case SDLK_DOWN:
        case SDLK_RIGHT: MoveFocus(1); break;
        case SDLK_TAB: MoveFocus((e.key.mod & SDL_KMOD_SHIFT) ? -1 : 1); break;
        case SDLK_RETURN:
        case SDLK_KP_ENTER:
        case SDLK_SPACE: Activate(); break;
        case SDLK_ESCAPE: Press(m_state == State::Importing ? kCancel : m_state == State::Done && !m_result.ok ? kBackToSources : kQuit); break;
        default: break;
        }
        break;
    case SDL_EVENT_GAMEPAD_ADDED:
        if (SDL_Gamepad* g = SDL_OpenGamepad(e.gdevice.which))
            m_pads.push_back(g);
        break;
    case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
        switch (e.gbutton.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: MoveFocus(-1); break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: MoveFocus(1); break;
        case SDL_GAMEPAD_BUTTON_SOUTH: Activate(); break;
        case SDL_GAMEPAD_BUTTON_EAST: Press(m_state == State::Importing ? kCancel : m_state == State::Done && !m_result.ok ? kBackToSources : kQuit); break;
        default: break;
        }
        break;
    default:
        break;
    }
}

void SetupScreen::MoveFocus(int dir)
{
    if (m_buttons.empty())
        return;
    int n = (int)m_buttons.size();
    for (int step = 0; step < n; step++) {
        m_focus = (m_focus + dir + n) % n;
        if (m_buttons[(size_t)m_focus].enabled)
            return;
    }
}

void SetupScreen::Activate()
{
    if (m_focus >= 0 && m_focus < (int)m_buttons.size() && m_buttons[(size_t)m_focus].enabled)
        Press(m_buttons[(size_t)m_focus].id);
}

void SetupScreen::Update()
{
    bool changed = false;
    for (size_t i = 0; i < m_pending.size();) {
        Pending& p = m_pending[i];
        if (p.future.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
            i++;
            continue;
        }
        SourceReport r = p.future.get();
        int slot = r.platform != Platform::Unknown ? SlotFor(r.platform) : p.slot;
        if (slot < 0) {
            m_message = r.path + ": " + r.summary;
        } else {
            m_slots[(size_t)slot].report.reset(new SourceReport(std::move(r)));
        }
        m_pending.erase(m_pending.begin() + (ptrdiff_t)i);
        changed = true;
    }
    if (m_state == State::Importing && m_job.valid() && m_job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        m_result = m_job.get();
        RefreshHidden();
        if (m_result.cancelled) {
            m_state = State::Sources;
            m_message = "Import cancelled. Nothing was changed.";
        } else {
            m_state = State::Done;
            if (m_result.ok) {
                m_existing = m_result.manifest;
                m_haveExisting = true;
                for (Slot& s : m_slots)
                    s.report.reset();
            }
        }
        m_focus = 0;
        changed = true;
    }
    if (changed)
        Layout();
}

// ---- drawing --------------------------------------------------------------------------------
//
// The look follows the game's own front end (no game art is used): a royal-blue backdrop with big faded stars,
// chunky rounded gold lettering with a dark outline, a white glow behind the selected item, red / gold stars as
// decoration, dark-blue boxes with a light-blue border, and a black prompt bar along the bottom.

namespace {

const float kPi = 3.14159265f;

SDL_FColor F(SDL_Color c, float a = 1.0f)
{
    return SDL_FColor{ c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f * a };
}

void PushDisc(std::vector<SDL_Vertex>& v, float cx, float cy, float rx, float ry, SDL_FColor c, int seg = 10)
{
    for (int i = 0; i < seg; i++) {
        float t0 = 2 * kPi * i / seg, t1 = 2 * kPi * (i + 1) / seg;
        v.push_back(SDL_Vertex{ { cx, cy }, c, { 0, 0 } });
        v.push_back(SDL_Vertex{ { cx + rx * std::cos(t0), cy + ry * std::sin(t0) }, c, { 0, 0 } });
        v.push_back(SDL_Vertex{ { cx + rx * std::cos(t1), cy + ry * std::sin(t1) }, c, { 0, 0 } });
    }
}

}

void SetupScreen::BuildFont()
{
    // Our bubble font (setup/BubbleFont.h) rasterised once into two atlases: the outer shapes (letter + outline) and
    // the fills, both white with the coverage as alpha; Text() tints them.
    const float A = 4.0f;          // atlas pixels per unit
    const int pad = 2, atlasW = 1024;
    struct Pending { char c; int w; };
    std::vector<Pending> list;
    for (int c = 33; c < 127; c++) {
        const bubble::GlyphData* g = bubble::Find((char)c);
        if (g && g->c == (char)(c >= 'a' && c <= 'z' ? c - 32 : c) && !(c >= 'a' && c <= 'z'))
            list.push_back(Pending{ (char)c, (int)std::ceil((g->x1 - g->x0) / 64.0f * A) + 2 * pad });
    }
    const int cellH = (int)(bubble::kCell * A) + 2 * pad;
    int x = 0, y = 0;
    m_cells.assign(128, GlyphCell{});
    for (const Pending& p : list) {
        if (x + p.w > atlasW) {
            x = 0;
            y += cellH;
        }
        GlyphCell& gc = m_cells[(size_t)(unsigned char)p.c];
        gc.x = (float)x;
        gc.y = (float)y;
        gc.w = (float)p.w;
        gc.h = (float)cellH;
        gc.valid = true;
        x += p.w;
    }
    const int atlasH = y + cellH;
    std::vector<float> outer((size_t)atlasW * atlasH, 0.0f), fill((size_t)atlasW * atlasH, 0.0f);
    for (const Pending& p : list) {
        const GlyphCell& gc = m_cells[(size_t)(unsigned char)p.c];
        bubble::Raster(p.c, bubble::Layer::Outer, A, gc.x + pad, gc.y + pad, atlasW, atlasH, outer);
        bubble::Raster(p.c, bubble::Layer::Fill, A, gc.x + pad, gc.y + pad, atlasW, atlasH, fill);
    }
    m_atlasScale = A;
    m_atlasPad = (float)pad;
    auto make = [&](const std::vector<float>& cov) -> SDL_Texture* {
        std::vector<Uint8> rgba((size_t)atlasW * atlasH * 4);
        for (size_t k = 0; k < cov.size(); k++) {
            rgba[k * 4 + 0] = rgba[k * 4 + 1] = rgba[k * 4 + 2] = 255;
            rgba[k * 4 + 3] = (Uint8)std::lround(std::min(1.0f, cov[k]) * 255.0f);
        }
        SDL_Texture* t = SDL_CreateTexture(m_renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, atlasW, atlasH);
        if (!t)
            return nullptr;
        SDL_UpdateTexture(t, nullptr, rgba.data(), atlasW * 4);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
        return t;
    };
    m_fontOuter = make(outer);
    m_fontFill = make(fill);
}

namespace {
const float kUnit = 0.36f;      // screen pixels per font unit at scale 1 (the letters are about 9.4 px tall)
const float kInkTop = 4.0f;     // font units: where the letters start
}

float SetupScreen::TextWidth(const std::string& s, float scale) const
{
    return bubble::Width(s.c_str()) * kUnit * scale;
}

float SetupScreen::Text(float x, float y, const std::string& s, const TextStyle& st, float scale)
{
    const float u = kUnit * scale;
    const float w = TextWidth(s, scale);
    if (!m_renderer || !m_fontOuter || !m_fontFill || s.empty())
        return w;
    const float tw = 1024.0f, th = (float)m_fontOuter->h;
    std::vector<SDL_Vertex> shadow, edge, fill;
    std::vector<int> idx;
    auto quad = [&](std::vector<SDL_Vertex>& v, const GlyphCell& gc, float px, float dx, float dy, SDL_FColor top, SDL_FColor bottom, bool gradient) {
        // The cell in font units, split into three bands so the fill's gradient runs over the letters' height.
        const float p = m_atlasPad / m_atlasScale;
        const float cellTop = -p, cellBottom = gc.h / m_atlasScale - p;
        const float bands[4] = { cellTop, 6.0f, 28.0f, cellBottom };
        float x0 = px - p * u + dx, x1 = x0 + gc.w / m_atlasScale * u;
        float u0 = gc.x / tw, u1 = (gc.x + gc.w) / tw;
        for (int b = 0; b < 3; b++) {
            float ya = bands[b], yb = bands[b + 1];
            auto col = [&](float yy) {
                if (!gradient)
                    return top;
                float t = std::min(1.0f, std::max(0.0f, (yy - 6.0f) / 22.0f));
                return SDL_FColor{ top.r + (bottom.r - top.r) * t, top.g + (bottom.g - top.g) * t, top.b + (bottom.b - top.b) * t, top.a };
            };
            float sy0 = y + (ya - kInkTop) * u + dy, sy1 = y + (yb - kInkTop) * u + dy;
            float v0 = (gc.y + (ya + p) * m_atlasScale) / th, v1 = (gc.y + (yb + p) * m_atlasScale) / th;
            SDL_FColor ca = col(ya), cb = col(yb);
            SDL_Vertex q[6] = { { { x0, sy0 }, ca, { u0, v0 } }, { { x1, sy0 }, ca, { u1, v0 } }, { { x1, sy1 }, cb, { u1, v1 } },
                                { { x0, sy0 }, ca, { u0, v0 } }, { { x1, sy1 }, cb, { u1, v1 } }, { { x0, sy1 }, cb, { u0, v1 } } };
            v.insert(v.end(), q, q + 6);
        }
    };
    float pen = x;
    for (char ch : s) {
        char c = ch >= 'a' && ch <= 'z' ? (char)(ch - 32) : ch;
        if (c == ';')
            c = ':';
        if (c != ' ') {
            const GlyphCell* gc = &m_cells[(size_t)(unsigned char)c];
            if (!gc->valid)
                gc = &m_cells[(size_t)'?'];
            if (st.outline && scale >= 2.0f)
                quad(shadow, *gc, pen, 1.0f * scale * 0.5f, 1.6f * scale * 0.5f, SDL_FColor{ 0, 0, 0, 0.45f }, SDL_FColor{ 0, 0, 0, 0.45f }, false);
            quad(edge, *gc, pen, 0, 0, F(st.edge), F(st.edge), false);
            quad(fill, *gc, pen, 0, 0, F(st.top), F(st.bottom), true);
        }
        pen += bubble::Advance(c) * u;
    }
    if (!shadow.empty())
        SDL_RenderGeometry(m_renderer, m_fontOuter, shadow.data(), (int)shadow.size(), nullptr, 0);
    SDL_RenderGeometry(m_renderer, m_fontOuter, edge.data(), (int)edge.size(), nullptr, 0);
    SDL_RenderGeometry(m_renderer, m_fontFill, fill.data(), (int)fill.size(), nullptr, 0);
    return w;
}

void SetupScreen::TextCentred(float cx, float y, const std::string& s, const TextStyle& st, float scale)
{
    Text(cx - TextWidth(s, scale) * 0.5f, y, s, st, scale);
}

int SetupScreen::Wrap(float x, float y, float w, const std::string& s, const TextStyle& st, int maxLines)
{
    // Greedy by measured width.
    size_t pos = 0;
    int lines = 0;
    while (pos < s.size() && lines < maxLines) {
        size_t end = pos, lastFit = pos;
        while (end < s.size()) {
            size_t next = s.find(' ', end + 1);
            if (next == std::string::npos)
                next = s.size();
            if (TextWidth(s.substr(pos, next - pos), 1.0f) > w && lastFit > pos)
                break;
            lastFit = next;
            end = next;
            if (TextWidth(s.substr(pos, next - pos), 1.0f) > w)
                break;
        }
        std::string line = s.substr(pos, lastFit - pos);
        if (lines == maxLines - 1 && lastFit < s.size())
            line += "...";
        Text(x, y + lines * 14.0f, line, st);
        lines++;
        pos = lastFit;
        while (pos < s.size() && s[pos] == ' ')
            pos++;
    }
    return lines;
}

void SetupScreen::Rect(const SDL_FRect& r, SDL_Color c, bool fill)
{
    if (!m_renderer)
        return;
    SDL_SetRenderDrawColor(m_renderer, c.r, c.g, c.b, c.a);
    if (fill)
        SDL_RenderFillRect(m_renderer, &r);
    else
        SDL_RenderRect(m_renderer, &r);
}

void SetupScreen::Ellipse(float cx, float cy, float rx, float ry, SDL_Color c, float alpha)
{
    if (!m_renderer)
        return;
    std::vector<SDL_Vertex> v;
    PushDisc(v, cx, cy, rx, ry, F(c, alpha), 28);
    SDL_RenderGeometry(m_renderer, nullptr, v.data(), (int)v.size(), nullptr, 0);
}

void SetupScreen::RoundRect(const SDL_FRect& r, float radius, SDL_Color c)
{
    if (!m_renderer)
        return;
    radius = std::min(radius, std::min(r.w, r.h) * 0.5f);
    Rect(SDL_FRect{ r.x + radius, r.y, r.w - 2 * radius, r.h }, c, true);
    Rect(SDL_FRect{ r.x, r.y + radius, radius, r.h - 2 * radius }, c, true);
    Rect(SDL_FRect{ r.x + r.w - radius, r.y + radius, radius, r.h - 2 * radius }, c, true);
    std::vector<SDL_Vertex> v;
    SDL_FColor fc = F(c);
    const float cxs[4] = { r.x + radius, r.x + r.w - radius, r.x + r.w - radius, r.x + radius };
    const float cys[4] = { r.y + radius, r.y + radius, r.y + r.h - radius, r.y + r.h - radius };
    for (int k = 0; k < 4; k++) {
        const int seg = 6;
        float base = kPi + k * 0.5f * kPi;
        for (int i = 0; i < seg; i++) {
            float t0 = base + 0.5f * kPi * i / seg, t1 = base + 0.5f * kPi * (i + 1) / seg;
            v.push_back(SDL_Vertex{ { cxs[k], cys[k] }, fc, { 0, 0 } });
            v.push_back(SDL_Vertex{ { cxs[k] + radius * std::cos(t0), cys[k] + radius * std::sin(t0) }, fc, { 0, 0 } });
            v.push_back(SDL_Vertex{ { cxs[k] + radius * std::cos(t1), cys[k] + radius * std::sin(t1) }, fc, { 0, 0 } });
        }
    }
    SDL_RenderGeometry(m_renderer, nullptr, v.data(), (int)v.size(), nullptr, 0);
}

void SetupScreen::Star(float cx, float cy, float r, float angle, SDL_Color c, float alpha)
{
    if (!m_renderer)
        return;
    std::vector<SDL_Vertex> v;
    SDL_FColor fc = F(c, alpha);
    for (int i = 0; i < 10; i++) {
        float a0 = angle + kPi * i / 5.0f - kPi / 2, a1 = angle + kPi * (i + 1) / 5.0f - kPi / 2;
        float r0 = (i & 1) ? r * 0.45f : r, r1 = (i & 1) ? r : r * 0.45f;
        v.push_back(SDL_Vertex{ { cx, cy }, fc, { 0, 0 } });
        v.push_back(SDL_Vertex{ { cx + r0 * std::cos(a0), cy + r0 * std::sin(a0) }, fc, { 0, 0 } });
        v.push_back(SDL_Vertex{ { cx + r1 * std::cos(a1), cy + r1 * std::sin(a1) }, fc, { 0, 0 } });
    }
    SDL_RenderGeometry(m_renderer, nullptr, v.data(), (int)v.size(), nullptr, 0);
}

void SetupScreen::BadgeStar(float cx, float cy, float r, float angle)
{
    // The front end's decoration: a red star with a gold rim and a dark edge.
    Star(cx + 2, cy + 3, r * 1.08f, angle, kInk, 0.5f);
    Star(cx, cy, r * 1.12f, angle, kStarEdge);
    Star(cx, cy, r, angle, kGoldDeep);
    Star(cx, cy, r * 0.8f, angle, kStarRed);
    Star(cx - r * 0.12f, cy - r * 0.14f, r * 0.42f, angle, kStarLight);
}

void SetupScreen::Box(const SDL_FRect& r)
{
    RoundRect(SDL_FRect{ r.x + 3, r.y + 4, r.w, r.h }, 12, SDL_Color{ 0, 0, 30, 110 });
    RoundRect(r, 12, kBoxEdge);
    RoundRect(SDL_FRect{ r.x + 2, r.y + 2, r.w - 4, r.h - 4 }, 10, kBoxFill);
}

void SetupScreen::Backdrop()
{
    // Royal-blue gradient, lighter in the middle, with big faded stars.
    for (int i = 0; i < 46; i++) {
        float t = std::fabs(i / 45.0f - 0.42f) / 0.58f;
        SDL_Color c = { (Uint8)(kBgLight.r + (kBgDark.r - kBgLight.r) * t), (Uint8)(kBgLight.g + (kBgDark.g - kBgLight.g) * t),
                        (Uint8)(kBgLight.b + (kBgDark.b - kBgLight.b) * t), 255 };
        Rect(SDL_FRect{ 0, i * 10.0f, kW, 10.0f }, c, true);
    }
    Ellipse(kW * 0.5f, kH * 0.42f, 330, 190, kBgGlow, 0.35f);
    static const float stars[][4] = { { 70, 120, 90, 0.2f }, { 650, 70, 70, -0.3f }, { 610, 330, 110, 0.5f }, { 150, 380, 80, -0.1f },
                                      { 360, 250, 160, 0.15f }, { 20, 300, 60, 0.4f }, { 470, 150, 50, -0.5f } };
    for (const auto& s : stars)
        Star(s[0], s[1], s[2], s[3], kBgStar, 0.28f);
}

void SetupScreen::Layout()
{
    m_buttons.clear();
    // The buttons are menu items, as in the game: text that glows when selected.
    auto add = [this](float cx, float y, const std::string& label, int id, bool enabled, float scale) {
        float w = TextWidth(label, scale) + 24.0f, h = 9.4f * scale + 14.0f;
        m_buttons.push_back(Button{ SDL_FRect{ cx - w * 0.5f, y, w, h }, id, label, enabled });
    };
    if (m_state == State::Sources) {
        const int ids[2][2] = { { kPcFile, kPcRemove }, { kPspFile, kPspRemove } };
        bool busy = !m_pending.empty();
        for (size_t i = 0; i < m_slots.size(); i++) {
            float y = 92.0f + i * 112.0f;
            add(578.0f, y + 18.0f, "Browse", ids[i][0], !busy, 1.5f);
            if (m_slots[i].report)
                add(578.0f, y + 54.0f, "Remove", ids[i][1], !busy, 1.25f);
        }
        add(kW * 0.5f - 70.0f, 332.0f, m_haveExisting ? "Import" : "Play", kImport, CanImport(), 3.0f);
        add(kW * 0.5f + 90.0f, 340.0f, m_opt.mode == SetupMode::Manage ? "Back" : "Quit", kQuit, true, 2.0f);
    } else if (m_state == State::Importing) {
        add(kW * 0.5f, 340.0f, "Cancel", kCancel, !m_cancel.load(), 2.0f);
    } else if (m_result.ok) {
        add(kW * 0.5f, 332.0f, m_opt.mode == SetupMode::Manage ? "Back to game" : "Play", kStart, true, 3.0f);
    } else {
        add(kW * 0.5f - 70.0f, 340.0f, "Back", kBackToSources, true, 2.0f);
        add(kW * 0.5f + 70.0f, 340.0f, "Quit", kQuit, true, 2.0f);
    }
    if (m_focus >= (int)m_buttons.size() || (m_focus >= 0 && !m_buttons[(size_t)m_focus].enabled)) {
        m_focus = 0;
        if (!m_buttons.empty() && !m_buttons[0].enabled)
            MoveFocus(1);
    }
}

void SetupScreen::Render()
{
    if (!m_renderer)
        return;
    const TextStyle gold = { kGoldTop, kGoldBottom, kBrown, true };
    const TextStyle goldLit = { kCream, kGoldTop, kBrown, true };
    const TextStyle white = { kWhite, kPaleBlue, kInk, true };
    const TextStyle plain = { kWhite, kPaleBlue, kInk, false };
    const TextStyle dim = { kPaleBlue, kPaleBlue, kInk, false };
    const TextStyle off = { kOffTop, kOffBottom, kInk, true };
    const TextStyle green = { kOkTop, kOkBottom, kInk, true };
    const TextStyle red = { kBadTop, kBadBottom, kInk, true };

    SDL_SetRenderDrawBlendMode(m_renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(m_renderer, kBgDark.r, kBgDark.g, kBgDark.b, 255);
    SDL_RenderClear(m_renderer);
    Backdrop();

    if (m_state == State::Sources) {
        BadgeStar(64, 46, 26, 0.25f);
        BadgeStar(656, 46, 26, -0.2f);
        TextCentred(kW * 0.5f, 26, m_opt.mode == SetupMode::Manage ? "Game files" : "Add game files", gold, 4.0f);

        static const char* const kSubtitles[2] = { "PC version (.exe)", "PSP version (.iso)" };
        for (size_t i = 0; i < m_slots.size(); i++) {
            const Slot& s = m_slots[i];
            float y = 92.0f + i * 112.0f;
            Box(SDL_FRect{ 50, y, 620, 96 });
            float tw = Text(72, y + 16, s.title, gold, 2.5f);
            Text(72 + tw + 14, y + 22, s.required ? "Required" : "Optional", s.required ? red : white, 1.25f);
            Text(72, y + 46, kSubtitles[i], plain, 1.0f);
            const Manifest::SourceRecord* had = m_haveExisting ? m_existing.Source(s.platform) : nullptr;
            if (s.report) {
                if (s.report->Usable())
                    Text(72, y + 66, s.report->verification == Verification::SizeMismatch ? "Added (some files differ)" : "Added", green, 1.5f);
                else
                    Wrap(72, y + 64, 420, s.report->error.empty() ? s.report->summary : s.report->error, red, 2);
            } else if (std::any_of(m_pending.begin(), m_pending.end(), [](const Pending& p) { return p.slot < 0; })) {
                Text(72, y + 66, "Checking...", white, 1.5f);
            } else if (had) {
                Text(72, y + 66, "Installed", green, 1.5f);
            } else {
                Text(72, y + 66, "Not added", dim, 1.5f);
            }
        }
        if (!m_message.empty())
            Wrap(50, 312, 620, m_message, red, 2);
        else
            TextCentred(kW * 0.5f, 312, "Or drag files onto this window", dim);
    } else if (m_state == State::Importing) {
        BadgeStar(64, 46, 26, 0.25f);
        BadgeStar(656, 46, 26, -0.2f);
        TextCentred(kW * 0.5f, 26, "Copying game files", gold, 4.0f);
        uint64_t total = std::max<uint64_t>(1, m_total.load()), done = std::min(m_done.load(), total);
        float frac = (float)((double)done / (double)total);
        SDL_FRect bar = { 90, 170, 540, 34 };
        Box(bar);
        float fw = (bar.w - 12) * frac;
        if (fw > 2) {
            RoundRect(SDL_FRect{ bar.x + 6, bar.y + 6, fw, bar.h - 12 }, 9, kGoldBottom);
            RoundRect(SDL_FRect{ bar.x + 6, bar.y + 6, fw, (bar.h - 12) * 0.5f }, 6, kGoldTop);
        }
        BadgeStar(bar.x + 6 + fw, bar.y + bar.h * 0.5f, 22, (float)(SDL_GetTicks() % 3000) / 3000.0f * 2 * kPi);
        char pct[64];
        SDL_snprintf(pct, sizeof(pct), "%d%%", (int)std::floor(frac * 100.0f));
        TextCentred(kW * 0.5f, 226, pct, gold, 3.0f);
        SDL_snprintf(pct, sizeof(pct), "%llu of %llu MB", (unsigned long long)(done >> 20), (unsigned long long)(total >> 20));
        TextCentred(kW * 0.5f, 262, pct, plain);
        if (m_cancel)
            TextCentred(kW * 0.5f, 284, "Cancelling...", white);
    } else if (m_result.ok) {
        BadgeStar(180, 120, 34, 0.25f);
        BadgeStar(540, 120, 34, -0.2f);
        TextCentred(kW * 0.5f, 96, "Ready!", gold, 6.0f);
        TextCentred(kW * 0.5f, 172, "Your game files are in place", white, 1.5f);
        float y = 210;
        for (const std::string& w : m_result.warnings)
            y += (kChar + 5) * (float)Wrap(60, y, 600, w, white, 2) + 6;
    } else {
        TextCentred(kW * 0.5f, 40, "Import failed", red, 4.0f);
        Wrap(60, 110, 600, m_result.error, white, 6);
        TextCentred(kW * 0.5f, 230, "Nothing was changed", plain);
    }

    // Menu items.
    for (size_t i = 0; i < m_buttons.size(); i++) {
        const Button& b = m_buttons[i];
        bool focus = (int)i == m_focus && b.enabled;
        float scale = (b.rect.h - 14.0f) / 9.4f;
        float cx = b.rect.x + b.rect.w * 0.5f, cy = b.rect.y + b.rect.h * 0.5f;
        if (focus) {
            // The game's highlight: a soft white glow with a pink fringe behind the item.
            float rx = b.rect.w * 0.5f + 10, ry = b.rect.h * 0.5f + 2;
            Ellipse(cx, cy, rx + 10, ry + 6, kGlowPink, 0.15f);
            Ellipse(cx, cy, rx, ry, kGlowPink, 0.35f);
            Ellipse(cx, cy, rx - 8, ry - 4, kWhite, 0.75f);
        }
        TextCentred(cx, cy - 4.7f * scale, b.label, !b.enabled ? off : focus ? goldLit : gold, scale);
    }

    // The prompt bar, as at the bottom of the game's menus.
    Rect(SDL_FRect{ 0, kH - 40, kW, 40 }, SDL_Color{ 0, 0, 0, 255 }, true);
    Rect(SDL_FRect{ 0, kH - 41, kW, 1 }, kBoxEdge, true);
    auto key = [&](float x, const char* cap, const char* what) {
        float kw = TextWidth(cap, 1.0f) + 10;
        RoundRect(SDL_FRect{ x, kH - 28, kw, 16 }, 4, kWhite);
        RoundRect(SDL_FRect{ x + 1.5f, kH - 26.5f, kw - 3, 13 }, 3, SDL_Color{ 0, 0, 0, 255 });
        Text(x + 5, kH - 24, cap, plain);
        return x + kw + 8 + Text(x + kw + 8, kH - 26, what, white, 1.5f) + 30;
    };
    float px = kW * 0.5f - 150;
    px = key(px, "Esc", m_state == State::Importing ? "Cancel" : m_state == State::Done && !m_result.ok ? "Back" : m_opt.mode == SetupMode::Manage ? "Back" : "Quit");
    key(px, "Enter", "Select");
    SDL_RenderPresent(m_renderer);
}

std::string SetupScreen::DebugState() const
{
    std::string s = m_state == State::Sources ? "sources" : m_state == State::Importing ? "importing" : "done";
    for (const Slot& sl : m_slots) {
        s += " | ";
        s += sl.title;
        if (!sl.report) {
            s += m_haveExisting && m_existing.Source(sl.platform) ? ": installed" : ": empty";
            continue;
        }
        const SourceReport& r = *sl.report;
        s += ": ";
        s += r.Usable() ? "usable" : "NOT usable";
        s += " [" + r.container + (r.release ? std::string(" ") + r.release->id : std::string()) +
             (r.exactRelease ? " exact" : "") + "] " + r.summary;
        if (!r.error.empty())
            s += " error: " + r.error;
    }
    s += " | buttons:";
    for (size_t i = 0; i < m_buttons.size(); i++) {
        s += (int)i == m_focus ? " >" : " ";
        s += m_buttons[i].label;
        if (!m_buttons[i].enabled)
            s += "(off)";
    }
    if (!m_message.empty())
        s += " | message: " + m_message;
    if (m_state == State::Done) {
        s += m_result.ok ? " | import ok" : " | import FAILED: " + m_result.error;
        for (const std::string& w : m_result.warnings)
            s += " | warning: " + w;
        if (m_result.ok)
            for (int i = 0; i < kContentItemCount; i++)
                if (!Hidden((ContentItem)i)) {
                    s += " | ";
                    s += ContentItemKey((ContentItem)i);
                    s += "=";
                    s += ItemStatusKey(m_result.manifest.content.Status((ContentItem)i));
                }
    }
    return s;
}

#if PMR_ENH_DEVELOPER
namespace {

// PMR_ENH_SETUP_SCRIPT=<file> (developer builds): drives the setup screen without a person, one command per line
// ('#' comments):
//   drop <path>          as a file or folder dropped on the window (the SDL_EVENT_DROP_FILE path: AddPath)
//   key <SDL key name>   a key press through SDL's event queue (down, then up): Tab, Down, Return, Escape ...
//   wait_idle [s]        until no source is being identified and no import runs (default limit 900 s)
//   wait <s>
//   log <text>
// The screen's state (DebugState) goes to the content log (PMR_ENH_CONTENT_LOG) after every command and whenever
// it changes.
struct SetupScript
{
    std::vector<std::string> lines;
    size_t next = 0;
    double waitUntil = 0;     // seconds since start
    double idleLimit = 0;     // wait_idle: give up at this time
    bool waitingIdle = false;
    std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
    std::string lastState;

    bool Load(const char* path)
    {
        std::ifstream f(path);
        if (!f)
            return false;
        std::string l;
        while (std::getline(f, l)) {
            if (!l.empty() && l.back() == '\r')
                l.pop_back();
            size_t a = l.find_first_not_of(" \t");
            if (a == std::string::npos || l[a] == '#')
                continue;
            lines.push_back(l.substr(a));
        }
        devlog::Printf("setup-script %s: %u commands", path, (unsigned)lines.size());
        return true;
    }
    double Now() const { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }

    void LogState(const SetupScreen& screen, bool force)
    {
        std::string st = screen.DebugState();
        if (force || st != lastState) {
            lastState = st;
            devlog::Printf("setup %s", st.c_str());
        }
    }

    void Step(SetupScreen& screen)
    {
        LogState(screen, false);
        double now = Now();
        if (waitingIdle) {
            if (screen.Busy() && now < idleLimit)
                return;
            devlog::Printf("setup-script wait_idle %s after %.1f s", screen.Busy() ? "TIMED OUT" : "done", now);
            waitingIdle = false;
        }
        if (now < waitUntil)
            return;
        while (next < lines.size()) {
            const std::string line = lines[next++];
            std::istringstream in(line);
            std::string cmd, rest;
            in >> cmd;
            std::getline(in, rest);
            size_t a = rest.find_first_not_of(" \t");
            rest = a == std::string::npos ? std::string() : rest.substr(a);
            devlog::Printf("setup-script> %s", line.c_str());
            if (cmd == "drop") {
                screen.AddPath(rest);
            } else if (cmd == "key") {
                SDL_Keycode k = SDL_GetKeyFromName(rest.c_str());
                if (k == SDLK_UNKNOWN) {
                    devlog::Printf("setup-script unknown key %s", rest.c_str());
                    continue;
                }
                SDL_Event e;
                std::memset(&e, 0, sizeof e);
                e.type = SDL_EVENT_KEY_DOWN;
                e.key.key = k;
                e.key.scancode = SDL_GetScancodeFromKey(k, nullptr);
                e.key.down = true;
                e.key.windowID = SDL_GetWindowID(SDL_GetKeyboardFocus());
                SDL_PushEvent(&e);
                e.type = SDL_EVENT_KEY_UP;
                e.key.down = false;
                SDL_PushEvent(&e);
                waitUntil = now + 0.2;   // let the screen take the keys before the next command
                return;
            } else if (cmd == "wait_idle") {
                waitingIdle = true;
                idleLimit = now + (rest.empty() ? 900.0 : std::atof(rest.c_str()));
                waitUntil = now + 0.2;   // the identification / import starts on the next frame
                return;
            } else if (cmd == "wait") {
                waitUntil = now + std::atof(rest.c_str());
                return;
            } else if (cmd == "log") {
                devlog::Printf("setup-script log %s", rest.c_str());
            } else {
                devlog::Printf("setup-script unknown command %s", cmd.c_str());
            }
            LogState(screen, true);
        }
    }
};

}
#endif

SetupOutcome RunSetupScreen(const SetupOptions& opt)
{
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD))
        return SetupOutcome::Quit;
    SetupOutcome out = SetupOutcome::Quit;
    {
        SetupScreen screen(opt);
        std::string err;
        if (!screen.Init(&err)) {
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Pac-Man World Rally", ("The setup window cannot open: " + err).c_str(), nullptr);
        } else {
#if PMR_ENH_DEVELOPER
            SetupScript script;
            const char* scriptPath = std::getenv("PMR_ENH_SETUP_SCRIPT");
            bool scripted = scriptPath && *scriptPath && script.Load(scriptPath);
            devlog::Printf("setup screen open: mode %s reason \"%s\" userdata %s", opt.mode == SetupMode::Manage ? "manage" : "first-launch",
                           opt.reason.c_str(), opt.userData.c_str());
#endif
            while (screen.Outcome() == SetupOutcome::Running) {
#if PMR_ENH_DEVELOPER
                if (scripted)
                    script.Step(screen);
#endif
                SDL_Event e;
                if (SDL_WaitEventTimeout(&e, 50)) {
                    screen.HandleEvent(e);
                    while (SDL_PollEvent(&e))
                        screen.HandleEvent(e);
                }
                screen.Update();
                screen.Render();
            }
            out = screen.Outcome();
#if PMR_ENH_DEVELOPER
            devlog::Printf("setup screen closed: %s | %s", out == SetupOutcome::StartGame ? "start game" : "quit", screen.DebugState().c_str());
#endif
        }
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD);
    return out;
}

} } }
