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

namespace {

namespace fs = std::filesystem;

// Путь к plot.py: скрипт копируется CMake в каталог исполняемого файла.
fs::path locatePlotScript(const char* argv0) {
    std::error_code error;
    const fs::path script = fs::absolute(argv0, error).parent_path() / "plot.py";
    return !error && fs::is_regular_file(script, error) ? script : fs::path();
}

#ifdef _WIN32
// _spawnvp склеивает аргументы через пробел и сам кавычек не ставит.
std::string quote(const std::string& argument) {
    return argument.find(' ') == std::string::npos ? argument : "\"" + argument + "\"";
}
#endif

// Запускает программу без командной оболочки: аргументы передаются массивом, поэтому
// имена файлов не могут внедрить команду. true — процесс завершился с кодом 0.
bool runProcess(const std::vector<std::string>& command) {
#ifdef _WIN32
    std::vector<std::string> storage;
    for (const std::string& argument : command) storage.push_back(quote(argument));
#else
    std::vector<std::string> storage = command;
#endif
    std::vector<char*> argv;
    for (std::string& argument : storage) argv.push_back(argument.data());
    argv.push_back(nullptr);

#ifdef _WIN32
    return _spawnvp(_P_WAIT, argv[0], argv.data()) == 0;
#else
    const pid_t child = fork();
    if (child < 0) return false;
    if (child == 0) {
        execvp(argv[0], argv.data());
        _exit(127);  // программа не найдена
    }
    int status = 0;
    if (waitpid(child, &status, 0) < 0) return false;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
#endif
}

}  // namespace

void showPlots(const char* argv0, const std::vector<std::string>& csvFiles) {
    if (csvFiles.empty()) return;
    const fs::path script = locatePlotScript(argv0);
    if (script.empty()) {
        std::cout << "\nplot.py не найден — график не построен (csv сохранены).\n";
        return;
    }

    std::cout << "\nПостроение графиков: " << script.string() << "\n" << std::flush;
#ifdef _WIN32
    _putenv_s("PYTHONIOENCODING", "utf-8");  // консоль в UTF-8, python должен писать так же
#endif
    const std::vector<std::vector<std::string>> launchers = {{"python"}, {"py", "-3"}, {"python3"}};
    for (std::vector<std::string> command : launchers) {
        command.push_back(script.string());
        command.emplace_back("--show");
        command.insert(command.end(), csvFiles.begin(), csvFiles.end());
        if (runProcess(command)) return;
    }
    std::cout << "Не удалось запустить python/matplotlib — график не показан (csv сохранены).\n";
}
