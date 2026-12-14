// Runs another program and waits for it (the importer uses it for the player's own FFmpeg,
// import/MovieConvert.h). No shell: the arguments go to the program as they are. Its standard
// output and error go to a log file; standard input is empty. POSIX: posix_spawn; Windows:
// CreateProcessW without a console window.
#pragma once

#include <functional>
#include <string>
#include <vector>

namespace pmr { namespace enh { namespace import {

struct ProcessResult
{
    bool started = false;
    bool cancelled = false;          // `keepGoing` returned false: the program was stopped
    int exitCode = -1;               // -1 if it did not end normally (a signal, or not started)
    std::string error;               // why it did not start
};

// args[0] is the program's full path. `logPath` receives standard output and error (created or
// truncated). `keepGoing` (may be empty) is called about every 50 ms while the program runs;
// returning false stops it.
ProcessResult RunProcess(const std::vector<std::string>& args, const std::string& logPath,
                         const std::function<bool()>& keepGoing = std::function<bool()>());

// True if `path` is a regular file this process may run (POSIX: execute permission).
bool IsRunnableFile(const std::string& path);

} } }
