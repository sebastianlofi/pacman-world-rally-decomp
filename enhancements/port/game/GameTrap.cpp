// The stop of the native game build's bring-up bridge (port/game_link_report.py --bridge, game.cmake
// PMR_GAME_BRIDGE): every name the native link does not define yet is a function that calls this, so the game stops
// at the first one it reaches, with the name and its report class, instead of running on with a bad call.
// While the bring-up lasts, a crash signal also prints the call stack (set PMR_GAME_NO_BACKTRACE to leave the
// signals alone, e.g. under a debugger).
#ifndef _WIN32
#include <execinfo.h>
#include <signal.h>
#if defined(__APPLE__)
#include <sys/ucontext.h>
#else
#include <ucontext.h>
#endif
#include <unistd.h>
#endif

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

namespace {

#ifdef _WIN32
void PrintStack() {}
#else
void PrintStack()
{
    void* frames[64];
    int n = backtrace(frames, 64);
    backtrace_symbols_fd(frames, n, 2);
}

void OnCrash(int sig, siginfo_t* info, void* uc)
{
    unsigned long pc = 0;
#if defined(__APPLE__) && defined(__aarch64__)
    pc = static_cast<ucontext_t*>(uc)->uc_mcontext->__ss.__pc;
#elif defined(__APPLE__) && defined(__x86_64__)
    pc = static_cast<ucontext_t*>(uc)->uc_mcontext->__ss.__rip;
#elif defined(__linux__) && defined(__x86_64__)
    pc = static_cast<ucontext_t*>(uc)->uc_mcontext.gregs[REG_RIP];
#elif defined(__linux__) && defined(__aarch64__)
    pc = static_cast<ucontext_t*>(uc)->uc_mcontext.pc;
#endif
    char msg[160];
    int n = std::snprintf(msg, sizeof(msg), "pmr_game: signal %d at pc %#lx, address %p; call stack:\n", sig, pc,
                          info ? info->si_addr : nullptr);
    (void)!write(2, msg, n > 0 ? static_cast<size_t>(n) : 0);
    void* at = reinterpret_cast<void*>(pc);
    backtrace_symbols_fd(&at, 1, 2);
    PrintStack();
    signal(sig, SIG_DFL);
    raise(sig);
}

struct InstallCrashHandler
{
    InstallCrashHandler()
    {
        if (std::getenv("PMR_GAME_NO_BACKTRACE"))
            return;
        struct sigaction sa;
        std::memset(&sa, 0, sizeof(sa));
        sa.sa_sigaction = OnCrash;
        sa.sa_flags = SA_SIGINFO;
        for (int sig : {SIGSEGV, SIGBUS, SIGILL, SIGFPE, SIGABRT})   // SIGABRT: libc++abi's "pure virtual function called"
            sigaction(sig, &sa, nullptr);
    }
} g_installCrashHandler;
#endif

}  // namespace

extern "C" [[noreturn]] void pmr_game_trap(const char* name, const char* cls)
{
    std::fprintf(stderr,
                 "pmr_game: reached \"%s\", which the native build does not define yet (link report class: %s; "
                 "see enhancements/port/game_link_report.py)\n",
                 name, cls);
    std::fflush(stderr);
    PrintStack();
    std::abort();
}
