#include "EulerDecayModel.h"
#include "Excitation.h"
#include "MemoryInputModel.h"
#include "Report.h"
#include "Simulation.h"
#include "SqrtModulatedModel.h"

#include <cmath>
#include <cstddef>
#include <filesystem>
#include <iostream>
#include <locale>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

using namespace lab01;

/** @brief Исключение для корректного завершения при закрытом вводе. */
class InputClosed : public std::runtime_error {
public:
    InputClosed() : std::runtime_error("Input closed.") {}
};

/** @brief Включить UTF-8 в консоли Windows для кириллических путей. */
void enableUtf8Console() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

/** @brief Прочитать строку; при EOF сообщить об этом вызывающему коду. */
std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) {
        throw InputClosed();
    }
    return line;
}

/** @brief Прочитать целое число в заданном диапазоне. */
int readBoundedInt(const std::string& prompt, int minimum, int maximum, int defaultValue) {
    for (;;) {
        const std::string line = readLine(prompt + " [" + std::to_string(defaultValue) + "]: ");
        if (line.find_first_not_of(" \t\r") == std::string::npos) {
            return defaultValue;
        }
        std::istringstream input(line);
        input.imbue(std::locale::classic());
        long long value = 0;
        if ((input >> value) && (input >> std::ws).eof() &&
            value >= minimum && value <= maximum) {
            return static_cast<int>(value);
        }
        std::cout << "[Error] Enter an integer from " << minimum << " to " << maximum << ".\n";
    }
}

/** @brief Прочитать конечное вещественное число. */
double readFiniteDouble(const std::string& prompt, double defaultValue) {
    for (;;) {
        std::ostringstream hint;
        hint << defaultValue;
        const std::string line = readLine(prompt + " [" + hint.str() + "]: ");
        if (line.find_first_not_of(" \t\r") == std::string::npos) {
            return defaultValue;
        }
        std::istringstream input(line);
        input.imbue(std::locale::classic());
        double value = 0.0;
        if ((input >> value) && (input >> std::ws).eof() && std::isfinite(value)) {
            return value;
        }
        std::cout << "[Error] Enter a finite number.\n";
    }
}

/** @brief Выбранная модель вместе с тегом для файлов. */
struct ModelSelection {
    std::unique_ptr<ProcessModel> model;
    std::string tag;
};

/** @brief Создать модель 1.7 с тегом. */
ModelSelection makeMemoryModel(double a, double b1, double b2, double b3) {
    auto model = std::make_unique<MemoryInputModel>(a, b1, b2, b3);
    return {std::move(model), "model_1_7"};
}

/** @brief Создать модель 2.9 с тегом. */
ModelSelection makeSqrtModel(double a, double b) {
    auto model = std::make_unique<SqrtModulatedModel>(a, b);
    return {std::move(model), "model_2_9"};
}

/** @brief Создать модель 3.1 с тегом. */
ModelSelection makeEulerModel(double a, double dt, double y0) {
    auto model = std::make_unique<EulerDecayModel>(a, dt, y0);
    return {std::move(model), "model_3_1"};
}

/** @brief Модели варианта 7 со значениями по умолчанию. */
std::vector<ModelSelection> defaultModels() {
    std::vector<ModelSelection> models;
    models.push_back(makeMemoryModel(0.6, 0.5, 0.3, 0.2));
    models.push_back(makeSqrtModel(0.7, 1.0));
    models.push_back(makeEulerModel(1.0, 0.1, 1.0));
    return models;
}

/** @brief Интерактивный выбор моделей и их коэффициентов. */
std::vector<ModelSelection> chooseModels() {
    std::cout << "\nSelect model:\n"
                 "  1. Model 1.7 (linear input memory)\n"
                 "  2. Model 2.9 (square-root modulation)\n"
                 "  3. Model 3.1 (Euler decay)\n"
                 "  4. All models\n";
    const int choice = readBoundedInt("Your choice (1-4)", 1, 4, 4);

    std::vector<ModelSelection> models;
    if (choice == 1 || choice == 4) {
        std::cout << "\n--- Model 1.7 coefficients ---\n";
        const double a = readFiniteDouble("a ", 0.6);
        const double b1 = readFiniteDouble("b1", 0.5);
        const double b2 = readFiniteDouble("b2", 0.3);
        const double b3 = readFiniteDouble("b3", 0.2);
        models.push_back(makeMemoryModel(a, b1, b2, b3));
    }
    if (choice == 2 || choice == 4) {
        std::cout << "\n--- Model 2.9 coefficients ---\n";
        const double a = readFiniteDouble("a", 0.7);
        const double b = readFiniteDouble("b", 1.0);
        models.push_back(makeSqrtModel(a, b));
    }
    if (choice == 3 || choice == 4) {
        std::cout << "\n--- Model 3.1 coefficients ---\n"
                     "(u does not enter dy/dt = -a*y; the process starts at y0)\n";
        const double a = readFiniteDouble("a ", 1.0);
        const double dt = readFiniteDouble("dt", 0.1);
        const double y0 = readFiniteDouble("y0", 1.0);
        models.push_back(makeEulerModel(a, dt, y0));
    }
    return models;
}

/** @brief Интерактивный выбор входных воздействий. */
std::vector<SignalKind> chooseSignals() {
    std::cout << "\nSelect input signal:\n"
                 "  1. Step      u = 1\n"
                 "  2. Impulse   u(0) = 1, u(t>0) = 0\n"
                 "  3. Harmonic  u = sin(t)\n"
                 "  4. All signals\n";
    const int choice = readBoundedInt("Your choice (1-4)", 1, 4, 4);
    if (choice == 4) {
        return std::vector<SignalKind>(kAllSignals.begin(), kAllSignals.end());
    }
    return {kAllSignals[static_cast<std::size_t>(choice - 1)]};
}

/** @brief Найти корень проекта по наличию CMakeLists.txt и src. */
std::filesystem::path findProjectRoot() {
    std::error_code error;
    std::filesystem::path directory = std::filesystem::current_path(error);
    if (error) {
        return std::filesystem::path(".");
    }

    for (;;) {
        if (std::filesystem::exists(directory / "CMakeLists.txt", error) &&
            std::filesystem::exists(directory / "src", error)) {
            return directory;
        }
        const std::filesystem::path parent = directory.parent_path();
        if (parent.empty() || parent == directory) {
            break;
        }
        directory = parent;
    }
    return std::filesystem::current_path(error);
}

/** @brief Путь для печати относительно корня проекта. */
std::string displayPath(const std::filesystem::path& path,
                        const std::filesystem::path& root) {
    std::error_code error;
    const std::filesystem::path relative = std::filesystem::relative(path, root, error);
    if (error || relative.empty()) {
        return path.string();
    }
    return relative.generic_string();
}

/** @brief Проверить устойчивость всех выбранных моделей. */
void reportStability(const std::vector<ModelSelection>& models) {
    for (const auto& selection : models) {
        const StabilityReport report = selection.model->stability();
        std::cout << "[Stability] " << selection.tag << ": " << report.explanation << '\n';
        if (report.stable) {
            std::cout << "[Stability] OK: the free motion is convergent.\n";
        } else {
            std::cout << "[WARNING] The coefficients produce a divergent process!\n";
        }
    }
}

/**
 * @brief Выполнить набор опытов и сохранить все результаты.
 * @param models Выбранные модели.
 * @param signals Выбранные воздействия.
 * @param steps Число шагов.
 * @param docDir Каталог для CSV и графиков.
 * @param projectRoot Корень проекта для относительных путей.
 * @return Сводки по всем опытам.
 */
std::vector<RunSummary> runBatch(const std::vector<ModelSelection>& models,
                                 const std::vector<SignalKind>& signals,
                                 std::size_t steps,
                                 const std::filesystem::path& docDir,
                                 const std::filesystem::path& projectRoot) {
    std::vector<RunSummary> summaries;
    for (const auto& selection : models) {
        for (const SignalKind signal : signals) {
            const RunResult result = simulate(*selection.model, selection.tag,
                                              selection.model->displayName(), signal, steps);
            printTable(result, std::cout);

            const std::string fileName = selection.tag + "_" + result.signalTag + ".csv";
            const std::filesystem::path csvPath = docDir / fileName;
            writeCsv(csvPath, result);

            const Statistics statistics = summarize(result);
            summaries.push_back({selection.tag, result.signalTag, fileName,
                                 statistics.minOutput, statistics.maxOutput,
                                 statistics.finalOutput});
            std::cout << "Saved to " << displayPath(csvPath, projectRoot) << '\n';
        }
    }

    writeSummaryCsv(docDir / "summary.csv", summaries);
    writeLastRun(docDir / "last_run.txt", summaries);
    printSummaryTable(summaries, std::cout);
    return summaries;
}

/** @brief Параметры командной строки. */
struct Options {
    bool all = false;              ///< Неинтерактивный прогон всех моделей и сигналов.
    std::size_t steps = 30;        ///< Число шагов.
    std::optional<std::filesystem::path> output; ///< Каталог результатов.
    bool help = false;             ///< Показать справку.
};

/** @brief Разобрать аргументы командной строки. */
Options parseOptions(int argc, char* argv[]) {
    Options options;
    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--all") {
            options.all = true;
        } else if (argument == "--steps") {
            if (index + 1 >= argc) {
                throw std::invalid_argument("--steps needs a value.");
            }
            std::istringstream input(argv[++index]);
            input.imbue(std::locale::classic());
            long long value = 0;
            if (!(input >> value) || !(input >> std::ws).eof() ||
                value < 1 || value > static_cast<long long>(kMaxSteps)) {
                throw std::invalid_argument("--steps must be an integer from 1 to 1000.");
            }
            options.steps = static_cast<std::size_t>(value);
        } else if (argument == "--output") {
            if (index + 1 >= argc) {
                throw std::invalid_argument("--output needs a directory.");
            }
            options.output = std::filesystem::path(argv[++index]);
        } else if (argument == "--help" || argument == "-h") {
            options.help = true;
        } else {
            throw std::invalid_argument("Unknown argument: " + argument);
        }
    }
    return options;
}

/** @brief Напечатать справку. */
void printUsage() {
    std::cout << "Usage: ControlModels [--all] [--steps N] [--output DIR]\n"
                 "  no arguments  - interactive menu;\n"
                 "  --all         - run all three models with all three signals;\n"
                 "  --steps N     - number of steps, 1..1000 (default 30);\n"
                 "  --output DIR  - directory for CSV files (default: <project>/doc).\n";
}

/** @brief Точка входа. */
int run(int argc, char* argv[]) {
    enableUtf8Console();
    const Options options = parseOptions(argc, argv);
    if (options.help) {
        printUsage();
        return 0;
    }

    const std::filesystem::path projectRoot = findProjectRoot();
    const std::filesystem::path docDir = options.output
        ? *options.output
        : projectRoot / "doc";

    std::error_code error;
    std::filesystem::create_directories(docDir, error);
    if (error) {
        throw std::runtime_error("Cannot create output directory: " + docDir.string());
    }

    std::cout << "=== Modeling of controlled objects (Variant 7) ===\n"
                 "Student: Martysiuk M. R., group AS-68\n"
                 "Model 1.7: y(t+1) = a*y(t) + b1*u(t) + b2*u(t-1) + b3*u(t-2)\n"
                 "Model 2.9: y(t+1) = a*y(t) + b*sqrt(|u(t)|)*sign(u(t))\n"
                 "Model 3.1: dy/dt = -a*y, explicit Euler, initial value y0\n";

    std::vector<ModelSelection> models;
    std::vector<SignalKind> signals;
    std::size_t steps = options.steps;
    if (options.all) {
        models = defaultModels();
        signals.assign(kAllSignals.begin(), kAllSignals.end());
        std::cout << "\nMode: all models, all signals, " << steps << " steps.\n";
    } else {
        std::cout << "\nPress Enter to accept the value in brackets.\n";
        steps = static_cast<std::size_t>(readBoundedInt(
            "Number of steps n (1-1000)", 1, static_cast<int>(kMaxSteps),
            static_cast<int>(options.steps)));
        models = chooseModels();
        signals = chooseSignals();
    }

    reportStability(models);
    const auto summaries = runBatch(models, signals, steps, docDir, projectRoot);

    std::cout << "\nSimulation finished. Files written: " << summaries.size() << '\n';
    std::cout << "Results are in: " << displayPath(docDir, projectRoot) << '\n';
    std::cout << "Summary: " << displayPath(docDir / "summary.csv", projectRoot) << '\n';
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        return run(argc, argv);
    } catch (const InputClosed&) {
        std::cout << "\nInput closed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
