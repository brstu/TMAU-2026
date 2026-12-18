/**
 * @file main.cpp
 * @brief Точка входа: диалоговый режим и режим командной строки.
 */
#include <iostream>
#include <cmath>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <string>
#include <vector>

#include "CliOptions.h"
#include "Plot.h"
#include "PlantFactory.h"
#include "Simulation.h"

namespace {

class InputClosed final : public std::runtime_error {
public:
    InputClosed() : std::runtime_error("input closed") {}
};

int readBoundedInt(const std::string& question, int low, int high) {
    int number;
    for (;;) {
        std::cout << question;
        if (std::cin >> number && number >= low && number <= high) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return number;
        }
        if (std::cin.eof()) throw InputClosed();
        std::cout << "[Error] Enter an integer between " << low << " and " << high << ".\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

double readReal(const std::string& question) {
    double number;
    for (;;) {
        std::cout << question;
        if (std::cin >> number && std::isfinite(number)) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return number;
        }
        if (std::cin.eof()) throw InputClosed();
        std::cout << "[Error] Enter a valid number.\n";
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

/// Число с запасным значением: пустая строка (просто Enter) берёт @p fallback.
double readRealOrDefault(const std::string& name, double fallback) {
    for (;;) {
        std::cout << "Enter " << name << " [Enter = " << fallback << "]: ";
        std::string line;
        if (!std::getline(std::cin, line)) throw InputClosed();
        if (const auto first = line.find_first_not_of(" \t\r"); first == std::string::npos) return fallback;
        try {
            std::size_t used = 0;
            const double value = std::stod(line, &used);
            if (std::isfinite(value) && line.find_first_not_of(" \t\r", used) == std::string::npos) return value;
        } catch (const std::invalid_argument&) {
            // Prompt again when the text does not represent a number.
        } catch (const std::out_of_range&) {
            // Prompt again when the value cannot be represented.
        }
        std::cout << "[Error] Enter a valid number or press Enter.\n";
    }
}

/// Диалог в стиле ЛР №1: те же настройки, что и в ключах командной строки.
CliOptions interactiveDialog() {
    CliOptions o;
    std::cout << "=== PID control of Variant 19 plants ===\n\n"
              << "Select plant:\n1. Linear 1.9\n2. Nonlinear 2.3\n3. Differential equation 3.7\n";
    o.plant = static_cast<PlantType>(readBoundedInt("Enter choice (1-3): ", 1, 3));

    std::cout << "\nSelect simulation mode:\n"
              << "1. Mode A - fixed number of steps n\n"
              << "2. Mode B - until |e| <= epsilon\n";
    const int mode = readBoundedInt("Enter choice (1-2): ", 1, 2);
    o.sim.mode = (mode == 1) ? SimMode::FixedSteps : SimMode::UntilSettled;

    o.sim.setpoint = readReal("\nEnter setpoint (target temperature): ");

    const PidParams rec = defaultPid(o.plant);
    std::cout << "Recommended PID for this plant: Kp=" << rec.kp << " Ki=" << rec.ki
              << " Kd=" << rec.kd << "\n";
    o.pid = rec;
    o.pid.kp = readRealOrDefault("Kp", rec.kp);
    o.pid.ki = readRealOrDefault("Ki", rec.ki);
    o.pid.kd = readRealOrDefault("Kd", rec.kd);

    if (o.sim.mode == SimMode::FixedSteps) {
        o.sim.steps = readBoundedInt("Enter number of steps n [1-10000]: ", 1, 10000);
    } else {
        o.sim.epsilon = readReal("Enter epsilon (allowed |e|): ");
        if (o.sim.epsilon < 0.0) o.sim.epsilon = -o.sim.epsilon;
    }

    std::cout << "Save table to CSV file (type '-' to skip): ";
    std::string path;
    std::cin >> path;
    if (path != "-") o.csvPath = path;
    return o;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        CliOptions opts;
        if (argc <= 1) {
            opts = interactiveDialog();
        } else {
            std::string error;
            if (const std::vector<std::string> args(argv + 1, argv + argc);
                !parseArguments(args, opts, error)) {
                std::cerr << "[Error] " << error << "\n\n" << usageText();
                return 2;
            }
            if (opts.help) {
                std::cout << usageText();
                return 0;
            }
        }

        std::unique_ptr<Model> plant = makePlant(opts.plant);
        PidController pid(opts.pid);

        std::cout << "\n>>> Plant: " << plant->name()
                  << " | mode " << (opts.sim.mode == SimMode::FixedSteps ? "A" : "B")
                  << " | setpoint " << opts.sim.setpoint
                  << " | Kp=" << opts.pid.kp << " Ki=" << opts.pid.ki << " Kd=" << opts.pid.kd
                  << " | dt=" << plant->timeStep() << "\n\n";

        const SimResult result = runSimulation(*plant, pid, opts.sim);

        if (!opts.quiet) printTable(std::cout, result);
        std::cout << '\n';
        printSummary(std::cout, result);

        if (!result.finished) {
            const PidParams rec = defaultPid(opts.plant);
            std::cout.unsetf(std::ios::floatfield);
            std::cout << "\n[Warning] The output did not settle within " << result.rows.size()
                      << " steps: the controller is unstable or too weak with these coefficients.\n"
                      << "          Recommended for this plant: Kp=" << rec.kp << " Ki=" << rec.ki
                      << " Kd=" << rec.kd << "\n";
        }

        if (!opts.csvPath.empty()) {
            if (writeCsv(opts.csvPath, result)) {
                std::cout << "CSV saved successfully.\n";
            } else {
                std::cerr << "[Error] Cannot write CSV. Use a relative .csv path inside the working directory.\n";
                return 1;
            }
        }

        if (opts.plot) {
            std::ostringstream title;
            title << plant->name() << ", w=" << opts.sim.setpoint
                  << ", Kp=" << opts.pid.kp << " Ki=" << opts.pid.ki << " Kd=" << opts.pid.kd;
            showPlot(result, title.str(), opts.plant == PlantType::DiffEquation);
        }
        return 0;
    } catch (const InputClosed&) {
        std::cerr << "[Error] Input closed.\n";
        return 1;
    } catch (const std::invalid_argument&) {
        std::cerr << "[Error] Invalid simulation settings.\n";
        return 1;
    } catch (const std::exception&) {
        std::cerr << "[Error] Simulation could not be completed.\n";
        return 1;
    }
}
