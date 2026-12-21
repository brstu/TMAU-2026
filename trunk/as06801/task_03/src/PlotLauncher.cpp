/**
 * @file PlotLauncher.cpp
 * @brief Запуск plot.py через python/py/python3.
 */

#include "PlotLauncher.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>

#ifdef _WIN32
#include <process.h>
#else
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace tmau::as06801 {

namespace {

namespace fs = std::filesystem;

/// @brief Ищет plot.py рядом с исполняемым файлом.
fs::path locatePlotScript(const std::string& exePath) {
    std::error_code error;
    const fs::path script = fs::absolute(exePath, error).parent_path() / "plot.py";
    return !error && fs::is_regular_file(script, error) ? script : fs::path();
}

#ifdef _WIN32
/// @brief _spawnvp не ставит кавычки сам — добавляем их для аргументов с пробелами.
std::string quote(const std::string& argument) {
    if (argument.find(' ') == std::string::npos &&
        argument.find('"') == std::string::npos) {
        return argument;
    }
    std::string quoted = "\"";
    for (const char symbol : argument) {
        if (symbol == '"') {
            quoted += '\\';
        }
        quoted += symbol;
    }
    quoted += '"';
    return quoted;
}
#endif

/// @brief Запускает процесс без оболочки; true — код возврата 0.
bool runProcess(const std::vector<std::string>& command) {
#ifdef _WIN32
    std::vector<std::string> storage;
    for (const std::string& argument : command) {
        storage.push_back(quote(argument));
    }
#else
    std::vector<std::string> storage = command;
#endif
    std::vector<char*> argv;
    for (std::string& argument : storage) {
        argv.push_back(argument.data());
    }
    argv.push_back(nullptr);

#ifdef _WIN32
    return _spawnvp(_P_WAIT, argv[0], argv.data()) == 0;
#else
    const pid_t child = fork();
    if (child < 0) {
        return false;
    }
    if (child == 0) {
        execvp(argv[0], argv.data());
        _exit(127);
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0) {
        return false;
    }
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

}  // namespace

bool runPlotScript(const std::string& exePath, const std::vector<std::string>& args,
                   bool showWindow) {
    const fs::path script = locatePlotScript(exePath);
    if (script.empty()) {
        std::cout << "  plot.py не найден рядом с программой — график не построен.\n";
        return false;
    }

#ifdef _WIN32
    _putenv_s("PYTHONIOENCODING", "utf-8");
#endif
    const std::vector<std::vector<std::string>> launchers = {
        {"python"}, {"py", "-3"}, {"python3"}};
    for (const std::vector<std::string>& launcher : launchers) {
        std::vector<std::string> command = launcher;
        command.push_back(script.string());
        command.insert(command.end(), args.begin(), args.end());
        if (showWindow) {
            command.emplace_back("--show");
        }
        if (runProcess(command)) {
            return true;
        }
    }
    std::cout << "  Не удалось запустить python с matplotlib — графики не построены"
                 " (CSV сохранены).\n";
    return false;
}

}  // namespace tmau::as06801
