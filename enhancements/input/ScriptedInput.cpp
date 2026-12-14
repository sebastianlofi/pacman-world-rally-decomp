// Developer-only scripted input: parser and scheduler (input/ScriptedInput.h).
#include "input/ScriptedInput.h"

#include "input/EngineInput.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <sstream>

namespace pmr { namespace enh {

namespace {

std::string Lower(std::string s)
{
    for (char& c : s)
        c = (char)std::tolower((unsigned char)c);
    return s;
}

bool ParseNumber(const std::string& s, double* out)
{
    if (s.empty())
        return false;
    char* end = nullptr;
    double v = std::strtod(s.c_str(), &end);
    if (!end || *end || !std::isfinite(v))
        return false;
    *out = v;
    return true;
}

bool ParseInt(const std::string& s, int* out)
{
    double v;
    if (!ParseNumber(s, &v) || v != std::floor(v) || v < -1e9 || v > 1e9)
        return false;
    *out = (int)v;
    return true;
}

bool ParseAction(const std::string& s, ScriptAction* out)
{
    std::string l = Lower(s);
    if (l == "down" || l == "press")
        *out = ScriptAction::Down;
    else if (l == "up" || l == "release")
        *out = ScriptAction::Up;
    else if (l == "tap")
        *out = ScriptAction::Tap;
    else
        return false;
    return true;
}

uint64_t SecondsToMs(double s)
{
    return (uint64_t)std::llround(s * 1000.0);
}

}   // namespace

int ScriptKeyFromGameName(const char* name)
{
    int dik = DikFromName(name);
    return dik > 0 ? ScancodeFromDik(dik) : 0;
}

ScriptParseResult ParseInputScript(const std::string& text)
{
    ScriptParseResult r;
    std::istringstream in(text);
    std::string raw;
    int lineNo = 0;
    uint64_t pendingMs = 0;
    int pendingFrames = 0;
    while (std::getline(in, raw)) {
        lineNo++;
        size_t hash = raw.find('#');
        std::string line = hash == std::string::npos ? raw : raw.substr(0, hash);
        std::istringstream ls(line);
        std::vector<std::string> tok;
        for (std::string t; ls >> t;)
            tok.push_back(t);
        if (tok.empty())
            continue;
        auto error = [&](const std::string& msg) { r.errors.push_back("line " + std::to_string(lineNo) + ": " + msg); };

        ScriptCommand c;
        c.line = lineNo;
        size_t i = 0;
        double secs = 0.0;
        if (tok[0][0] == '+' && ParseNumber(tok[0].substr(1), &secs) && secs >= 0) {
            c.waitMs = SecondsToMs(secs);
            i = 1;
        } else if ((std::isdigit((unsigned char)tok[0][0]) || tok[0][0] == '.') && ParseNumber(tok[0], &secs) && secs >= 0) {
            c.absolute = true;
            c.absMs = SecondsToMs(secs);
            i = 1;
        }
        if (i >= tok.size()) {
            error("time without a command");
            continue;
        }
        // The line without its time, for the log.
        for (size_t k = i; k < tok.size(); k++)
            c.text += (k > i ? " " : "") + tok[k];
        std::string cmd = Lower(tok[i]);
        size_t n = tok.size() - i;   // command + arguments

        if (cmd == "wait" || cmd == "wait_frame") {
            if (c.absolute || c.waitMs) {
                error(cmd + " takes no time");
                continue;
            }
            int frames;
            if (n != 2 || (cmd == "wait" ? !ParseNumber(tok[i + 1], &secs) || secs < 0 : !ParseInt(tok[i + 1], &frames) || frames < 0)) {
                error(cmd + " needs one non-negative number");
                continue;
            }
            if (cmd == "wait")
                pendingMs += SecondsToMs(secs);
            else
                pendingFrames += frames;
            continue;
        }

        bool ok = true;
        if (cmd == "key") {
            c.op = ScriptOp::Key;
            if (n != 3 || !ParseAction(tok[i + 2], &c.action)) {
                error("key <name> down|up|tap");
                ok = false;
            } else
                c.name = tok[i + 1];
        } else if (cmd.size() == 4 && cmd.compare(0, 3, "pad") == 0 && cmd[3] >= '0' && cmd[3] <= '3') {
            c.pad = cmd[3] - '0';
            std::string sub = n >= 2 ? Lower(tok[i + 1]) : "";
            if (sub == "connect" && (n == 2 || n == 3)) {
                c.op = ScriptOp::PadConnect;
                c.name = n == 3 ? Lower(tok[i + 2]) : "xbox";
                static const char* const kinds[] = { "xbox", "ps4", "ps5", "switch", "gamecube", "generic",
                                                      "steam", "steamwireless", "steam2026", "steamdeck", "steamvirtual" };
                bool known = false;
                for (const char* k : kinds)
                    known |= c.name == k;
                if (!known) {
                    error("unknown pad kind " + c.name);
                    ok = false;
                }
            } else if (sub == "disconnect" && n == 2) {
                c.op = ScriptOp::PadDisconnect;
            } else if (sub == "button" && n == 4 && ParseAction(tok[i + 3], &c.action)) {
                c.op = ScriptOp::PadButton;
                c.name = Lower(tok[i + 2]);
            } else if (sub == "axis" && n == 4) {
                c.op = ScriptOp::PadAxis;
                c.name = Lower(tok[i + 2]);
                double v;
                if (!ParseNumber(tok[i + 3], &v) || v < -1.0 || v > 1.0) {
                    error("axis value must be -1..1");
                    ok = false;
                } else
                    c.value = (float)v;
            } else {
                error("pad<N> connect [kind] | disconnect | button <b> down|up|tap | axis <a> <value>");
                ok = false;
            }
        } else if (cmd == "snapshot") {
            c.op = ScriptOp::Snapshot;
            if (n != 2) {
                error("snapshot <name>");
                ok = false;
            } else {
                c.name = tok[i + 1];
                for (char ch : c.name)
                    if (!(std::isalnum((unsigned char)ch) || ch == '_' || ch == '-' || ch == '.'))
                        ok = false;
                if (!ok)
                    error("snapshot names use letters, digits, '_', '-', '.'");
            }
        } else if (cmd == "resize") {
            c.op = ScriptOp::Resize;
            if (n != 3 || !ParseInt(tok[i + 1], &c.a) || !ParseInt(tok[i + 2], &c.b) || c.a < 64 || c.b < 64) {
                error("resize <w> <h> (at least 64)");
                ok = false;
            }
        } else if (cmd == "codevar") {
            c.op = ScriptOp::CodeVar;
            int value = 0;
            c.b = 0;
            if ((n != 3 && n != 4) || !ParseInt(tok[i + 1], &c.a) || c.a < 0 ||
                (n == 4 && (!ParseInt(tok[i + 2], &c.b) || c.b < 0)) || !ParseInt(tok[i + n - 1], &value) || value < 0) {
                error("codevar <code> [index] <value> (non-negative integers, 0x.. for hex)");
                ok = false;
            } else
                c.value = (float)value;
        } else if (cmd == "autodrive") {
            c.op = ScriptOp::AutoDrive;
            std::string sub = n >= 2 ? Lower(tok[i + 1]) : "";
            double v = 0;
            int player = 1;
            std::string what = n >= 3 ? Lower(tok[i + 2]) : "";
            c.b = 0;
            if (sub == "on" && (n == 2 || ((n == 3 || n == 4) && ParseInt(tok[i + 2], &c.pad) && c.pad >= 0 && c.pad <= 3 &&
                                           (n == 3 || (ParseInt(tok[i + 3], &player) && player >= 1 && player <= 4))))) {
                c.a = 1;
                c.b = player - 1;
            } else if (sub == "off" && n == 2)
                c.a = 0;
            else if (sub == "sign" && n == 3 && ParseNumber(tok[i + 2], &v) && (v == 1.0 || v == -1.0)) {
                c.a = 2;
                c.value = (float)v;
            } else if (sub == "trail" && n == 4 && (what == "save" || what == "load")) {
                c.a = what == "save" ? 3 : 4;
                c.name = tok[i + 3];
            } else {
                error("autodrive on [pad] [player 1-4] | off | sign 1|-1 | trail save|load <file>");
                ok = false;
            }
        } else if (cmd == "log") {
            c.op = ScriptOp::Log;
            c.name = c.text.size() > 4 ? c.text.substr(4) : "";
        } else if (cmd == "quit" && n == 1) {
            c.op = ScriptOp::Quit;
        } else {
            error("unknown command " + tok[i]);
            ok = false;
        }
        if (!ok)
            continue;
        c.waitMs += pendingMs;
        c.waitFrames = pendingFrames;
        pendingMs = 0;
        pendingFrames = 0;
        r.commands.push_back(c);
    }
    return r;
}

void InputScriptPlayer::Load(std::vector<ScriptCommand> commands)
{
    m_cmds = std::move(commands);
    m_releases.clear();
    m_next = 0;
    m_frame = 0;
    m_started = false;
}

std::vector<ScriptCommand> InputScriptPlayer::Due(uint64_t nowMs)
{
    std::vector<ScriptCommand> out;
    if (!m_started) {
        m_started = true;
        m_startMs = m_prevMs = nowMs;
        m_prevFrame = 0;
    }
    m_frame++;
    // Releases of earlier taps first, so a tap followed by another tap of the same key works.
    for (size_t k = 0; k < m_releases.size();) {
        if (m_releases[k].frame <= m_frame) {
            out.push_back(m_releases[k].cmd);
            m_releases.erase(m_releases.begin() + (long)k);
        } else
            k++;
    }
    while (m_next < m_cmds.size()) {
        const ScriptCommand& c = m_cmds[m_next];
        bool due = c.absolute ? nowMs >= m_startMs + c.absMs + c.waitMs
                              : nowMs >= m_prevMs + c.waitMs;
        due = due && m_frame >= m_prevFrame + (uint64_t)c.waitFrames;
        if (!due)
            break;
        ScriptCommand run = c;
        if (c.action == ScriptAction::Tap && (c.op == ScriptOp::Key || c.op == ScriptOp::PadButton)) {
            run.action = ScriptAction::Down;
            ScriptCommand up = c;
            up.action = ScriptAction::Up;
            m_releases.push_back({ m_frame + kScriptTapFrames, up });
        }
        out.push_back(run);
        m_prevMs = nowMs;
        m_prevFrame = m_frame;
        m_next++;
    }
    return out;
}

} }
