/**
 * @file main.cpp
 * @brief Точка входа программы моделирования САУ с ПИД-регулятором.
 */

#include "models.h"
#include "pid.h"
#include "simulation.h"

#include <array>
#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <locale>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <limits.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

static int readInt(const std::string& prompt, int def, int minV, int maxV) {
    while (true) {
        std::cout << prompt << " [" << def << "]: ";
        std::string line;
        std::getline(std::cin, line);
        if (line.empty()) return def;

        std::stringstream ss(line);
        int v;
        if (char extra{}; ss >> v && !(ss >> extra) && v >= minV && v <= maxV) {
            return v;
        }

        std::cout << "Введите целое от " << minV << " до " << maxV << ".\n";
    }
}

static double readDouble(const std::string& prompt, double def) {
    while (true) {
        std::cout << prompt << " [" << def << "]: ";
        std::string line;
        std::getline(std::cin, line);
        if (line.empty()) return def;

        for (char& c : line) {
            if (c == ',') c = '.';
        }

        std::stringstream ss(line);
        ss.imbue(std::locale::classic());
        double v;

        if (char extra{}; ss >> v && !(ss >> extra)) {
            return v;
        }

        std::cout << "Введите корректное число.\n";
    }
}

static std::string getExecutableDirectory(const char* argv0) {
#ifdef _WIN32
    if (std::array<char, MAX_PATH> buf{};
        [&buf]() {
            const DWORD len = GetModuleFileNameA(
                nullptr,
                buf.data(),
                static_cast<DWORD>(buf.size())
            );
            return len > 0 && len < buf.size();
        }()) {
        std::string p(buf.data());

        if (const auto pos = p.find_last_of("\\/");
            pos != std::string::npos) {
            return p.substr(0, pos);
        }
    }
#else
    if (std::array<char, PATH_MAX> buf{};
        realpath(argv0, buf.data()) != nullptr) {
        std::string p(buf.data());

        if (const auto pos = p.find_last_of('/');
            pos != std::string::npos) {
            return p.substr(0, pos);
        }
    }
#endif

    std::string p = argv0 ? argv0 : "variant4";
    const auto pos = p.find_last_of("\\/");

    return pos == std::string::npos ? "." : p.substr(0, pos);
}

static std::string joinPath(
    const std::string& dir,
    const std::string& file
) {
#ifdef _WIN32
    const char sep = '\\';
#else
    const char sep = '/';
#endif

    if (dir.empty()) return file;
    if (dir.back() == '/' || dir.back() == '\\') return dir + file;

    return dir + sep + file;
}

static bool fileExists(const std::string& fileName) {
    std::ifstream file(fileName.c_str());
    return static_cast<bool>(file);
}

static std::string findPlotScript(const std::string& exeDir) {
    const std::string local = joinPath(exeDir, "plot.py");

    if (fileExists(local)) {
        return local;
    }

#ifdef PLOT_SCRIPT_SOURCE_PATH
    if (fileExists(PLOT_SCRIPT_SOURCE_PATH)) {
        return PLOT_SCRIPT_SOURCE_PATH;
    }
#endif

    return local;
}

static std::string getOutputDir(const std::string& exeDir) {
#ifdef PLOT_SCRIPT_SOURCE_PATH
    const std::string src = PLOT_SCRIPT_SOURCE_PATH;

    if (const auto pos = src.find_last_of("\\/");
        pos != std::string::npos) {
        return src.substr(0, pos);
    }
#endif

    return exeDir;
}

static int startProcess(
    const std::string& interpreter,
    const std::vector<std::string>& arguments
) {
    std::vector<std::string> storage;
    storage.reserve(arguments.size() + 1);
    storage.push_back(interpreter);

    for (const auto& argument : arguments) {
        storage.push_back(argument);
    }

#ifdef _WIN32
    std::vector<const char*> argv;
    argv.reserve(storage.size() + 1);

    for (const auto& argument : storage) {
        argv.push_back(argument.c_str());
    }

    argv.push_back(nullptr);

    return static_cast<int>(
        _spawnvp(_P_WAIT, interpreter.c_str(), argv.data())
    );
#else
    std::vector<char*> argv;
    argv.reserve(storage.size() + 1);

    for (auto& argument : storage) {
        argv.push_back(argument.data());
    }

    argv.push_back(nullptr);

    const pid_t pid = fork();

    if (pid < 0) {
        return -1;
    }

    if (pid == 0) {
        execvp(interpreter.c_str(), argv.data());
        _exit(127);
    }

    int status = 0;
    pid_t result;

    do {
        result = waitpid(pid, &status, 0);
    } while (result == -1 && errno == EINTR);

    if (result == -1) {
        return -1;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    return -1;
#endif
}

static int runPlot(
    const std::string& script,
    const std::string& csv,
    const std::string& png
) {
    std::cout << "\nЗапуск Python для построения графика...\n";
    std::cout << "Скрипт: " << script << '\n';
    std::cout.flush();

    if (!fileExists(script)) {
        std::cerr << "Не найден plot.py: " << script << '\n';
        return 1;
    }

    const std::vector<std::string> arguments = {
        script,
        csv,
        "--output",
        png
    };

#ifdef _WIN32
    const int pyResult = startProcess(
        "py",
        {"-3", script, csv, "--output", png}
    );

    if (pyResult != -1) {
        return pyResult;
    }

    return startProcess("python", arguments);
#else
    const int python3Result = startProcess("python3", arguments);

    if (python3Result != 127 && python3Result != -1) {
        return python3Result;
    }

    return startProcess("python", arguments);
#endif
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout.imbue(std::locale::classic());

    std::cout << "==================================================\n";
    std::cout << " ЛАБОРАТОРНАЯ РАБОТА №3 — ВАРИАНТ 4 (ПИД-САУ)\n";
    std::cout << "==================================================\n\n";

    std::cout << "Выберите объект управления:\n";
    std::cout << "1. Model 1.4 — дискретный интегратор с потерями\n";
    std::cout << "2. Model 2.6 — асимметричная полиномиальная модель\n";
    std::cout << "3. Model 3.8 — линейно-квадратичное затухание\n";

    const int plantChoice = readInt("Номер объекта", 3, 1, 3);

    const double dt = 0.1;
    std::unique_ptr<Model> model = createModel(plantChoice, const_cast<double&>(dt));

    std::cout << "\nВыберите режим симуляции:\n";
    std::cout << "1. Режим А — фиксированное количество шагов n\n";
    std::cout << "2. Режим Б — до достижения |e| <= epsilon\n";

    const int modeChoice = readInt("Номер режима", 2, 1, 2);

    SimulationRequest req;
    req.mode = (modeChoice == 1)
        ? SimulationMode::FixedSteps
        : SimulationMode::UntilError;

    if (req.mode == SimulationMode::FixedSteps) {
        req.fixedSteps = readInt(
            "Количество шагов n",
            100,
            1,
            10000
        );
    }
    else {
        req.epsilon = readDouble("Порог |e| epsilon", 0.01);
        req.maxSteps = readInt("Максимум шагов", 5000, 1, 100000);
    }

    req.setpoint = readDouble("Заданное значение (уставка) w", 1.0);
    req.dt = readDouble("Шаг квантования dt", dt);
    req.initialY = readDouble("Начальное значение y(0)", 0.0);

    PIDConfig cfg;
    std::cout << "\nПараметры ПИД-регулятора:\n";

    cfg.Kp = readDouble("Kp", 2.0);
    cfg.Ki = readDouble("Ki", 1.0);
    cfg.Kd = readDouble("Kd", 0.0);
    cfg.dt = req.dt;
    cfg.uMin = readDouble("Минимальное управление uMin", 0.0);
    cfg.uMax = readDouble("Максимальное управление uMax", 20.0);

    PIDController pid(cfg);

    std::cout << "\nМодель: " << model->name() << '\n';

    const auto rows = runClosedLoop(*model, pid, req);

    printTable(rows);

    const std::string exeDir = getExecutableDirectory(
        argc > 0 ? argv[0] : "variant4"
    );

    const std::string outDir = getOutputDir(exeDir);
    const std::string csvFile = joinPath(outDir, "results_pid.csv");
    const std::string pngFile = joinPath(outDir, "results_plot.png");
    const std::string script = findPlotScript(exeDir);

    if (!saveCsv(rows, csvFile)) {
        std::cerr << "Не удалось сохранить CSV: " << csvFile << '\n';
        return 1;
    }

    std::cout << "\nРезультаты сохранены в " << csvFile << '\n';

    if (const int plotStatus = runPlot(script, csvFile, pngFile);
        plotStatus != 0) {
        std::cout << "\nГрафик не построен.\n";
        std::cout << "Проверьте установку Python и Matplotlib:\n";
        std::cout << "python -m pip install matplotlib\n";
    }
    else {
        std::cout << "\nГрафик сохранён: " << pngFile << '\n';
        std::cout << "Окно графика должно открыться на экране.\n";
        std::cout << "Закройте окно графика, чтобы завершить программу.\n";
    }

    std::cout << "\nМоделирование завершено.\n";
    return 0;
}