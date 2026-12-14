#include "input/InputLog.h"

#include "common/Paths.h"

#include <cctype>
#include <cstring>

namespace pmr { namespace enh {

std::string InputLogPath(const std::string& dir)
{
    return JoinPath(dir, kInputLogFileName);
}

bool InputLogFile::Open(const std::string& path, size_t maxBytes)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_file)
        std::fclose(m_file);
    m_file = std::fopen(path.c_str(), "wb");
    m_bytes = 0;
    m_max = maxBytes;
    m_full = false;
    m_last.clear();
    return m_file != nullptr;
}

void InputLogFile::Write(const std::string& line)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_file || m_full)
        return;
    std::string clean = line.substr(0, kInputLogMaxLine);
    for (char& c : clean)
        if ((unsigned char)c < 0x20 || c == 0x7F)
            c = ' ';
    if (clean == m_last)
        return;
    static const char kFull[] = "input log full: later lines are not kept\n";
    if (m_bytes + clean.size() + 1 + (sizeof kFull - 1) > m_max) {
        std::fputs(kFull, m_file);
        m_bytes += sizeof kFull - 1;
        m_full = true;
    } else {
        std::fputs(clean.c_str(), m_file);
        std::fputc('\n', m_file);
        m_bytes += clean.size() + 1;
        m_last = clean;
    }
    std::fflush(m_file);   // a crash or a forced quit keeps what was written
}

void InputLogFile::Close()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_file)
        std::fclose(m_file);
    m_file = nullptr;
}

bool InputLogFile::IsOpen() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_file != nullptr;
}

size_t InputLogFile::Bytes() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_bytes;
}

InputLogFile& InputLog()
{
    static InputLogFile log;
    return log;
}

std::string RedactSerial(const std::string& line)
{
    static const char kKey[] = ", serial ";   // SDL: "..., version %d, serial %s, interface %d, ..."
    size_t at = line.find(kKey);
    if (at == std::string::npos)
        return line;
    size_t start = at + sizeof kKey - 1;
    size_t end = start;
    while (end < line.size() && line[end] != ',' && !std::isspace((unsigned char)line[end]))
        end++;
    std::string serial = line.substr(start, end - start);
    if (serial.empty() || serial == "NONE")
        return line;
    std::string out = line;
    for (size_t p = out.find(serial); p != std::string::npos; p = out.find(serial, p + 8))
        out.replace(p, serial.size(), "<serial>");
    return out;
}

bool ParseHidapiOpenFailure(const std::string& line, std::string* path)
{
    static const char kKey[] = "couldn't open ";
    size_t at = line.find(kKey);
    if (at == std::string::npos || line.find("HIDAPI_SetupDeviceDriver") == std::string::npos)
        return false;
    size_t start = at + sizeof kKey - 1;
    size_t end = line.find(": ", start);
    if (end == std::string::npos || end == start)
        return false;
    if (path)
        *path = line.substr(start, end - start);
    return true;
}

bool IsSteamClientProcess(const char* name)
{
    if (!name)
        return false;
    if (!std::strcmp(name, "steam_osx") || !std::strcmp(name, "steam"))
        return true;
    static const char kExe[] = "steam.exe";
    if (std::strlen(name) != sizeof kExe - 1)
        return false;
    for (size_t i = 0; i < sizeof kExe - 1; i++)
        if (std::tolower((unsigned char)name[i]) != kExe[i])
            return false;
    return true;
}

std::string ValveVerdict(const ValveStatus& s)
{
    std::string out = "; steam client ";
    out += s.steamClient == 1 ? "running" : s.steamClient == 0 ? "not running" : "unknown";
    if (s.inputMonitoring >= 0) {
        out += ", input monitoring ";
        out += s.inputMonitoring == 1 ? "granted" : s.inputMonitoring == 0 ? "denied" : "not asked";
    }
    const char* kLizard = "; until then the controller stays in its keyboard-and-mouse mode: its pads move the pointer and "
                          "some buttons type keys, which the game takes as keyboard input";
    const char* kMonitoring = "; Input Monitoring is denied for this game: allow it in System Settings > Privacy & Security "
                              "> Input Monitoring and restart the game";
    if (s.gamepads > 0) {
        if (s.directGamepads > 0 && s.steamClient == 1)
            out += "; note: Steam is running and did not start the game: if Steam Input also uses this controller (its "
                   "desktop layout), its presses can reach the game a second time as keys / mouse; quit Steam, or start "
                   "the game from Steam (add it as a non-Steam game) so Steam Input gives it one virtual pad";
        return out;
    }
    if (!s.hidChecked || s.hidControllers == 0)
        return out;
    if (s.directOff) {
        out += "; a Valve controller is attached, but this version does not read Steam controllers directly on this "
               "system (on macOS that needs the Input Monitoring permission): start the game from Steam (add it as a "
               "non-Steam game) so Steam Input gives it a gamepad, or use another controller";
        out += kLizard;
        return out;
    }
    if (s.openFailed) {
        out += "; a Valve controller is attached but SDL could not open it (the \"couldn't open\" line above says why)";
        if (s.inputMonitoring == 0)
            out += kMonitoring;
        if (s.steamClient == 1)
            out += "; Steam is running and may hold the controller: quit Steam and restart the game";
        out += kLizard;
        return out;
    }
    out += "; a Valve controller is attached but is no gamepad: a wireless receiver whose controller is off, "
           "SDL_JOYSTICK_HIDAPI_STEAM=0 in the environment, or no SDL driver took it (the \"Added HIDAPI device\" "
           "lines above name the driver)";
    if (s.inputMonitoring == 0)
        out += kMonitoring;
    out += kLizard;
    return out;
}

} }
