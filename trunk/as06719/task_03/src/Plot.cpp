#include "Plot.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <system_error>

// Путь к plot.py подставляет CMake; запасной вариант — запуск из каталога task_03
#ifndef PLOT_SCRIPT
#define PLOT_SCRIPT "src/plot.py"
#endif

namespace {

std::string quoteArg(const std::string& text) {
    return "\"" + text + "\"";
}

} // namespace

bool showPlot(const SimResult& result, const std::string& title, bool timeAxis,
              const std::string& csvPath) {
    namespace fs = std::filesystem;
    std::error_code ec;

    if (!fs::exists(PLOT_SCRIPT, ec)) {
        std::cerr << "[Warning] Plot script not found: " << PLOT_SCRIPT << '\n';
        return false;
    }

    std::string csv = csvPath;
    bool isTemporary = false;
    if (csv.empty()) {
        csv = (fs::temp_directory_path(ec) / "pid_last_run.csv").string();
        isTemporary = true;
        if (!writeCsv(csv, result)) {
            std::cerr << "[Warning] Cannot write temporary file for the plot: " << csv << '\n';
            return false;
        }
    }

#ifdef _WIN32
    const char* python = "py";
#else
    const char* python = "python3";
#endif

    std::string command = std::string(python) + " " + quoteArg(PLOT_SCRIPT) +
                          " --csv " + quoteArg(csv) + " --show --title " + quoteArg(title) +
                          (timeAxis ? " --time" : "");
#ifdef _WIN32
    command = "\"" + command + "\""; // cmd /c снимает внешние кавычки
#endif

    std::cout << "Opening plot window (close it to finish)...\n";
    const int rc = std::system(command.c_str());
    if (isTemporary) std::remove(csv.c_str());

    if (rc != 0) {
        std::cerr << "[Warning] Plot was not shown. Python with matplotlib is required "
                     "(pip install matplotlib).\n";
        return false;
    }
    return true;
}
