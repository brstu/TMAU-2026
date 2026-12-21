/**
 * @file main.cpp
 * @brief Практическая работа №3: замкнутая САУ с ПИД-регулятором для моделей
 *        варианта 13 (Model 1.3, 2.7, 3.1).
 *
 * Поддерживает интерактивный режим, режим командной строки и генерацию
 * демонстрационных экспериментов (--examples) для отчёта.
 */

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "Model.h"
#include "PidController.h"
#include "PlantFactory.h"
#include "PlotLauncher.h"
#include "Simulation.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

using namespace tmau::as06801;
namespace fs = std::filesystem;

/// @brief Настройки запуска из командной строки.
struct Options {
    std::string plant = "all";        ///< 1.3, 2.7, 3.1 или all.
    SimulationMode mode = SimulationMode::FixedSteps; ///< Режим А или Б.
    bool examples = false;            ///< Сгенерировать набор экспериментов.
    bool quiet = false;               ///< Не печатать таблицу.
    bool plot = true;                 ///< Строить графики.
    bool showWindow = false;          ///< Показывать окна графиков.
    std::size_t steps = 200;          ///< Число шагов режима А.
    double tolerance = 0.5;           ///< Допуск epsilon режима Б.
    std::size_t maxSteps = 5000;      ///< Лимит шагов режима Б.
    std::optional<double> setpoint;   ///< Задание (если не задано — из предустановки).
    std::optional<double> initialOutput; ///< Начальный выход.
    double dt = 0.0;                  ///< Шаг (0 — из предустановки).
    std::optional<double> kp;         ///< Kp (если не задан — из предустановки).
    std::optional<double> ki;         ///< Ki.
    std::optional<double> kd;         ///< Kd.
    double minOutput = 0.0;           ///< Нижний предел u.
    double maxOutput = 100.0;         ///< Верхний предел u.
    bool hasLimits = false;           ///< Пределы u заданы пользователем.
};

void printUsage() {
    std::cout
        << "Использование: pid_task_03 [опции]\n"
        << "  Без опций — интерактивный режим.\n"
        << "  --plant ID     1.3 | 2.7 | 3.1 | all\n"
        << "  --mode a|b     режим А (n шагов) или Б (до |e| <= epsilon)\n"
        << "  --setpoint W   заданное значение\n"
        << "  --y0 Y         начальное значение выхода\n"
        << "  --dt DT        шаг квантования, DT > 0\n"
        << "  --kp K --ki K --kd K   коэффициенты ПИД\n"
        << "  --umin U0 --umax U1    пределы управляющего сигнала\n"
        << "  --n N          число шагов режима А\n"
        << "  --eps E        допуск epsilon режима Б\n"
        << "  --max-steps M  лимит шагов режима Б\n"
        << "  --no-plot      не строить графики\n"
        << "  --show         открыть окно с графиком\n"
        << "  --quiet        не печатать таблицу\n"
        << "  --examples     сгенерировать эксперименты для отчёта\n";
}

/// @brief Разбирает число с плавающей точкой (заменяя запятую на точку).
bool parseDouble(const std::string& text, double& value) {
    std::string normalized = text;
    std::replace(normalized.begin(), normalized.end(), ',', '.');
    char* end = nullptr;
    value = std::strtod(normalized.c_str(), &end);
    return end != normalized.c_str() && *end == '\0' && std::isfinite(value);
}

/// @brief Разбирает целое неотрицательное число.
bool parseSize(const std::string& text, std::size_t& value) {
    char* end = nullptr;
    const unsigned long long parsed = std::strtoull(text.c_str(), &end, 10);
    if (end == text.c_str() || *end != '\0' || text.empty() || text[0] == '-') {
        return false;
    }
    value = static_cast<std::size_t>(parsed);
    return true;
}

/// @brief Применяет опцию без значения; возвращает true, если опция распознана.
bool applyFlagOption(std::string_view key, Options& opt) {
    if (key == "--examples") {
        opt.examples = true;
    } else if (key == "--quiet") {
        opt.quiet = true;
    } else if (key == "--no-plot") {
        opt.plot = false;
    } else if (key == "--show") {
        opt.showWindow = true;
    } else {
        return false;
    }
    return true;
}

/// @brief Применяет строковую опцию (--plant, --mode).
bool applyStringOption(std::string_view key, std::string_view value, Options& opt) {
    if (key == "--plant") {
        opt.plant = value;
    } else if (key == "--mode") {
        if (value == "a" || value == "A") {
            opt.mode = SimulationMode::FixedSteps;
        } else if (value == "b" || value == "B") {
            opt.mode = SimulationMode::UntilError;
        } else {
            std::cerr << "Режим должен быть a или b\n";
            return false;
        }
    } else {
        return false;
    }
    return true;
}

/// @brief Применяет числовую опцию; возвращает false при ошибке разбора.
bool applyNumericOption(std::string_view key, const std::string& value, Options& opt) {
    double number = 0.0;
    std::size_t count = 0;

    if (key == "--n") {
        if (!parseSize(value, count)) return false;
        opt.steps = count;
        return true;
    }
    if (key == "--max-steps") {
        if (!parseSize(value, count)) return false;
        opt.maxSteps = count;
        return true;
    }
    if (!parseDouble(value, number)) {
        return false;
    }
    if (key == "--eps") {
        opt.tolerance = number;
        opt.mode = SimulationMode::UntilError;
    } else if (key == "--dt") {
        opt.dt = number;
    } else if (key == "--setpoint") {
        opt.setpoint = number;
    } else if (key == "--y0") {
        opt.initialOutput = number;
    } else if (key == "--kp") {
        opt.kp = number;
    } else if (key == "--ki") {
        opt.ki = number;
    } else if (key == "--kd") {
        opt.kd = number;
    } else if (key == "--umin") {
        opt.minOutput = number;
        opt.hasLimits = true;
    } else if (key == "--umax") {
        opt.maxOutput = number;
        opt.hasLimits = true;
    } else {
        return false;
    }
    return true;
}

/// @brief Разбирает аргументы; возвращает false при ошибке (печатает сообщение).
bool parseArgs(int argc, char** argv, Options& opt) {
    int index = 1;
    while (index < argc) {
        const std::string key = argv[index];
        if (key == "--help" || key == "-h") {
            printUsage();
            std::exit(0);
        }
        if (applyFlagOption(key, opt)) {
            ++index;
            continue;
        }
        if (index + 1 >= argc) {
            std::cerr << "Для опции " << key << " не указано значение\n";
            return false;
        }
        if (const std::string value = argv[index + 1];
            !applyStringOption(key, value, opt) && !applyNumericOption(key, value, opt)) {
            std::cerr << "Неизвестная или некорректная опция: " << key << " " << value << "\n";
            return false;
        }
        index += 2;
    }
    return true;
}

/// @brief Читает строку с консоли; пустой ввод возвращает defaultValue.
std::string readLine(const std::string& prompt, const std::string& defaultValue) {
    std::cout << prompt << " [" << defaultValue << "]: " << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return defaultValue;
    }
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
    return line.empty() ? defaultValue : line;
}

/// @brief Запрашивает число с проверкой условия valid.
double askDouble(const std::string& prompt, double defaultValue,
                 const std::function<bool(double)>& valid = nullptr,
                 const char* requirement = "") {
    for (;;) {
        const std::string line = readLine(prompt, std::to_string(defaultValue));
        if (double value = 0.0; parseDouble(line, value) && (!valid || valid(value))) {
            return value;
        }
        std::cout << "  Введите корректное число";
        if (requirement[0] != '\0') {
            std::cout << " (" << requirement << ")";
        }
        std::cout << ".\n";
    }
}

/// @brief Запрашивает целое число в диапазоне [minValue, maxValue].
std::size_t askSize(const std::string& prompt, std::size_t defaultValue, std::size_t minValue,
                    std::size_t maxValue) {
    for (;;) {
        const std::string line = readLine(prompt, std::to_string(defaultValue));
        if (std::size_t value = 0; parseSize(line, value) && value >= minValue &&
                                   value <= maxValue) {
            return value;
        }
        std::cout << "  Введите целое число от " << minValue << " до " << maxValue << ".\n";
    }
}

/// @brief Показатели качества переходного процесса.
struct Summary {
    std::size_t steps = 0;
    double finalOutput = 0.0;
    double finalError = 0.0;
    double maxOutput = 0.0;
    double overshootPercent = 0.0;
    long long settlingStep = -1; ///< Первый шаг, после которого |e| <= 5% |w|.
    double iae = 0.0;
};

/// @brief Находит первый шаг, начиная с которого ошибка остаётся в полосе band.
long long findSettlingStep(const std::vector<Sample>& samples, double band) {
    for (std::size_t i = samples.size(); i-- > 0;) {
        if (std::abs(samples[i].error) > band) {
            return static_cast<long long>(i + 1);
        }
    }
    return 0;
}

/// @brief Рассчитывает показатели качества по отсчётам.
Summary summarize(const std::vector<Sample>& samples, double setpoint, double dt) {
    Summary s;
    if (samples.empty()) {
        return s;
    }
    s.steps = samples.size() - 1;
    s.finalOutput = samples.back().output;
    s.finalError = samples.back().error;
    s.maxOutput = samples.front().output;
    for (const Sample& sample : samples) {
        s.maxOutput = std::max(s.maxOutput, sample.output);
    }
    if (setpoint != 0.0) {
        s.overshootPercent = std::max(0.0, (s.maxOutput - setpoint) / std::abs(setpoint) * 100.0);
        s.settlingStep = findSettlingStep(samples, 0.05 * std::abs(setpoint));
        if (s.settlingStep >= static_cast<long long>(samples.size())) {
            s.settlingStep = -1;
        }
    }
    for (std::size_t i = 1; i < samples.size(); ++i) {
        s.iae += std::abs(samples[i].error) * dt;
    }
    return s;
}

/// @brief Собирает коэффициенты регулятора из опций и предустановки.
PidParams makePidParams(const PlantPreset& preset, const Options& opt) {
    PidParams params = preset.pid;
    if (opt.kp.has_value()) params.kp = *opt.kp;
    if (opt.ki.has_value()) params.ki = *opt.ki;
    if (opt.kd.has_value()) params.kd = *opt.kd;
    if (opt.hasLimits) {
        params.minOutput = opt.minOutput;
        params.maxOutput = opt.maxOutput;
    }
    return params;
}

/// @brief Печатает сводку и таблицу, сохраняет CSV.
/// @return путь к CSV-файлу (пустая строка при ошибке).
std::string runExperiment(const PlantPreset& preset, const PidParams& params,
                          const SimulationConfig& config, const std::string& csvPath,
                          bool printTableToConsole, std::ostream& out) {
    const std::unique_ptr<Model> model = makeDefaultPlant(preset.kind);
    PidController controller(params, config.dt);
    const SimulationResult result = simulate(*model, controller, config);

    const Summary summary = summarize(result.samples, config.setpoint, config.dt);
    out << "\n=== " << preset.label << " | " << modeLabel(config.mode) << " ===\n"
        << "Задание w=" << config.setpoint << ", y0=" << config.initialOutput
        << ", dt=" << config.dt << ", Kp=" << params.kp << ", Ki=" << params.ki
        << ", Kd=" << params.kd << ", u in [" << params.minOutput << ", "
        << params.maxOutput << "]\n";
    if (config.mode == SimulationMode::UntilError) {
        out << "Допуск epsilon=" << config.tolerance << ", лимит шагов=" << config.maxSteps
            << "\n";
    }
    const double duration = static_cast<double>(summary.steps) * config.dt;
    out << "Остановка: " << stopReasonLabel(result.reason) << " (шагов: " << summary.steps
        << ", t=" << std::fixed << std::setprecision(1) << duration << ")\n"
        << "Итог: y=" << std::fixed << std::setprecision(4) << summary.finalOutput
        << ", e=" << summary.finalError << ", перерегулирование=" << std::setprecision(2)
        << summary.overshootPercent << "%, IAE=" << std::setprecision(3) << summary.iae
        << std::setprecision(4);
    if (summary.settlingStep >= 0) {
        out << ", шаг в 5%-й зоне=" << summary.settlingStep;
    } else {
        out << ", в 5%-ю зону не вошла";
    }
    out << "\n";

    if (printTableToConsole) {
        printTable(result.samples, out);
    }

    if (csvPath.empty()) {
        return std::string();
    }
    if (const fs::path path(csvPath); path.has_parent_path()) {
        std::error_code error;
        fs::create_directories(path.parent_path(), error);
    }
    if (!saveCsv(result.samples, csvPath)) {
        out << "  Не удалось сохранить CSV: " << csvPath << "\n";
        return std::string();
    }
    out << "CSV: " << csvPath << "\n";
    return csvPath;
}

/// @brief Запускает один эксперимент и возвращает путь к сохранённому CSV.
std::string runCase(const PlantPreset& preset, double kp, double ki, double kd,
                    double setpoint, double y0, const std::string& csvPath) {
    PidParams params = preset.pid;
    params.kp = kp;
    params.ki = ki;
    params.kd = kd;
    SimulationConfig cfg;
    cfg.mode = SimulationMode::FixedSteps;
    cfg.steps = 200;
    cfg.setpoint = setpoint;
    cfg.initialOutput = y0;
    cfg.dt = preset.dt;
    return runExperiment(preset, params, cfg, csvPath, false, std::cout);
}

/// @brief Запускает пример режима Б и возвращает путь к сохранённому CSV.
std::string runModeBCase(const PlantPreset& preset, double tolerance,
                         const std::string& csvPath) {
    SimulationConfig cfg;
    cfg.mode = SimulationMode::UntilError;
    cfg.tolerance = tolerance;
    cfg.maxSteps = 5000;
    cfg.setpoint = preset.setpoint;
    cfg.initialOutput = preset.initialOutput;
    cfg.dt = preset.dt;
    return runExperiment(preset, preset.pid, cfg, csvPath, false, std::cout);
}

/// @brief Генерирует набор экспериментов для отчёта (настройка и уставки).
int runExamples(const Options& opt, const std::string& exePath) {
    const std::vector<PlantPreset> presets = defaultPresets();
    const PlantPreset* p13 = findPreset(presets, "1.3");
    const PlantPreset* p27 = findPreset(presets, "2.7");
    const PlantPreset* p31 = findPreset(presets, "3.1");
    if (p13 == nullptr || p27 == nullptr || p31 == nullptr) {
        return 1;
    }

    const fs::path dir("output/examples");
    std::vector<std::string> csvFiles;
    auto add = [&csvFiles](const std::string& saved) {
        if (!saved.empty()) {
            csvFiles.push_back(saved);
        }
    };

    // Пошаговая настройка: П -> ПИ -> ПИД на Model 1.3 и Model 3.1.
    add(runCase(*p13, 0.5, 0.0, 0.0, 60.0, 20.0, (dir / "tuning_1_3_P.csv").string()));
    add(runCase(*p13, 0.5, 10.0, 0.0, 60.0, 20.0, (dir / "tuning_1_3_PI.csv").string()));
    add(runCase(*p13, 0.5, 10.0, 0.025, 60.0, 20.0, (dir / "tuning_1_3_PID.csv").string()));
    add(runCase(*p31, 2.0, 0.0, 0.0, 60.0, 20.0, (dir / "tuning_3_1_P.csv").string()));
    add(runCase(*p31, 2.0, 5.0, 0.0, 60.0, 20.0, (dir / "tuning_3_1_PI.csv").string()));
    add(runCase(*p31, 2.0, 5.0, 0.05, 60.0, 20.0, (dir / "tuning_3_1_PID.csv").string()));

    // Разные заданные значения с выбранными настройками ПИД.
    add(runCase(*p13, 0.5, 10.0, 0.025, 40.0, 20.0, (dir / "setpoint_1_3_w40.csv").string()));
    add(runCase(*p13, 0.5, 10.0, 0.025, 60.0, 20.0, (dir / "setpoint_1_3_w60.csv").string()));
    add(runCase(*p27, 2.0, 0.2, 0.0, 2.5, 0.0, (dir / "setpoint_2_7_w25.csv").string()));
    add(runCase(*p27, 2.0, 0.2, 0.0, 2.0, 0.0, (dir / "setpoint_2_7_w20.csv").string()));
    add(runCase(*p31, 2.0, 5.0, 0.05, 40.0, 20.0, (dir / "setpoint_3_1_w40.csv").string()));
    add(runCase(*p31, 2.0, 5.0, 0.05, 60.0, 20.0, (dir / "setpoint_3_1_w60.csv").string()));

    // Режим Б для иллюстрации остановки по допуску.
    add(runModeBCase(*p13, 0.5, (dir / "modeB_1_3.csv").string()));
    add(runModeBCase(*p27, 0.1, (dir / "modeB_2_7.csv").string()));
    add(runModeBCase(*p31, 0.1, (dir / "modeB_3_1.csv").string()));

    if (opt.plot && !csvFiles.empty()) {
        runPlotScript(exePath, {"--examples", dir.string()}, false);
    }
    std::cout << "\nЭксперименты сохранены в " << dir.string() << "\n";
    return 0;
}

/// @brief Интерактивный режим.
int runInteractive(Options& opt, const std::string& exePath) {
    const std::vector<PlantPreset> presets = defaultPresets();
    std::cout << "Выберите объект управления (вариант 13):\n"
              << "  1. Model 1.3 — линейная система 2-го порядка: y(t+1)=a1*y(t)+a2*y(t-1)+b*u(t)\n"
              << "  2. Model 2.7 — реле с гистерезисом: y(t+1)=a*y(t)+b*relay(u(t), y(t))\n"
              << "  3. Model 3.1 — линейный распад (Эйлер): y(t+1)=y(t)+dt*(-a*y(t)+b*u(t))\n";
    const std::size_t choice = askSize("Номер модели", 1, 1, presets.size());
    const PlantPreset preset = presets[choice - 1];

    std::cout << "\nВыберите режим симуляции:\n"
              << "  1. Режим А — фиксированное число шагов n\n"
              << "  2. Режим Б — до достижения |e| <= epsilon\n";
    opt.mode = askSize("Режим", 1, 1, 2) == 1 ? SimulationMode::FixedSteps
                                              : SimulationMode::UntilError;

    const double setpoint = askDouble("Заданное значение w", preset.setpoint);
    const double initial = askDouble("Начальное значение y0", preset.initialOutput);
    const double dt = askDouble("Шаг квантования dt", preset.dt,
                                [](double v) { return v > 0.0; }, "больше нуля");
    if (opt.mode == SimulationMode::FixedSteps) {
        opt.steps = askSize("Число шагов n", 200, 1, 100000);
    } else {
        opt.tolerance = askDouble("Допуск epsilon", 0.5,
                                  [](double v) { return v >= 0.0; }, "не меньше нуля");
        opt.maxSteps = askSize("Максимальное число шагов", 5000, 1, 100000);
    }

    std::cout << "\nПараметры ПИД-регулятора (Enter — из предустановки):\n";
    opt.kp = askDouble("Kp", preset.pid.kp);
    opt.ki = askDouble("Ki", preset.pid.ki);
    opt.kd = askDouble("Kd", preset.pid.kd);
    opt.minOutput = askDouble("u_min", preset.pid.minOutput);
    opt.maxOutput = askDouble("u_max", preset.pid.maxOutput,
                              [&opt](double v) { return v > opt.minOutput; }, "больше u_min");
    opt.hasLimits = true;

    const PidParams params = makePidParams(preset, opt);
    SimulationConfig config;
    config.mode = opt.mode;
    config.steps = opt.steps;
    config.tolerance = opt.tolerance;
    config.maxSteps = opt.maxSteps;
    config.setpoint = setpoint;
    config.initialOutput = initial;
    config.dt = dt;

    const std::string csv = "output/result_" + preset.cliName + ".csv";
    if (const std::string saved = runExperiment(preset, params, config, csv, true, std::cout);
        opt.plot && !saved.empty()) {
        runPlotScript(exePath, {saved}, opt.showWindow);
    }
    return 0;
}

/// @brief Запуск из командной строки для выбранных объектов.
int runCommandLine(const Options& opt, const std::string& exePath) {
    const std::vector<PlantPreset> presets = defaultPresets();
    std::vector<const PlantPreset*> selected;
    if (opt.plant == "all") {
        for (const PlantPreset& preset : presets) {
            selected.push_back(&preset);
        }
    } else {
        const PlantPreset* preset = findPreset(presets, opt.plant);
        if (preset == nullptr) {
            std::cerr << "Неизвестный объект: " << opt.plant
                      << " (ожидается 1.3, 2.7, 3.1 или all)\n";
            return 1;
        }
        selected.push_back(preset);
    }

    std::vector<std::string> csvFiles;
    for (const PlantPreset* preset : selected) {
        const PidParams params = makePidParams(*preset, opt);
        SimulationConfig config;
        config.mode = opt.mode;
        config.steps = opt.steps;
        config.tolerance = opt.tolerance;
        config.maxSteps = opt.maxSteps;
        config.setpoint = opt.setpoint.value_or(preset->setpoint);
        config.initialOutput = opt.initialOutput.value_or(preset->initialOutput);
        config.dt = opt.dt > 0.0 ? opt.dt : preset->dt;

        const std::string suffix = opt.mode == SimulationMode::FixedSteps ? "_a" : "_b";
        const std::string csv = "output/result_" + preset->cliName + suffix + ".csv";
        const std::string saved =
            runExperiment(*preset, params, config, csv, !opt.quiet, std::cout);
        if (!saved.empty()) {
            csvFiles.push_back(saved);
        }
    }
    if (opt.plot && !csvFiles.empty()) {
        runPlotScript(exePath, csvFiles, opt.showWindow);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::cout << "==============================================\n"
                 "Практическая работа №3, вариант 13 (Модели 1.3, 2.7, 3.1)\n"
                 "==============================================\n";

    Options opt;
    if (argc > 1 && !parseArgs(argc, argv, opt)) {
        return 1;
    }
    const std::string exePath = argc > 0 ? argv[0] : "";
    if (argc <= 1) {
        return runInteractive(opt, exePath);
    }
    if (opt.examples) {
        return runExamples(opt, exePath);
    }
    try {
        return runCommandLine(opt, exePath);
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        return 1;
    }
}
