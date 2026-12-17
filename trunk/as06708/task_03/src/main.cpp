/**
 * @file main.cpp
 * @brief Console application: PID control of the plants from laboratory work No. 1.
 *
 * The program has an interactive console interface.  At startup the user
 * chooses between a single experiment and the demonstration experiments used
 * to generate the report data.  All simulation parameters are entered from
 * the keyboard; command-line options are not used.
 *
 * Both simulation modes from the assignment are implemented:
 * - Mode A: a fixed number of steps @c n;
 * - Mode B: simulation until the absolute error stays below @c epsilon.
 */
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "csv_writer.hpp"
#include "pid_controller.hpp"
#include "plant_factory.hpp"
#include "simulation.hpp"

#ifdef _WIN32
#include <windows.h>
#endif

#ifndef TMAU_SOURCE_DIR
#define TMAU_SOURCE_DIR "."
#endif

namespace {

using tmau::PidConfig;
using tmau::PidController;
using tmau::PlantConfig;
using tmau::PlantType;
using tmau::SimulationConfig;
using tmau::SimulationMetrics;
using tmau::SimulationMode;
using tmau::SimulationResult;

// Output files of the single interactive experiment have fixed names and do
// not depend on user input.
constexpr const char* kSingleCsvPath = "results/simulation.csv";
constexpr const char* kSinglePlotPath = "doc/images/simulation.png";

/**
 * @brief Parameters of one simulation run.
 */
struct RunSettings {
    PlantConfig plant;           ///< Plant type and coefficients.
    PidConfig pid;               ///< PID gains and output limits.
    SimulationConfig simulation; ///< Mode, setpoint and stopping rules.
};

/**
 * @brief Parse an integer token and validate the full token.
 * @param text Input token.
 * @return Parsed value or @c std::nullopt if the token is invalid.
 */
std::optional<int> tryParseInt(const std::string& text) noexcept {
    try {
        std::size_t consumed = 0;
        const int value = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            return std::nullopt;
        }
        return value;
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

/**
 * @brief Parse a finite double and validate the full token.
 * @param text Input token.
 * @return Parsed value or @c std::nullopt if the token is invalid.
 */
std::optional<double> tryParseDouble(const std::string& text) noexcept {
    try {
        std::size_t consumed = 0;
        const double value = std::stod(text, &consumed);
        if (consumed != text.size() || !std::isfinite(value)) {
            return std::nullopt;
        }
        return value;
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

/**
 * @brief Parse a non-negative size_t and validate the full token.
 * @param text Input token.
 * @return Parsed value or @c std::nullopt if the token is invalid.
 */
std::optional<std::size_t> tryParseSize(const std::string& text) noexcept {
    if (text.empty() || text.front() == '-') {
        return std::nullopt;
    }

    try {
        std::size_t consumed = 0;
        const unsigned long long value = std::stoull(text, &consumed);
        if (consumed != text.size()) {
            return std::nullopt;
        }
        if constexpr (sizeof(std::size_t) < sizeof(unsigned long long)) {
            if (value > static_cast<unsigned long long>(
                            std::numeric_limits<std::size_t>::max())) {
                return std::nullopt;
            }
        }
        return static_cast<std::size_t>(value);
    } catch (const std::invalid_argument&) {
        return std::nullopt;
    } catch (const std::out_of_range&) {
        return std::nullopt;
    }
}

/**
 * @brief Apply the plant input saturation to the simulation configuration.
 *
 * The non-linear model contains an internal @c sat(u) element.  Its limits are
 * passed to the PID controller so that anti-windup reacts to the actual plant
 * input, not only to the controller output limits.
 *
 * @param plant Plant configuration.
 * @param simulation Simulation configuration to update.
 */
void applyPlantInputLimits(const PlantConfig& plant,
                           SimulationConfig& simulation) {
    if (plant.type == PlantType::Nonlinear) {
        simulation.usePlantInputLimits = true;
        simulation.plantInputMin = plant.actuatorMin;
        simulation.plantInputMax = plant.actuatorMax;
    } else {
        simulation.usePlantInputLimits = false;
    }
}

/**
 * @brief Print a human-readable summary of the simulation metrics.
 * @param metrics Calculated metrics.
 * @param result Simulation result.
 */
void printMetrics(const SimulationMetrics& metrics,
                  const SimulationResult& result) {
    std::cout << std::fixed << std::setprecision(4);
    std::cout << "Максимальная |e|:          " << metrics.maxAbsError << '\n';
    std::cout << "Перерегулирование:         " << metrics.overshootPercent << " %\n";
    if (metrics.settlingTime >= 0.0) {
        std::cout << "Время установления (2%):   " << metrics.settlingTime << " с\n";
    } else {
        std::cout << "Время установления (2%):   не достигнуто\n";
    }
    std::cout << "Установившаяся ошибка:     " << metrics.steadyStateError << '\n';
    std::cout << "IAE:                       " << metrics.iae << '\n';
    std::cout << "ISE:                       " << metrics.ise << '\n';
    std::cout << "Шагов выполнено:           " << result.stepsExecuted << '\n';
    if (result.mode == SimulationMode::UntilSteady) {
        std::cout << "Установившийся режим:      "
                  << (result.steadyReached ? "достигнут" : "не достигнут") << '\n';
    }
    if (result.diverged) {
        std::cout << "Расчёт остановлен:         расходимость процесса\n";
    }
}

/**
 * @brief Run one simulation, print it and save a CSV file.
 * @param settings Run parameters.
 * @return Process exit code.
 */
int runSingle(const RunSettings& settings) {
    const auto plant = tmau::createPlant(settings.plant);
    PidController controller(settings.pid);

    const SimulationResult result =
        tmau::runSimulation(*plant, controller, settings.simulation);
    const SimulationMetrics metrics =
        tmau::computeMetrics(result, settings.simulation.dt);

    tmau::printTable(std::cout, result);
    printMetrics(metrics, result);

    if (result.diverged) {
        std::cerr << "ВНИМАНИЕ: выход объекта стал нечисловым. "
                     "Моделирование остановлено, частичные результаты "
                     "будут сохранены.\n";
    }

    if (std::string error; !tmau::writeCsv(kSingleCsvPath, result, &error)) {
        std::cerr << "Ошибка записи CSV: " << error << '\n';
        return 2;
    }
    std::cout << "CSV сохранён: " << kSingleCsvPath << '\n';
    return 0;
}

/**
 * @brief Build a plot for one CSV file using the Python helper.
 *
 * Only ASCII arguments are passed through @c std::system: the Russian title
 * is defined in the UTF-8 Python source.  This avoids cmd.exe re-encoding the
 * text to the Windows ANSI code page.  The @c --show flag opens an interactive
 * Matplotlib window while the PNG is saved as before.
 *
 * @param csvPath Source CSV file.
 * @param plotPath Destination PNG file.
 */
void buildPlot(const std::string& csvPath, const std::string& plotPath) {
    const std::filesystem::path script =
        std::filesystem::path(TMAU_SOURCE_DIR) / "plot_results.py";

    std::ostringstream command;
    command << "python \"" << script.string() << "\" --csv \"" << csvPath
            << "\" --out \"" << plotPath << "\" --show";

    // Flush the console report before the child process opens the window.
    std::cout.flush();

    const int status = std::system(command.str().c_str());
    if (status != 0) {
        std::cerr << "Не удалось построить график (код " << status << ").\n";
    } else {
        std::cout << "График сохранён: " << plotPath << '\n';
    }
}

/**
 * @brief Run the predefined set of experiments used in the report.
 *
 * The method writes one CSV file per experiment and a summary metrics file.
 * It is intended for automated generation of the report plots and tables.
 *
 * @param resultsDir Directory for CSV files.
 * @return Process exit code.
 */
int runDemo(const std::filesystem::path& resultsDir) {
    struct DemoCase {
        std::string name;
        PlantType plant;
        double setpoint;
        PidConfig pid;
        SimulationConfig simulation;
    };

    // Final gains obtained by sequential tuning (see doc/readme.md).
    const PidConfig linearPid{6.0, 2.0, 0.1, 0.1, 0.0, 10.0, true};
    const PidConfig nonlinearPid{6.0, 2.0, 0.1, 0.1, 0.0, 10.0, true};
    const PidConfig differentialPid{20.0, 1.0, 0.2, 0.1, 0.0, 10.0, true};

    const auto makeSimulation = [](SimulationMode mode, double setpoint,
                                   std::size_t steps) {
        SimulationConfig config;
        config.mode = mode;
        config.setpoint = setpoint;
        config.steps = steps;
        config.maxSteps = 5000;
        config.epsilon = 0.01;
        config.steadyWindow = 5;
        config.dt = 0.1;
        return config;
    };

    std::vector<DemoCase> cases;
    for (const double setpoint : {0.5, 1.0, 1.5}) {
        cases.emplace_back(
            std::format("linear_sp{:.6f}", setpoint), PlantType::Linear,
            setpoint, linearPid,
            makeSimulation(SimulationMode::FixedSteps, setpoint, 200));
    }
    for (const double setpoint : {0.5, 1.0, 2.0}) {
        cases.emplace_back(
            std::format("nonlinear_sp{:.6f}", setpoint), PlantType::Nonlinear,
            setpoint, nonlinearPid,
            makeSimulation(SimulationMode::FixedSteps, setpoint, 200));
    }
    for (const double setpoint : {0.5, 1.0, 1.5}) {
        cases.emplace_back(
            std::format("differential_sp{:.6f}", setpoint),
            PlantType::Differential, setpoint, differentialPid,
            makeSimulation(SimulationMode::FixedSteps, setpoint, 500));
    }

    // PID tuning stages for the linear plant (sequential tuning method).
    cases.emplace_back(
        "linear_tune_p", PlantType::Linear, 1.0,
        PidConfig{6.0, 0.0, 0.0, 0.1, 0.0, 10.0, true},
        makeSimulation(SimulationMode::FixedSteps, 1.0, 200));
    cases.emplace_back(
        "linear_tune_pi", PlantType::Linear, 1.0,
        PidConfig{6.0, 2.0, 0.0, 0.1, 0.0, 10.0, true},
        makeSimulation(SimulationMode::FixedSteps, 1.0, 200));
    cases.emplace_back(
        "linear_tune_pid", PlantType::Linear, 1.0, linearPid,
        makeSimulation(SimulationMode::FixedSteps, 1.0, 200));

    // PID tuning stages for the differential plant.
    cases.emplace_back(
        "differential_tune_p", PlantType::Differential, 1.0,
        PidConfig{20.0, 0.0, 0.0, 0.1, 0.0, 10.0, true},
        makeSimulation(SimulationMode::FixedSteps, 1.0, 500));
    cases.emplace_back(
        "differential_tune_pi", PlantType::Differential, 1.0,
        PidConfig{20.0, 1.0, 0.0, 0.1, 0.0, 10.0, true},
        makeSimulation(SimulationMode::FixedSteps, 1.0, 500));
    cases.emplace_back(
        "differential_tune_pid", PlantType::Differential, 1.0,
        differentialPid,
        makeSimulation(SimulationMode::FixedSteps, 1.0, 500));

    // Mode B demonstrations.
    cases.emplace_back(
        "linear_mode_b", PlantType::Linear, 1.0, linearPid,
        makeSimulation(SimulationMode::UntilSteady, 1.0, 0));
    cases.emplace_back(
        "nonlinear_mode_b", PlantType::Nonlinear, 1.0, nonlinearPid,
        makeSimulation(SimulationMode::UntilSteady, 1.0, 0));
    cases.emplace_back(
        "differential_mode_b", PlantType::Differential, 1.0, differentialPid,
        makeSimulation(SimulationMode::UntilSteady, 1.0, 0));

    std::error_code ec;
    std::filesystem::create_directories(resultsDir, ec);
    if (ec) {
        std::cerr << "Не удалось создать каталог результатов: " << ec.message()
                  << '\n';
        return 2;
    }

    std::ostringstream summary;
    summary << "run,plant,setpoint,mode,kp,ki,kd,steps,overshoot_percent,"
               "settling_time_s,steady_state_error,iae,ise,steady_reached\n";
    summary << std::setprecision(8);

    for (const DemoCase& demo : cases) {
        PlantConfig plantConfig = tmau::defaultPlantConfig(demo.plant);
        plantConfig.differentialDt = demo.simulation.dt;

        SimulationConfig simulation = demo.simulation;
        applyPlantInputLimits(plantConfig, simulation);

        const auto plant = tmau::createPlant(plantConfig);
        PidController controller(demo.pid);
        const SimulationResult result =
            tmau::runSimulation(*plant, controller, simulation);
        const SimulationMetrics metrics =
            tmau::computeMetrics(result, simulation.dt);

        const std::filesystem::path csvPath =
            resultsDir / (demo.name + ".csv");
        if (std::string error;
            !tmau::writeCsv(csvPath.string(), result, &error)) {
            std::cerr << "Ошибка записи '" << csvPath.string() << "': " << error
                      << '\n';
            return 2;
        }

        summary << demo.name << ','
                << tmau::plantTypeName(demo.plant) << ','
                << demo.setpoint << ','
                << (simulation.mode == SimulationMode::FixedSteps ? "A" : "B")
                << ',' << demo.pid.kp << ',' << demo.pid.ki << ','
                << demo.pid.kd << ',' << result.stepsExecuted << ','
                << metrics.overshootPercent << ',' << metrics.settlingTime << ','
                << metrics.steadyStateError << ',' << metrics.iae << ','
                << metrics.ise << ','
                << (result.steadyReached ? 1 : 0) << '\n';

        std::cout << std::format(
            "{:<24} шагов={:<5} перерег.={:<8.3g} ошибка={:.5g}",
            demo.name, result.stepsExecuted, metrics.overshootPercent,
            metrics.steadyStateError);
        if (result.diverged) {
            std::cout << " [расходимость]";
        }
        std::cout << '\n';
    }

    const std::filesystem::path summaryPath =
        resultsDir / "demo_metrics.csv";
    std::ofstream summaryFile(summaryPath);
    if (!summaryFile.is_open()) {
        std::cerr << "Не удалось записать " << summaryPath.string() << '\n';
        return 2;
    }
    summaryFile << summary.str();
    std::cout << "Сводная таблица: " << summaryPath.string() << '\n';
    return 0;
}

/**
 * @brief Read one line from standard input.
 * @return Trimmed line.
 */
std::string readLine() {
    std::string line;
    std::getline(std::cin, line);
    while (!line.empty() &&
           (line.back() == '\r' || line.back() == '\n' ||
            line.back() == ' ' || line.back() == '\t')) {
        line.pop_back();
    }
    std::size_t start = 0;
    while (start < line.size() &&
           (line[start] == ' ' || line[start] == '\t')) {
        ++start;
    }
    return line.substr(start);
}

/**
 * @brief Read an integer in a closed interval with a default value.
 * @param prompt Prompt text.
 * @param defaultValue Value used for empty input.
 * @param minValue Lower bound.
 * @param maxValue Upper bound.
 * @return Validated integer.
 */
int readInt(const std::string& prompt, int defaultValue, int minValue,
            int maxValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";
        const std::string line = readLine();
        if (line.empty()) {
            return defaultValue;
        }
        if (const auto value = tryParseInt(line);
            value.has_value() && *value >= minValue && *value <= maxValue) {
            return *value;
        }
        std::cout << "Ошибка: введите целое число от " << minValue << " до "
                  << maxValue << ".\n";
    }
}

/**
 * @brief Read a finite double with a default value.
 * @param prompt Prompt text.
 * @param defaultValue Value used for empty input.
 * @return Validated number.
 */
double readDouble(const std::string& prompt, double defaultValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";
        const std::string line = readLine();
        if (line.empty()) {
            return defaultValue;
        }
        if (const auto value = tryParseDouble(line); value.has_value()) {
            return *value;
        }
        std::cout << "Ошибка: введите число.\n";
    }
}

/**
 * @brief Read a positive size_t with a default value.
 * @param prompt Prompt text.
 * @param defaultValue Value used for empty input.
 * @return Validated positive integer.
 */
std::size_t readSize(const std::string& prompt, std::size_t defaultValue) {
    while (true) {
        std::cout << prompt << " [" << defaultValue << "]: ";
        const std::string line = readLine();
        if (line.empty()) {
            return defaultValue;
        }
        if (const auto value = tryParseSize(line);
            value.has_value() && *value > 0) {
            return *value;
        }
        std::cout << "Ошибка: введите положительное целое число.\n";
    }
}

/**
 * @brief Ask the user to confirm an action.
 * @param prompt Prompt text.
 * @param defaultValue Value used for empty input.
 * @return User answer.
 */
bool readYesNo(const std::string& prompt, bool defaultValue) {
    const int value = readInt(prompt + " (1 - да, 2 - нет)",
                              defaultValue ? 1 : 2, 1, 2);
    return value == 1;
}

/**
 * @brief Interactive selection of the work mode.
 * @return 1 for a single experiment, 2 for the demonstration set, 3 to exit.
 */
int chooseWorkMode() {
    std::cout << "\nВыберите режим работы:\n"
              << "  1. Одиночный опыт\n"
              << "  2. Демонстрационные опыты для отчёта\n"
              << "  3. Выход\n";
    return readInt("Ввод", 1, 1, 3);
}

/**
 * @brief Interactive plant selection.
 * @return Selected plant type.
 */
PlantType choosePlant() {
    std::cout << "\nВыберите объект управления:\n"
              << "  1. Линейная модель (Model 1.8)\n"
              << "  2. Нелинейная модель (Model 2.2)\n"
              << "  3. Дифференциальная модель (Model 3.6)\n";
    const int choice = readInt("Ввод", 1, 1, 3);
    return static_cast<PlantType>(choice);
}

/**
 * @brief Interactive simulation mode selection.
 * @return Selected mode.
 */
SimulationMode chooseMode() {
    std::cout << "\nВыберите режим симуляции:\n"
              << "  1. Режим А: фиксированное число шагов n\n"
              << "  2. Режим Б: до |e| <= epsilon (установившийся режим)\n";
    const int choice = readInt("Ввод", 1, 1, 2);
    return choice == 1 ? SimulationMode::FixedSteps
                       : SimulationMode::UntilSteady;
}

/**
 * @brief Get the recommended PID gains for a plant type.
 * @param type Plant type.
 * @param dt Sampling period, s.
 * @return Controller configuration with default gains and limits.
 */
PidConfig defaultPidConfig(PlantType type, double dt) {
    using enum PlantType;

    PidConfig config;
    config.dt = dt;
    switch (type) {
    case Differential:
        config.kp = 20.0;
        config.ki = 1.0;
        config.kd = 0.2;
        break;
    case Linear:
    case Nonlinear:
        config.kp = 6.0;
        config.ki = 2.0;
        config.kd = 0.1;
        break;
    }
    return config;
}

/**
 * @brief Ask the user for custom plant coefficients.
 * @param config Plant configuration to modify.
 */
void customizePlant(PlantConfig& config) {
    switch (config.type) {
    case PlantType::Linear:
        config.a1 = readDouble("a1", config.a1);
        config.a2 = readDouble("a2", config.a2);
        config.b1 = readDouble("b1", config.b1);
        config.b2 = readDouble("b2", config.b2);
        break;
    case PlantType::Nonlinear:
        config.nonlinearA = readDouble("a", config.nonlinearA);
        config.nonlinearB = readDouble("b", config.nonlinearB);
        config.actuatorMin = readDouble("uMin (sat)", config.actuatorMin);
        config.actuatorMax = readDouble("uMax (sat)", config.actuatorMax);
        break;
    case PlantType::Differential:
        config.differentialA = readDouble("a", config.differentialA);
        config.differentialB = readDouble("b", config.differentialB);
        config.differentialDt = readDouble("dt (Эйлер)", config.differentialDt);
        break;
    }
}

/**
 * @brief Interactive experiment with manual parameters.
 * @return Process exit code.
 */
int runSingleExperiment() {
    RunSettings settings;
    settings.plant = tmau::defaultPlantConfig(choosePlant());

    settings.simulation.mode = chooseMode();
    settings.simulation.setpoint =
        readDouble("\nЗаданное значение температуры w", 1.0);
    settings.simulation.dt = readDouble("Шаг квантования T0, с", 0.1);
    settings.simulation.initialY =
        readDouble("Начальное значение y0", 0.0);
    settings.simulation.initialU =
        readDouble("Начальное управление u0", 0.0);

    if (settings.plant.type == PlantType::Differential) {
        // The Euler integration step follows the sampling period by default,
        // but the user can still change it below.
        settings.plant.differentialDt = settings.simulation.dt;
    }

    if (!readYesNo("\nИспользовать коэффициенты объекта по умолчанию?", true)) {
        customizePlant(settings.plant);
    }

    applyPlantInputLimits(settings.plant, settings.simulation);

    settings.pid = defaultPidConfig(settings.plant.type, settings.simulation.dt);

    std::cout << "\nОграничения выхода ПИД-регулятора:\n";
    settings.pid.uMin = readDouble("uMin", settings.pid.uMin);
    settings.pid.uMax = readDouble("uMax", settings.pid.uMax);

    if (settings.plant.type == PlantType::Nonlinear) {
        std::cout << "Для нелинейной модели anti-windup дополнительно "
                     "учитывает внутреннее sat(u) объекта ["
                  << settings.plant.actuatorMin << ", "
                  << settings.plant.actuatorMax << "].\n";
    }

    std::cout << "\nКоэффициенты ПИД-регулятора:\n";
    settings.pid.kp = readDouble("Kp", settings.pid.kp);
    settings.pid.ki = readDouble("Ki", settings.pid.ki);
    settings.pid.kd = readDouble("Kd", settings.pid.kd);
    settings.pid.dt = settings.simulation.dt;

    if (settings.simulation.mode == SimulationMode::FixedSteps) {
        settings.simulation.steps = readSize("\nКоличество шагов n", 200);
    } else {
        settings.simulation.epsilon =
            readDouble("\nПорог |e| <= epsilon", 0.01);
        settings.simulation.maxSteps =
            readSize("Максимальное число шагов", 5000);
        settings.simulation.steadyWindow =
            readSize("Подряд идущих шагов в зоне epsilon", 5);
    }

    std::cout << '\n';
    if (const int status = runSingle(settings); status != 0) {
        return status;
    }

    // Show the result immediately after the simulation.  The script also
    // saves the PNG, so the report figure remains available.
    std::cout << '\n';
    buildPlot(kSingleCsvPath, kSinglePlotPath);
    return 0;
}

/**
 * @brief Interactive application entry point.
 * @return Process exit code.
 */
int runInteractive() {
    std::cout << "==============================================================\n"
              << "  Лабораторная работа №3: ПИД-регулятор и САУ\n"
              << "  Вариант 18, Кирик А. Д., группа АС-67\n"
              << "==============================================================\n";

    const int mode = chooseWorkMode();
    if (mode == 3) {
        return 0;
    }
    if (mode == 2) {
        return runDemo(std::filesystem::path{"results"});
    }
    return runSingleExperiment();
}

} // namespace

/**
 * @brief Application entry point.
 * @return 0 on success, non-zero on error.
 */
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    try {
        return runInteractive();
    } catch (const std::exception& exception) {
        std::cerr << "Ошибка: " << exception.what() << '\n';
        return 1;
    }
}
