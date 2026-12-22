#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

#include "CommandLine.h"
#include "ConsoleTable.h"
#include "CsvExporter.h"
#include "DemoRunner.h"
#include "PlantFactory.h"
#include "Simulation.h"

namespace {

void waitForEnter() {
    std::cout << "\nНажмите Enter, чтобы завершить...";
    std::cout.flush();
    std::string line;
    std::getline(std::cin, line);
}

void printRunHeader(const tmau::control::IPlant& plant,
                    const tmau::control::SimulationConfig& config) {
    using namespace tmau::control;
    std::cout << "=== Лабораторная работа №3: ПИД-управление ===\n";
    std::cout << "Объект:      " << plantDisplayName(plant.kind()) << "\n";
    std::cout << "Уравнение:   " << plant.description() << "\n";
    std::cout << "Режим:       " << toString(config.mode);
    if (config.mode == SimulationMode::FixedSteps) {
        std::cout << " (n = " << config.steps << " шагов)";
    } else {
        std::cout << " (|e| <= " << config.epsilon << ", подтверждение "
                  << config.settleHold << " шагов, максимум "
                  << config.maxSteps << ")";
    }
    std::cout << "\n";
    std::cout << "Задание w:   " << config.setpoint << "\n";
    std::cout << "Регулятор:   Kp = " << config.controller.gains.kp
              << ", Ki = " << config.controller.gains.ki
              << ", Kd = " << config.controller.gains.kd
              << ", T0 = " << config.controller.sampleTime << " с\n";
    std::cout << "Ограничение: u in [" << config.controller.limits.min
              << "; " << config.controller.limits.max << "]\n\n";
}

int runDemo(const tmau::control::CliOptions& options) {
    using namespace tmau::control;
    DemoRunner runner(options.demoDirectory);
    std::ostringstream sink;
    std::ostream& log = options.quiet ? static_cast<std::ostream&>(sink)
                                      : std::cout;
    const auto records = runner.run(log);
    if (!options.quiet) {
        std::cout << "\nГотово: " << records.size()
                  << " сценариев записано в " << options.demoDirectory << "\n";
    }
    return 0;
}

void printResult(const tmau::control::CliOptions& options,
                 const tmau::control::SimulationResult& result) {
    using namespace tmau::control;
    if (options.quiet) {
        return;
    }
    if (options.printTable) {
        printSimulationTable(std::cout, result);
    }
    printMetrics(std::cout, result.metrics);
    if (options.simulation.mode == SimulationMode::UntilSettled) {
        std::cout << "Причина остановки: " << result.terminationReason
                  << " (шагов: " << result.samples.size() << ")\n";
    }
}

int runSimulation(const tmau::control::CliOptions& options, bool pauseAtExit) {
    using namespace tmau::control;
    auto plant = createPlant(options.simulation.plant,
                             options.simulation.controller.sampleTime);
    if (!options.quiet) {
        printRunHeader(*plant, options.simulation);
    }

    ClosedLoopSimulator simulator(std::move(plant), options.simulation);
    const SimulationResult result = simulator.run();

    printResult(options, result);

    if (!options.csvPath.empty()) {
        writeSimulationCsv(options.csvPath, result);
        if (!options.quiet) {
            std::cout << "CSV сохранён: " << options.csvPath.string() << "\n";
        }
    }
    if (pauseAtExit) {
        waitForEnter();
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    using namespace tmau::control;

    bool pauseAtExit = (argc == 1);
    if (argc == 1) {
        std::cout << "=== Лабораторная работа №3: ручной режим ===\n"
                     "Введите параметры симуляции. Enter — оставить значение по умолчанию.\n"
                     "Справка: as06805_task_03 --help\n\n";
        printPlantList(std::cout);
        std::cout << "\n";
    }

    try {
        CliOptions options = parseCommandLine(argc, argv);
        if (argc == 1) {
            options.interactive = true;
        }
        pauseAtExit = options.interactive && !options.quiet;

        if (options.showHelp) {
            printHelp(std::cout);
            return 0;
        }
        if (options.listPlants) {
            printPlantList(std::cout);
            return 0;
        }
        if (options.demo) {
            return runDemo(options);
        }
        if (options.interactive) {
            options.simulation = promptSimulation(std::cin, std::cout);
        }
        return runSimulation(options, pauseAtExit);
    } catch (const CliError& error) {
        std::cerr << "Ошибка аргументов: " << error.what() << "\n"
                  << "Используйте --help для справки.\n";
        if (pauseAtExit) {
            waitForEnter();
        }
        return 2;
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << "\n";
        if (pauseAtExit) {
            waitForEnter();
        }
        return 1;
    }
}
