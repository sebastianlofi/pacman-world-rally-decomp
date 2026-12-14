#include "import/Process.h"

#include <cerrno>
#include <chrono>
#include <filesystem>
#include <system_error>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <spawn.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif

namespace fs = std::filesystem;

namespace pmr { namespace enh { namespace import {

#ifdef _WIN32

namespace {

// One argument quoted the way CommandLineToArgvW / the C runtime read it back.
std::wstring Quote(const std::wstring& a)
{
    if (!a.empty() && a.find_first_of(L" \t\n\v\"") == std::wstring::npos)
        return a;
    std::wstring o = L"\"";
    size_t slashes = 0;
    for (wchar_t c : a) {
        if (c == L'\\') {
            slashes++;
            continue;
        }
        if (c == L'"')
            o.append(slashes * 2 + 1, L'\\');
        else
            o.append(slashes, L'\\');
        slashes = 0;
        o.push_back(c);
    }
    o.append(slashes * 2, L'\\');
    o.push_back(L'"');
    return o;
}

}

ProcessResult RunProcess(const std::vector<std::string>& args, const std::string& logPath, const std::function<bool()>& keepGoing)
{
    ProcessResult r;
    if (args.empty()) {
        r.error = "no program";
        return r;
    }
    // Paths in this code base are narrow strings from std::filesystem::path::string(); turning them
    // back through path gives the same wide string Windows uses.
    std::wstring program = fs::path(args[0]).wstring();
    std::wstring cmd;
    for (size_t i = 0; i < args.size(); i++) {
        if (i)
            cmd.push_back(L' ');
        cmd += Quote(i ? fs::path(args[i]).wstring() : program);
    }
    SECURITY_ATTRIBUTES sa;
    sa.nLength = sizeof(sa);
    sa.lpSecurityDescriptor = nullptr;
    sa.bInheritHandle = TRUE;
    HANDLE log = CreateFileW(fs::path(logPath).wstring().c_str(), GENERIC_WRITE, FILE_SHARE_READ, &sa, CREATE_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
    if (log == INVALID_HANDLE_VALUE) {
        r.error = "cannot create " + logPath;
        return r;
    }
    HANDLE nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, nullptr);
    STARTUPINFOW si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = nul;
    si.hStdOutput = log;
    si.hStdError = log;
    PROCESS_INFORMATION pi;
    ZeroMemory(&pi, sizeof(pi));
    std::vector<wchar_t> line(cmd.begin(), cmd.end());
    line.push_back(0);
    BOOL ok = CreateProcessW(program.c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi);
    CloseHandle(log);
    if (nul != INVALID_HANDLE_VALUE)
        CloseHandle(nul);
    if (!ok) {
        r.error = "cannot start " + args[0] + " (error " + std::to_string((unsigned long)GetLastError()) + ")";
        return r;
    }
    r.started = true;
    for (;;) {
        DWORD w = WaitForSingleObject(pi.hProcess, 50);
        if (w != WAIT_TIMEOUT)
            break;
        if (keepGoing && !keepGoing()) {
            TerminateProcess(pi.hProcess, 1);
            WaitForSingleObject(pi.hProcess, INFINITE);
            r.cancelled = true;
            break;
        }
    }
    DWORD code = 1;
    if (!r.cancelled && GetExitCodeProcess(pi.hProcess, &code))
        r.exitCode = (int)code;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return r;
}

bool IsRunnableFile(const std::string& path)
{
    std::error_code ec;
    return fs::is_regular_file(path, ec);
}

#else

ProcessResult RunProcess(const std::vector<std::string>& args, const std::string& logPath, const std::function<bool()>& keepGoing)
{
    ProcessResult r;
    if (args.empty()) {
        r.error = "no program";
        return r;
    }
    std::vector<char*> argv;
    for (const std::string& a : args)
        argv.push_back(const_cast<char*>(a.c_str()));
    argv.push_back(nullptr);
    posix_spawn_file_actions_t fa;
    posix_spawn_file_actions_init(&fa);
    posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 1, logPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_adddup2(&fa, 1, 2);
    pid_t pid = 0;
    int e = posix_spawn(&pid, args[0].c_str(), &fa, nullptr, argv.data(), environ);
    posix_spawn_file_actions_destroy(&fa);
    if (e != 0) {
        r.error = "cannot start " + args[0] + " (error " + std::to_string(e) + ")";
        return r;
    }
    r.started = true;
    int status = 0;
    for (;;) {
        pid_t w = waitpid(pid, &status, WNOHANG);
        if (w == pid)
            break;
        if (w < 0) {
            if (errno == EINTR)
                continue;
            return r;
        }
        if (keepGoing && !keepGoing()) {
            kill(pid, SIGKILL);
            while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {
            }
            r.cancelled = true;
            return r;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
    }
    if (WIFEXITED(status))
        r.exitCode = WEXITSTATUS(status);
    return r;
}

bool IsRunnableFile(const std::string& path)
{
    std::error_code ec;
    return fs::is_regular_file(path, ec) && access(path.c_str(), X_OK) == 0;
}

#endif

} } }
