/**
 * @file main.cpp
 * @brief Практическая работа №3, вариант 7: САУ с ПИД-регулятором.
 *
 * Запуск без аргументов — интерактивный режим (выбор объекта, регулятора,
 * уставки и режима симуляции). Запуск с ключом `--report` — расчёт всех
 * наборов данных для отчёта в каталог doc/data.
 */
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "ClosedLoop.h"
#include "PIDController.h"
#include "Plant.h"
#include "ResultWriter.h"
#include "ZieglerNichols.h"

namespace {

    /// Каталог для CSV-файлов (программа запускается из task_03)
    const std::string kDataDir = "doc/data/";

    /// Пределы исполнительного устройства (мощность нагревателя), по умолчанию
    constexpr double kUMin = 0.0;
    constexpr double kUMax = 100.0;

    /// Коэффициенты, полученные последовательным подбором (см. doc/readme.md)
    PidGains tunedGains(PlantKind kind) {
        switch (kind) {
        case PlantKind::Linear17:    return { 0.5, 0.2, 0.2 };
        case PlantKind::Nonlinear29: return { 4.0, 1.5, 0.6 };
        default:                     return { 2.5, 3.0, 0.02 }; // 3.1 (с нагревателем)
        }
    }

    /// Модель 3.1 (обе версии) интегрируется с шагом dt
    bool isEuler(PlantKind kind) {
        return kind == PlantKind::Decay31 || kind == PlantKind::Driven31;
    }

    /// Число шагов по умолчанию: 60 тактов для 1.7 и 2.9, 15 с для 3.1
    int defaultSteps(PlantKind kind) {
        return isEuler(kind) ? 150 : 60;
    }

    // ------------------------------------------------------------------ ввод

    /// Читает число; при пустой или ошибочной строке остаётся значение по умолчанию
    double readParam(const char* title, double preset) {
        std::printf("  %s [%g]: ", title, preset);
        std::fflush(stdout);
        std::string text;
        if (!std::getline(std::cin, text)) {
            std::printf("\n");
            return preset;
        }
        const char* begin = text.c_str();
        char* end = nullptr;
        const double parsed = std::strtod(begin, &end);
        return (end != begin) ? parsed : preset;
    }

    int readOption(const char* title, int count, int preset = 1) {
        const auto picked = static_cast<int>(readParam(title, preset));
        return (picked >= 1 && picked <= count) ? picked : preset;
    }

    PlantParams readPlantParams(PlantKind kind) {
        PlantParams p;
        std::printf("Coefficients of %s (Enter keeps the default):\n", plantName(kind).c_str());
        if (kind == PlantKind::Linear17) {
            p.a17 = readParam("a", p.a17);
            p.b1 = readParam("b1", p.b1);
            p.b2 = readParam("b2", p.b2);
            p.b3 = readParam("b3", p.b3);
        } else if (kind == PlantKind::Nonlinear29) {
            p.a29 = readParam("a", p.a29);
            p.b29 = readParam("b", p.b29);
        } else if (kind == PlantKind::Decay31) {
            p.a31 = readParam("a", p.a31);
            p.dt31 = readParam("dt", p.dt31);
            p.y0Decay = readParam("y0 (initial temperature)", p.y0Decay);
        } else {
            p.a31 = readParam("a", p.a31);
            p.b31 = readParam("b (heater gain)", p.b31);
            p.dt31 = readParam("dt", p.dt31);
            p.y0Driven = readParam("y0 (initial temperature)", p.y0Driven);
        }
        return p;
    }

    PidGains readGains(PlantKind kind, const PlantParams& params, double setpoint) {
        const double dt = plantTimeStep(kind, params);
        std::printf("Controller:\n"
                    "  1) tuned PID (sequential tuning, see report)\n"
                    "  2) enter Kp, Ki, Kd\n"
                    "  3) enter classic K, T, T_D\n"
                    "  4) Ziegler-Nichols (ultimate gain method)\n");
        const int choice = readOption("choice", 4);
        const PidGains tuned = tunedGains(kind);
        if (choice == 2) {
            return { readParam("Kp", tuned.kp), readParam("Ki", tuned.ki), readParam("Kd", tuned.kd) };
        }
        if (choice == 3) {
            const double k = readParam("K", 1.0);
            const double t = readParam("T (0 = no integral)", 1.0);
            const double td = readParam("T_D", 0.0);
            return PIDController::fromClassic(k, t, td, dt).gains();
        }
        if (choice == 4) {
            auto factory = [kind, params] { return makePlant(kind, params); };
            const UltimateParams u = findUltimateGain(factory, setpoint, dt);
            if (!u.found) {
                std::printf("  [WARNING] no sustained oscillations found, tuned gains are used\n");
                return tuned;
            }
            std::printf("  Ku = %.4f, Tu = %.4f\n", u.ku, u.tu);
            const int type = readOption("type: 1) P  2) PI  3) PID", 3, 3);
            return zieglerNicholsGains(u, static_cast<ZnType>(type - 1));
        }
        return tuned;
    }

    SimConfig readConfig(PlantKind kind) {
        SimConfig c;
        std::printf("Simulation mode:\n"
                    "  1) A - fixed number of steps n\n"
                    "  2) B - until |e| <= epsilon\n");
        if (readOption("mode", 2) == 1) {
            c.mode = SimMode::FixedSteps;
            c.steps = static_cast<int>(readParam("n", defaultSteps(kind)));
        } else {
            c.mode = SimMode::UntilSettled;
            c.epsilon = readParam("epsilon", c.epsilon);
            c.holdSteps = static_cast<int>(readParam("hold steps (1 = stop at first hit)", c.holdSteps));
            c.maxSteps = static_cast<int>(readParam("max steps", c.maxSteps));
        }
        return c;
    }

    void interactiveRun() {
        std::printf("Plant (models of practical work 1, variant 7):\n"
                    "  1) Linear 1.7     y(t+1) = a*y(t) + b1*u(t) + b2*u(t-1) + b3*u(t-2)\n"
                    "  2) Nonlinear 2.9  y(t+1) = a*y(t) + b*sqrt(|u|)*sign(u)\n"
                    "  3) DiffEq 3.1     dy/dt = -a*y (Euler; u does NOT enter the equation)\n"
                    "  4) DiffEq 3.1 + heater  dy/dt = -a*y + b*u (Euler)\n");
        PlantKind kind = PlantKind::Linear17;
        plantFromMenu(readOption("plant", kPlantCount), kind);
        const PlantParams params = readPlantParams(kind);
        auto plant = makePlant(kind, params);

        std::string report;
        const bool stable = plant->isStable(report);
        std::printf("Stability of the plant: %s\n  %s\n", stable ? "stable" : "UNSTABLE", report.c_str());
        if (kind == PlantKind::Decay31) {
            std::printf("  [WARNING] model 3.1 has no input: the controller cannot change y\n");
        }

        const double setpoint = readParam("setpoint w (temperature)", 20.0);
        const PidGains g = readGains(kind, params, setpoint);
        const double uMin = readParam("actuator u_min", kUMin);
        const double uMax = readParam("actuator u_max", kUMax);
        const SimConfig config = readConfig(kind);

        PIDController pid(g, plantTimeStep(kind, params), uMin, uMax);
        std::printf("\nPID: Kp = %g, Ki = %g, Kd = %g, dt = %g, q0 = %g, q1 = %g, q2 = %g\n",
                    g.kp, g.ki, g.kd, pid.dt(), pid.q0(), pid.q1(), pid.q2());
        const SimResult r = simulateClosedLoop(*plant, pid, setpoint, config);

        std::cout << "== " << plantName(kind) << ", w = " << setpoint << " ==\n";
        printTable(std::cout, r.samples, 60);
        if (config.mode == SimMode::UntilSettled) {
            if (r.settled) {
                std::printf("Mode B: |e| <= %g reached at step %d (t = %g)\n",
                            config.epsilon, r.settledAt, r.samples.back().t);
            } else {
                std::printf("Mode B: |e| <= %g NOT reached in %zu steps\n",
                            config.epsilon, r.samples.size());
            }
        }
        printMetrics(std::cout, computeMetrics(r.samples));

        const std::string path = kDataDir + "interactive.csv";
        if (writeCsvFile(path, r.samples)) {
            std::printf("Table saved to %s\n", path.c_str());
        } else {
            std::printf("[ERROR] cannot write %s\n", path.c_str());
        }
    }

    // ------------------------------------------------------------- отчёт

    std::string tag(double value) {
        std::ostringstream out;
        out << value;
        return out.str();
    }

    /// Куда пишутся результаты прогона: журнал в консоль и индекс для plot.py
    struct ReportSink {
        std::ostream& log;
        std::ostream& index;
    };

    /// Симуляция в режиме А с записью CSV и строкой показателей
    SimResult runAndSave(PlantKind kind, const PlantParams& params, const PidGains& g,
                         double setpoint, int steps, const std::string& file,
                         const ReportSink& sink) {
        std::ostream& log = sink.log;
        std::ostream& index = sink.index;
        auto plant = makePlant(kind, params);
        PIDController pid(g, plantTimeStep(kind, params), kUMin, kUMax);
        SimConfig config;
        config.steps = steps;
        const SimResult r = simulateClosedLoop(*plant, pid, setpoint, config);
        writeCsvFile(kDataDir + file, r.samples);
        index << file << ',' << plantName(kind) << ',' << g.kp << ',' << g.ki << ','
              << g.kd << ',' << setpoint << '\n';
        log << "  " << file << ": Kp=" << g.kp << " Ki=" << g.ki << " Kd=" << g.kd
            << ", w=" << setpoint << " | ";
        printMetrics(log, computeMetrics(r.samples));
        return r;
    }

    /// Шаги последовательного подбора для каждой модели
    std::vector<PidGains> tuningSteps(PlantKind kind) {
        switch (kind) {
        case PlantKind::Linear17:
            return { { 2, 0, 0 }, { 0.5, 0, 0 }, { 0.5, 0.3, 0 }, { 0.5, 0.2, 0 },
                     { 0.5, 0.2, 0.1 }, { 0.5, 0.2, 0.2 } };
        case PlantKind::Nonlinear29:
            return { { 9.29, 0, 0 }, { 4, 0, 0 }, { 4, 2.5, 0 }, { 4, 1.5, 0 },
                     { 4, 1.5, 1 }, { 4, 1.5, 0.6 } };
        default:
            return { { 9.5, 0, 0 }, { 2, 0, 0 }, { 2, 3, 0 }, { 2.5, 3, 0 },
                     { 2.5, 3, 0.05 }, { 2.5, 3, 0.02 } };
        }
    }

    /// Model 3.1 без входа: регулятор работает, но выход от него не зависит
    void reportUncontrollable(const PlantParams& params, std::ostream& index) {
        const ReportSink sink{ std::cout, index };
        constexpr PlantKind kind = PlantKind::Decay31;
        const std::string name = plantName(kind);
        const double dt = plantTimeStep(kind, params);
        const int n = defaultSteps(kind);
        std::cout << "\n=============== " << name << " (no input) ===============\n";
        std::string details;
        makePlant(kind, params)->isStable(details);
        std::cout << "Plant: " << details << ", y0 = " << params.y0Decay << '\n';

        auto factory = [params] { return makePlant(kind, params); };
        const UltimateParams u = findUltimateGain(factory, 20.0, dt);
        std::cout << "Ziegler-Nichols: " << (u.found ? "found" : "no sustained oscillations up to Kp = 1000")
                  << '\n';

        // тот же ПИД, что для модели 3.1 с нагревателем
        const PidGains g = tunedGains(PlantKind::Driven31);
        std::cout << "PID of the driven model applied to model 3.1 (w = 20):\n";
        const SimResult pidRun = runAndSave(kind, params, g, 20.0, n, name + "_PID.csv", sink);
        runAndSave(kind, params, { 0, 0, 0 }, 20.0, n, name + "_off.csv", sink);
        double maxDiff = 0.0;
        auto open = makePlant(kind, params);
        const auto freeRun = simulateOpenLoop(*open, 0.0, n, dt);
        for (size_t i = 0; i < freeRun.size(); ++i) {
            maxDiff = std::max(maxDiff, std::fabs(freeRun[i].y - pidRun.samples[i].y));
        }
        writeCsvFile(kDataDir + name + "_open.csv", freeRun);
        std::cout << "  max |y(PID) - y(no controller)| = " << maxDiff
                  << ", u at the end = " << pidRun.samples.back().u << " (actuator limit)\n";

        auto plant = makePlant(kind, params);
        PIDController pid(g, dt, kUMin, kUMax);
        SimConfig config;
        config.mode = SimMode::UntilSettled;
        config.epsilon = 0.01;
        config.maxSteps = 1000;
        const SimResult r = simulateClosedLoop(*plant, pid, 20.0, config);
        std::cout << "Mode B (w = 20, eps = 0.01, max 1000 steps): "
                  << (r.settled ? "settled" : "NOT settled") << ", |e| at the end = "
                  << std::fabs(r.samples.back().e) << '\n';
    }

    void generateReport() {
        const PlantParams params;
        constexpr std::array setpoints{ 10.0, 20.0, 30.0 };
        std::filesystem::create_directories(kDataDir);
        // индекс прогонов: по нему plot.py подписывает кривые
        std::ofstream index(kDataDir + "index.csv");
        index << "file,plant,kp,ki,kd,w\n";
        const ReportSink sink{ std::cout, index };
        for (int item = 1; item <= kPlantCount; ++item) {
            PlantKind kind = PlantKind::Linear17;
            plantFromMenu(item, kind);
            if (kind == PlantKind::Decay31) {
                reportUncontrollable(params, index);
                continue;
            }
            const std::string name = plantName(kind);
            const double dt = plantTimeStep(kind, params);
            const int n = defaultSteps(kind);
            const PidGains tuned = tunedGains(kind);
            std::cout << "\n=============== " << name << " ===============\n";

            // 1. Метод Зиглера-Никольса
            auto factory = [kind, params] { return makePlant(kind, params); };
            const UltimateParams u = findUltimateGain(factory, 20.0, dt);
            std::cout << "Ziegler-Nichols: Ku = " << u.ku << ", Tu = " << u.tu << '\n';
            constexpr std::array znNames{ "P", "PI", "PID" };
            for (size_t t = 0; t < znNames.size(); ++t) {
                const PidGains g = zieglerNicholsGains(u, static_cast<ZnType>(t));
                runAndSave(kind, params, g, 20.0, n, name + "_zn_" + znNames[t] + ".csv", sink);
            }

            // 2. Последовательный подбор
            std::cout << "Sequential tuning (w = 20):\n";
            int step = 1;
            for (const auto& g : tuningSteps(kind)) {
                runAndSave(kind, params, g, 20.0, n, name + "_tune" + std::to_string(step++) + ".csv", sink);
            }

            // 3. П, ПИ и ПИД с подобранными коэффициентами + объект без регулятора
            std::cout << "P / PI / PID with tuned gains (w = 20):\n";
            runAndSave(kind, params, { tuned.kp, 0, 0 }, 20.0, n, name + "_P.csv", sink);
            runAndSave(kind, params, { tuned.kp, tuned.ki, 0 }, 20.0, n, name + "_PI.csv", sink);
            const SimResult pidRun = runAndSave(kind, params, tuned, 20.0, n, name + "_PID.csv", sink);
            auto openPlant = makePlant(kind, params);
            const double uSteady = pidRun.samples.back().u;
            writeCsvFile(kDataDir + name + "_open.csv", simulateOpenLoop(*openPlant, uSteady, n, dt));
            std::cout << "  " << name << "_open.csv: plant without controller, u = " << uSteady << '\n';

            // 4. Разные уставки температуры
            std::cout << "Tuned PID for different setpoints:\n";
            for (double w : setpoints) {
                runAndSave(kind, params, tuned, w, n, name + "_w" + tag(w) + ".csv", sink);
            }

            // 5. Режим Б
            auto plant = makePlant(kind, params);
            PIDController pid(tuned, dt, kUMin, kUMax);
            SimConfig config;
            config.mode = SimMode::UntilSettled;
            config.epsilon = 0.01;
            config.holdSteps = 5;
            const SimResult r = simulateClosedLoop(*plant, pid, 20.0, config);
            writeCsvFile(kDataDir + name + "_modeB.csv", r.samples);
            std::cout << "Mode B (w = 20, eps = 0.01, hold = 5): "
                      << (r.settled ? "settled at step " + std::to_string(r.settledAt)
                                    : std::string("not settled"))
                      << ", t = " << r.samples.back().t << '\n';
            printTable(std::cout, r.samples, 12);
        }
    }

    void printHelp() {
        std::printf("Usage: as06714_task_03 [--report | --help]\n"
                    "  (no arguments)  interactive simulation\n"
                    "  --report        compute all data sets for the report into doc/data\n");
    }

} // namespace

int main(int argc, char* argv[]) {
    if (argc > 1 && std::string_view(argv[1]) == "--report") {
        generateReport();
        return 0;
    }
    if (argc > 1) {
        printHelp();
        return 0;
    }

    std::printf("=== Practical work 3: PID control, variant 7 (as06714) ===\n");
    int again = 1;
    while (again == 1) {
        interactiveRun();
        std::printf("\n");
        again = readOption("1) new simulation (switch plant)  2) exit", 2, 2);
    }
    return 0;
}
