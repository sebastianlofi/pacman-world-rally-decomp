// The "Add your game" setup screen (setup/README.md).
//
// Its own small SDL3 window, lettered in our bubble font (setup/BubbleFont.h: the game's menu letters
// redrawn as our own vector outlines) with plain shapes: no game file is read, no game text. The player drops a folder / disc image / archive onto the window or picks one with
// the system file and folder dialogs (SDL_ShowOpenFileDialog / SDL_ShowOpenFolderDialog). Each
// source is identified in the background (import/Sources.h) and shown with what it unlocks.
// Two slots: the PC copy (required) and a PSP copy (optional, the extras); GameCube and PS2
// copies are refused with a message.
// "Import" copies everything once into the user-data folder (import/Importer.h) with a progress
// bar and Cancel. Mouse, keyboard (arrows / Tab, Enter, Esc) and gamepad (d-pad, A, B) work.
//
// Two modes: FirstLaunch (no usable manifest; "Quit" leaves the program) and Manage (from the
// game's Options -> Enhancements -> "Game Files": shows what is installed, adds a PSP copy later;
// "Back to game" returns).
#pragma once

#include "import/Importer.h"

#include <SDL3/SDL.h>

#include <atomic>
#include <future>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace setup {

enum class SetupMode { FirstLaunch, Manage };
enum class SetupOutcome { Running, StartGame, Quit };

struct SetupOptions
{
    std::string userData;          // where game/ and content/ go
    SetupMode mode = SetupMode::FirstLaunch;
    std::string reason;            // LaunchDecision::reason (shown as a hint)
};

class SetupScreen
{
public:
    explicit SetupScreen(const SetupOptions& opt);
    ~SetupScreen();

    // Creates the window and renderer (SDL video must be initialised).
    bool Init(std::string* error = nullptr);
    void HandleEvent(const SDL_Event& e);
    void Update();     // polls background work
    void Render();
    SetupOutcome Outcome() const { return m_outcome; }

    // The same as dropping `path` on the window (tests use it too).
    void AddPath(const std::string& path);
    // True while a source is being identified or an import runs.
    bool Busy() const;
    // Presses a button by id (tests; keyboard / gamepad activation goes through here too).
    void Press(int id);

    enum class State { Sources, Importing, Done };
    State GetState() const { return m_state; }
    const import::ImportResult& LastResult() const { return m_result; }
    std::vector<import::Platform> AddedPlatforms() const;
    const std::string& Message() const { return m_message; }
    // A one-line description of the screen (state, slots, focused / enabled buttons, message, import result) for
    // the developer content log (game/DevLog.h; PMR_ENH_SETUP_SCRIPT drives the screen headless, RunSetupScreen).
    std::string DebugState() const;

    // Items whose converter needs a program the player does not have (the intro movie without
    // FFmpeg) are not shown at all; they convert silently once the program is there.
    bool Hidden(ContentItem i) const { return (size_t)i < m_hidden.size() && m_hidden[(size_t)i]; }

    // Button ids.
    enum : int
    {
        kPcFolder = 1, kPcFile, kPcRemove,
        kPspFile, kPspFolder, kPspRemove,
        kImport, kQuit, kCancel, kStart, kBackToSources,
    };

private:
    struct Slot
    {
        const char* title;
        import::Platform platform;
        bool required;
        std::unique_ptr<import::SourceReport> report;   // the player's choice (usable or with an error)
    };
    struct Button
    {
        SDL_FRect rect;
        int id;
        std::string label;
        bool enabled;
    };
    struct Pending
    {
        int slot;   // -1 = place by the identified platform
        std::future<import::SourceReport> future;
    };
    class Observer;

    int SlotFor(import::Platform p) const;
    void OpenDialog(int slot, bool folder);
    void StartImport();
    bool CanImport() const;
    void Layout();
    void MoveFocus(int dir);
    void Activate();
    // Lettering in our bubble font (setup/BubbleFont.h, drawn to match the game's menu font): the outer layer tinted
    // with the edge colour, the fill on top with a top-to-bottom gradient; `outline` adds a drop shadow at large sizes.
    struct TextStyle
    {
        SDL_Color top, bottom, edge;
        bool outline;
    };
    struct GlyphCell
    {
        float x = 0, y = 0, w = 0, h = 0;   // in the atlas
        bool valid = false;
    };
    void BuildFont();
    float TextWidth(const std::string& s, float scale) const;
    float Text(float x, float y, const std::string& s, const TextStyle& st, float scale = 1.0f);
    void TextCentred(float cx, float y, const std::string& s, const TextStyle& st, float scale = 1.0f);
    int Wrap(float x, float y, float w, const std::string& s, const TextStyle& st, int maxLines = 3);
    void Rect(const SDL_FRect& r, SDL_Color c, bool fill);
    void RoundRect(const SDL_FRect& r, float radius, SDL_Color c);
    void Ellipse(float cx, float cy, float rx, float ry, SDL_Color c, float alpha = 1.0f);
    void Star(float cx, float cy, float r, float angle, SDL_Color c, float alpha = 1.0f);
    void BadgeStar(float cx, float cy, float r, float angle);
    void Box(const SDL_FRect& r);
    void Backdrop();
    void RefreshHidden();

    static void SDLCALL OnDialog(void* userdata, const char* const* files, int filter);

    SetupOptions m_opt;
    SDL_Window* m_window = nullptr;
    SDL_Renderer* m_renderer = nullptr;
    Uint32 m_dialogEvent = 0;
    State m_state = State::Sources;
    SetupOutcome m_outcome = SetupOutcome::Running;
    std::vector<Slot> m_slots;
    std::vector<Pending> m_pending;
    std::vector<Button> m_buttons;
    int m_focus = 0;
    std::string m_message;          // last error / note for the sources page
    import::Manifest m_existing;    // what was imported before (Manage mode, re-runs)
    bool m_haveExisting = false;

    // Import job.
    std::future<import::ImportResult> m_job;
    std::atomic<bool> m_cancel{ false };
    std::atomic<uint64_t> m_done{ 0 }, m_total{ 0 };
    mutable std::mutex m_fileMutex;
    std::string m_currentFile;
    import::ImportResult m_result;
    std::vector<import::SourceReport> m_jobSources;
    std::vector<SDL_Gamepad*> m_pads;
    std::vector<bool> m_hidden;
    std::vector<GlyphCell> m_cells;         // by character
    SDL_Texture* m_fontOuter = nullptr;
    SDL_Texture* m_fontFill = nullptr;
    float m_atlasScale = 4.0f, m_atlasPad = 2.0f;
};

// Opens the window and runs the screen until the player starts the game or quits.
SetupOutcome RunSetupScreen(const SetupOptions& opt);

} } }
