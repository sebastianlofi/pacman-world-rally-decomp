// Controller diagnosis a player can read without a terminal.
//
// Every "pmr: input:" line (input/sdl3/GamepadsSDL3: start, hints, each pad opened / closed / skipped / not a gamepad,
// the Valve controller check) and SDL's own HIDAPI device lines (which HID devices SDL looked at, which driver took
// them, why an open failed) also go to <user data>/input.log, the folder Settings.ini lives in
// (macOS ~/Library/Application Support/Pac-Man World Rally; PMR_USER_DATA moves it in test runs). The file is
// truncated at each start and stops at kInputLogMaxBytes; serial numbers are replaced by "<serial>".
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <string>

namespace pmr { namespace enh {

const char* const kInputLogFileName = "input.log";
const size_t kInputLogMaxBytes = 8192;
const size_t kInputLogMaxLine = 1024;  // longer lines are cut (SDL's HIDAPI lines ~300 characters, the valve line up to ~800)

// <dir>/input.log (dir = the folder Settings.ini is in).
std::string InputLogPath(const std::string& dir);

// The writer. Open truncates; Write adds one line ("\n" appended), control characters become spaces, a line equal to
// the previous one is dropped (repeated SDL errors), and the line that would pass the cap is replaced by one closing
// line, after which nothing more is written. Thread-safe (SDL logs from its HIDAPI threads too).
class InputLogFile
{
public:
    ~InputLogFile() { Close(); }
    bool Open(const std::string& path, size_t maxBytes = kInputLogMaxBytes);
    void Write(const std::string& line);
    void Close();
    bool IsOpen() const;
    size_t Bytes() const;

private:
    mutable std::mutex m_mutex;
    std::FILE* m_file = nullptr;
    size_t m_bytes = 0;
    size_t m_max = kInputLogMaxBytes;
    bool m_full = false;
    std::string m_last;
};

// The process-wide input log (closed until the runtime opens it; Write on a closed log does nothing).
InputLogFile& InputLog();

// SDL's HIDAPI lines name the device's serial (", serial FXA99632037AA, ..."), and some product strings carry it too
// ("Steam Ctrl (BT) FXA99632037AA"): every occurrence of the serial in the line becomes "<serial>".
std::string RedactSerial(const std::string& line);

// SDL 3.4.16 src/joystick/hidapi/SDL_hidapijoystick.c HIDAPI_SetupDeviceDriver: "HIDAPI_SetupDeviceDriver() couldn't
// open <path>: <error>". True and the path if `line` is that message.
bool ParseHidapiOpenFailure(const std::string& line, std::string* path);

// Steam client process names: "steam_osx" (macOS), "steam" (Linux), "steam.exe" (Windows, any case).
bool IsSteamClientProcess(const char* name);

// What became of the Valve controllers, a few seconds after start (GamepadsSDL3::Diagnose).
struct ValveStatus
{
    int gamepads = 0;            // Valve gamepads open in a slot
    int directGamepads = 0;      // of those, read by SDL itself (no Steam Input handle)
    bool hidChecked = true;      // false: SDL_JOYSTICK_HIDAPI off, HID devices not listed
    int hidControllers = 0;      // Valve controllers attached at HID level (Steam's virtual pad not counted)
    bool openFailed = false;     // SDL logged "couldn't open" for one of their HID paths
    int steamClient = -1;        // the Steam client is running: 1 yes, 0 no, -1 unknown
    bool directOff = false;      // the Steam HIDAPI driver is off (macOS): Valve controllers are not opened by SDL
    int inputMonitoring = -1;    // macOS Input Monitoring for this app: 1 granted, 0 denied, 2 not asked yet, -1 n/a
};
// The text after "valve: gamepads ...; hid ...": the facts (steam client, input monitoring) and, when something is
// wrong or Steam may interfere, the reason and what to do.
std::string ValveVerdict(const ValveStatus& s);

} }
