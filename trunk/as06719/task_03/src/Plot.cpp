#include "Plot.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string_view>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <csignal>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
// The system headers provide the process environment on Linux. On macOS,
// the C runtime accessor provides that same environment without a declaration
// of a mutable global variable in our own code.
#ifdef __APPLE__
#include <crt_externs.h>
#endif
#endif

#ifndef PLOT_SCRIPT
#define PLOT_SCRIPT "src/plot.py"
#endif

namespace {

#ifdef _WIN32
// Only the trusted build-time script location goes on the command line.
// The title, axis setting and CSV are sent through the pipe.
bool runPlotProcess(std::string_view payload) {
    SECURITY_ATTRIBUTES security{sizeof(SECURITY_ATTRIBUTES), nullptr, TRUE};
    HANDLE readEnd = nullptr;
    HANDLE writeEnd = nullptr;
    if (!CreatePipe(&readEnd, &writeEnd, &security, 0)) {
        return false;
    }
    if (!SetHandleInformation(writeEnd, HANDLE_FLAG_INHERIT, 0)) {
        CloseHandle(readEnd);
        CloseHandle(writeEnd);
        return false;
    }

    const auto script = std::filesystem::path(PLOT_SCRIPT).wstring();
    std::wstring command = L"py.exe \"" + script + L"\" --stdin --show";
    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = readEnd;
    startup.hStdOutput = GetStdHandle(STD_OUTPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    PROCESS_INFORMATION process{};
    const BOOL started = CreateProcessW(nullptr, command.data(), nullptr, nullptr,
                                        TRUE, 0, nullptr, nullptr, &startup, &process);
    CloseHandle(readEnd);
    if (!started) {
        CloseHandle(writeEnd);
        return false;
    }
    std::size_t offset = 0;
    while (offset < payload.size()) {
        const auto chunk = static_cast<DWORD>(
            std::min<std::size_t>(payload.size() - offset, 4096));
        DWORD written = 0;
        if (!WriteFile(writeEnd, payload.data() + offset, chunk, &written, nullptr) ||
            written == 0) {
            break;
        }
        offset += written;
    }
    CloseHandle(writeEnd);
    const auto waitResult = WaitForSingleObject(process.hProcess, INFINITE);
    DWORD code = 1;
    const bool success = waitResult == WAIT_OBJECT_0 &&
                         GetExitCodeProcess(process.hProcess, &code) && code == 0;
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return success && offset == payload.size();
}
#else
bool sendPayload(int descriptor, std::string_view payload) {
    // When Python exits early (e.g. unavailable matplotlib), write returns EPIPE
    // instead of terminating the simulation. This program is single-threaded.
    struct sigaction ignore{};
    struct sigaction previous{};
    ignore.sa_handler = SIG_IGN;
    sigemptyset(&ignore.sa_mask);
    if (sigaction(SIGPIPE, &ignore, &previous) != 0) {
        return false;
    }
    std::size_t offset = 0;
    while (offset < payload.size()) {
        const auto size = std::min<std::size_t>(payload.size() - offset, 4096);
        const auto written = write(descriptor, payload.data() + offset, size);
        if (written < 0 && errno == EINTR) {
            continue;
        }
        if (written <= 0) {
            break;
        }
        offset += static_cast<std::size_t>(written);
    }
    sigaction(SIGPIPE, &previous, nullptr);
    return offset == payload.size();
}

bool configureIo(posix_spawn_file_actions_t& actions, const std::array<int, 2>& ends) {
    return posix_spawn_file_actions_adddup2(&actions, ends[0], STDIN_FILENO) == 0 &&
           posix_spawn_file_actions_addclose(&actions, ends[1]) == 0 &&
           (ends[0] == STDIN_FILENO ||
            posix_spawn_file_actions_addclose(&actions, ends[0]) == 0);
}

bool runPlotProcess(std::string_view payload) {
    std::array<int, 2> ends{};
    if (pipe(ends.data()) != 0) {
        return false;
    }
    posix_spawn_file_actions_t actions;
    if (posix_spawn_file_actions_init(&actions) != 0) {
        close(ends[0]);
        close(ends[1]);
        return false;
    }
    std::string executable = "python3";
    std::string script = PLOT_SCRIPT;
    std::string inputMode = "--stdin";
    std::string display = "--show";
    std::array<char*, 5> arguments{
        executable.data(), script.data(), inputMode.data(), display.data(), nullptr
    };
#ifdef __APPLE__
    const auto environment = *_NSGetEnviron();
#else
    const auto environment = ::environ;
#endif
    pid_t pid{};
    const bool started = configureIo(actions, ends) &&
        posix_spawnp(&pid, executable.c_str(), &actions, nullptr,
                     arguments.data(), environment) == 0;
    posix_spawn_file_actions_destroy(&actions);
    close(ends[0]);
    if (!started) {
        close(ends[1]);
        return false;
    }
    const bool transferred = sendPayload(ends[1], payload);
    close(ends[1]);
    int status = 0;
    pid_t finished;
    do {
        finished = waitpid(pid, &status, 0);
    } while (finished == -1 && errno == EINTR);
    return transferred && finished == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0;
}
#endif

} // namespace

bool showPlot(const SimResult& result, const std::string& title, bool timeAxis) {
    if (std::error_code ec; !std::filesystem::is_regular_file(PLOT_SCRIPT, ec)) {
        std::cerr << "[Warning] Plot script not found.\n";
        return false;
    }
    std::ostringstream data;
    auto singleLineTitle = title;
    std::replace(singleLineTitle.begin(), singleLineTitle.end(), '\n', ' ');
    std::replace(singleLineTitle.begin(), singleLineTitle.end(), '\r', ' ');
    data << singleLineTitle << '\n' << (timeAxis ? "time" : "step") << '\n';
    printCsv(data, result);
    std::cout << "Opening plot window (close it to finish)...\n" << std::flush;
    if (!runPlotProcess(data.str())) {
        std::cerr << "[Warning] Plot was not shown. Python with matplotlib is required.\n";
        return false;
    }
    return true;
}
