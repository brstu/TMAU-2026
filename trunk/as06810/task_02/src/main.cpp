#if defined(_MSVC_LANG)
#  if _MSVC_LANG < 201703L
#    error "as06810_lab2 requires C++17: build with CMake or add /std:c++17."
#  endif
#elif defined(__cplusplus)
#  if __cplusplus < 201703L
#    error "as06810_lab2 requires C++17: build with CMake or add -std=c++17."
#  endif
#endif

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "Excitation.h"
#include "Model1_7.h"
#include "Model2_9.h"
#include "Model3_1.h"
#include "PoleAnalysis.h"
#include "Runner.h"

namespace {

    // ---------- Ввод с проверкой и значениями по умолчанию ----------

    std::string readLine(const std::string& question) {
        std::cout << question;
        std::string line;
        if (!std::getline(std::cin, line)) {
            return "";
        }
        return line;
    }

    int readBoundedInt(const std::string& question, int low, int high, int fallback) {
        for (;;) {
            const std::string line = readLine(question + " [default " + std::to_string(fallback) + "]: ");
            if (line.find_first_not_of(" \t\r") == std::string::npos) {
                return fallback;
            }
            std::istringstream reader(line);
            int value = fallback;
            std::string rest;
            if ((reader >> value) && !(reader >> rest) && value >= low && value <= high) {
                return value;
            }
            std::cout << "[Error] Enter an integer from " << low << " to " << high << ".\n";
            if (!std::cin) {
                return fallback;
            }
        }
    }

    double readReal(const std::string& question, double fallback) {
        for (;;) {
            std::ostringstream hint;
            hint << fallback;
            const std::string line = readLine(question + " [default " + hint.str() + "]: ");
            if (line.find_first_not_of(" \t\r") == std::string::npos) {
                return fallback;
            }
            std::istringstream reader(line);
            double value = fallback;
            std::string rest;
            if ((reader >> value) && !(reader >> rest)) {
                return value;
            }
            std::cout << "[Error] Enter a valid number.\n";
            if (!std::cin) {
                return fallback;
            }
        }
    }

    bool askYes(const std::string& question) {
        std::cout << question << " [y/N]: ";
        std::string line;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        return !line.empty() && (line[0] == 'y' || line[0] == 'Y');
    }

    // ---------- Работа с каталогами ----------

    std::filesystem::path findProjectRoot() {
        std::error_code ec;
        std::filesystem::path dir = std::filesystem::current_path(ec);
        if (ec) {
            return std::filesystem::path(".");
        }

        for (;;) {
            if (std::filesystem::exists(dir / "CMakeLists.txt", ec) &&
                std::filesystem::exists(dir / "src", ec)) {
                return dir;
            }
            const std::filesystem::path parent = dir.parent_path();
            if (parent.empty() || parent == dir) {
                break;
            }
            dir = parent;
        }
        return std::filesystem::current_path(ec);
    }

    std::string toDisplayPath(const std::filesystem::path& path,
                              const std::filesystem::path& root) {
        std::error_code ec;
        const std::filesystem::path relative = std::filesystem::relative(path, root, ec);
        if (ec || relative.empty()) {
            return path.string();
        }
        return relative.generic_string();
    }

    // ---------- Описание моделей и воздействий ----------

    struct SignalChoice {
        InputType kind;
        std::string label;
    };

    struct ModelEntry {
        std::unique_ptr<Model> model;
        std::string tag;
        stability::PoleReport report;
    };

    struct RunSummary {
        std::string modelTag;
        std::string signalLabel;
        double yMin = 0.0;
        double yMax = 0.0;
        double yFinal = 0.0;
        std::string csvPath;
    };

    const std::vector<SignalChoice>& allSignals() {
        static const std::vector<SignalChoice> signals = {
            { InputType::STEP,     "Step" },
            { InputType::IMPULSE,  "Impulse" },
            { InputType::HARMONIC, "Harmonic" }
        };
        return signals;
    }

    // ---------- Создание выбранных моделей ----------

    std::vector<ModelEntry> buildModels(int choice) {
        std::vector<ModelEntry> models;

        if (choice == 1 || choice == 4) {
            std::cout << "\n--- Parameters of Model 1.7 ---\n";
            const double a  = readReal("a ", 0.6);
            const double b1 = readReal("b1", 0.5);
            const double b2 = readReal("b2", 0.3);
            const double b3 = readReal("b3", 0.2);
            models.push_back(ModelEntry{
                std::make_unique<Model1_7>(a, b1, b2, b3),
                "Linear_1_7",
                stability::inspectModel1_7(a)
            });
        }

        if (choice == 2 || choice == 4) {
            std::cout << "\n--- Parameters of Model 2.9 ---\n";
            const double a = readReal("a ", 0.7);
            const double b = readReal("b ", 1.0);
            models.push_back(ModelEntry{
                std::make_unique<Model2_9>(a, b),
                "Nonlinear_2_9",
                stability::inspectModel2_9(a)
            });
        }

        if (choice == 3 || choice == 4) {
            std::cout << "\n--- Parameters of Model 3.1 ---\n";
            std::cout << "(input u does not enter dy/dt = -a*y; the process starts from y0)\n";
            const double a  = readReal("a ", 1.0);
            const double dt = readReal("dt", 0.1);
            const double y0 = readReal("y0", 1.0);
            models.push_back(ModelEntry{
                std::make_unique<Model3_1>(a, dt, y0),
                "DiffEquation_3_1",
                stability::inspectModel3_1(a, dt)
            });
        }

        return models;
    }

    // ---------- Проверка устойчивости ----------

    void showStability(const ModelEntry& entry) {
        std::cout << "\n[Stability] " << entry.tag << "\n  denominator: ";
        stability::writeDenominator(entry.report, std::cout);
        std::cout << "\n  poles:";
        for (double pole : entry.report.poles) {
            std::cout << ' ' << pole;
        }
        std::cout << "\n  spectral radius = " << entry.report.spectralRadius
                  << ", verdict: " << stability::verdictText(entry.report.verdict) << "\n";
    }

    // ---------- Один прогон: таблица в консоль и CSV в doc/ ----------

    std::optional<RunSummary> runSimulation(
            Model& model,
            const std::string& modelTag,
            const SignalChoice& signal,
            int stepCount,
            double amplitude,
            const std::filesystem::path& docDir,
            const std::filesystem::path& projectRoot) {

        const LabExcitation source(signal.kind, amplitude);
        const Trace trace = simulateSteps(model, source, stepCount);
        if (trace.output.empty()) {
            std::cout << "[Error] Empty simulation trace.\n";
            return std::nullopt;
        }

        const std::filesystem::path csvPath = docDir / (modelTag + "_" + signal.label + ".csv");
        std::ofstream csv(csvPath);
        if (!csv.is_open()) {
            std::cout << "[Error] Cannot create file: " << csvPath.string() << "\n";
            return std::nullopt;
        }

        csv << "Step,u,y\n";
        csv << std::setprecision(10);

        std::cout << "\n>>> " << modelTag << " / " << signal.label << " signal\n";
        std::cout << "+------+------------+--------------+\n";
        std::cout << "|" << std::setw(6) << "t"
                  << "|" << std::setw(12) << "u(t)"
                  << "|" << std::setw(14) << "y(t+1)" << "|\n";
        std::cout << "+------+------------+--------------+\n";

        double yMin = std::numeric_limits<double>::max();
        double yMax = std::numeric_limits<double>::lowest();

        for (std::size_t step = 0; step < trace.output.size(); ++step) {
            const double u = trace.input[step];
            const double y = trace.output[step];
            yMin = std::min(yMin, y);
            yMax = std::max(yMax, y);

            csv << step << "," << u << "," << y << "\n";
            std::cout << "|" << std::setw(6) << step
                      << "|" << std::setw(12) << std::fixed << std::setprecision(4) << u
                      << "|" << std::setw(14) << y << "|\n";
        }
        std::cout << "+------+------------+--------------+\n";
        std::cout << std::defaultfloat;

        const std::string displayPath = toDisplayPath(csvPath, projectRoot);
        std::cout << "Saved to " << displayPath << "\n";

        return RunSummary{ modelTag, signal.label, yMin, yMax, trace.output.back(), displayPath };
    }

    void printSummaryTable(const std::vector<RunSummary>& runs) {
        if (runs.empty()) {
            return;
        }

        std::cout << "\n=== Summary of simulation runs ===\n";
        std::cout << "+------------------+----------+------------+------------+------------+\n";
        std::cout << "| Model            | Signal   |      min y |      max y |    final y |\n";
        std::cout << "+------------------+----------+------------+------------+------------+\n";
        for (const auto& run : runs) {
            std::cout << "| " << std::left << std::setw(16) << run.modelTag << std::right
                      << " | " << std::left << std::setw(8) << run.signalLabel << std::right
                      << " | " << std::fixed << std::setprecision(5) << std::setw(10) << run.yMin
                      << " | " << std::setw(10) << run.yMax
                      << " | " << std::setw(10) << run.yFinal << " |\n";
        }
        std::cout << "+------------------+----------+------------+------------+------------+\n";
        std::cout << std::defaultfloat;
    }

} // namespace

int main() {
    std::cout << "=== Control models and stability analysis (Variant 7) ===\n";
    std::cout << "Student: Martysiuk M. R., group AS-68\n";
    std::cout << "Model 1.7: y(t+1) = a*y(t) + b1*u(t) + b2*u(t-1) + b3*u(t-2)\n";
    std::cout << "Model 2.9: y(t+1) = a*y(t) + b*sqrt(|u(t)|)*sign(u(t))\n";
    std::cout << "Model 3.1: dy/dt = -a*y (Euler, step dt, initial value y0)\n";
    std::cout << "(press Enter to accept a default value)\n\n";

    const int steps = readBoundedInt("Enter number of steps n (1-1000)", 1, 1000, 30);

    std::cout << "\nSelect model:\n"
              << "1. Linear model 1.7\n"
              << "2. Nonlinear model 2.9\n"
              << "3. Differential equation 3.1\n"
              << "4. All models\n";
    const int modelChoice = readBoundedInt("Enter choice (1-4)", 1, 4, 4);

    std::cout << "\nSelect input signal:\n"
              << "1. Step      u = A\n"
              << "2. Impulse   u(0) = A, u(t>0) = 0\n"
              << "3. Harmonic  u = A*sin(t)\n"
              << "4. All signals\n";
    const int signalChoice = readBoundedInt("Enter choice (1-4)", 1, 4, 4);

    const double amplitude = readReal("input amplitude A", 1.0);

    std::vector<ModelEntry> models = buildModels(modelChoice);

    std::vector<SignalChoice> signals;
    if (signalChoice == 4) {
        signals = allSignals();
    } else {
        signals.push_back(allSignals()[static_cast<std::size_t>(signalChoice - 1)]);
    }

    const std::filesystem::path projectRoot = findProjectRoot();
    const std::filesystem::path docDir = projectRoot / "doc";
    std::error_code ec;
    std::filesystem::create_directories(docDir, ec);
    if (ec) {
        std::cout << "[Error] Cannot create directory: " << docDir.string() << "\n";
        return 1;
    }

    std::vector<RunSummary> produced;
    int skipped = 0;

    for (auto& entry : models) {
        showStability(entry);

        if (!stability::converges(entry.report)) {
            stability::printAlarm(entry.report, std::cout);
            if (!askYes("  The process will not settle. Simulate anyway?")) {
                std::cout << "  " << entry.tag << " skipped by user.\n";
                ++skipped;
                continue;
            }
        }

        for (const auto& signal : signals) {
            if (auto run = runSimulation(*entry.model, entry.tag, signal, steps,
                                         amplitude, docDir, projectRoot)) {
                produced.push_back(*run);
            }
        }
    }

    printSummaryTable(produced);

    std::ofstream list(docDir / "last_run.txt");
    for (const auto& run : produced) {
        list << run.csvPath << "\n";
    }

    std::cout << "\nSimulation finished. Files written: " << produced.size();
    if (skipped > 0) {
        std::cout << "; models skipped: " << skipped;
    }
    std::cout << "\nResults are in: " << toDisplayPath(docDir, projectRoot) << "\n";
    return 0;
}
