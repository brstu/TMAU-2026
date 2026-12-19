#include "simulator.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <stdexcept>
#include <string>

namespace {

    void validateConfig(const SimulationConfig& config) {
        if (config.maxSteps < 1)
            throw SimulationException("Количество шагов должно быть положительным.");
        if (!std::isfinite(config.setpoint) || !std::isfinite(config.initialValue))
            throw SimulationException("Задание и начальное значение должны быть числами.");
        if (config.dt <= 0.0)
            throw SimulationException("Шаг dt должен быть положительным.");
        if (config.stopOnError && config.errorTolerance <= 0.0)
            throw SimulationException("Допуск ошибки должен быть > 0.");
        if (config.stopOnError && config.consecutiveSteps < 1)
            throw SimulationException("Число шагов подряд должно быть >= 1.");
    }

    struct StepOutcome {
        double control;
        double nextY;
        double nextOpen;
    };

    StepOutcome executeStep(
        const DynamicModel& model,
        PIDController& pid,
        const SimulationConfig& config,
        int tau,
        std::vector<double>& y,
        std::vector<double>& u,
        std::vector<double>& yOpen,
        std::vector<double>& uOpen,
        bool& openLoopStopped) {

        const double control =
            pid.calculate(config.setpoint, y[static_cast<std::size_t>(tau)], config.dt);
        u.push_back(control);

        const double nextY = model.calculateNext(tau, y, u);
        if (!std::isfinite(nextY)) {
            throw SimulationException(
                "Получено некорректное значение на шаге " +
                std::to_string(tau + 1));
        }
        y.push_back(nextY);

        double nextOpen = std::numeric_limits<double>::quiet_NaN();
        if (!openLoopStopped) {
            uOpen.push_back(config.setpoint);
            const double candidate = model.calculateNext(tau, yOpen, uOpen);
            if (std::isfinite(candidate)) {
                nextOpen = candidate;
                yOpen.push_back(candidate);
            }
            else {
                openLoopStopped = true;
            }
        }

        return { control, nextY, nextOpen };
    }

    bool updateConvergence(double error, const SimulationConfig& config,
        int& counter) {
        if (std::abs(error) <= config.errorTolerance) {
            ++counter;
            return counter >= config.consecutiveSteps;
        }
        counter = 0;
        return false;
    }

} // namespace

SimulationResult Simulator::run(const DynamicModel& model,
    PIDController pid,
    const SimulationConfig& config) const {

    validateConfig(config);
    pid.reset();

    SimulationResult result;
    result.kp = pid.getKp();
    result.ki = pid.getKi();
    result.kd = pid.getKd();
    result.dt = config.dt;

    const auto reserveSize = static_cast<std::size_t>(config.maxSteps) + 1;
    result.points.reserve(reserveSize);

    std::vector<double> y;
    std::vector<double> u;
    std::vector<double> yOpen;
    std::vector<double> uOpen;
    y.reserve(reserveSize);
    u.reserve(reserveSize);
    yOpen.reserve(reserveSize);
    uOpen.reserve(reserveSize);

    y.push_back(config.initialValue);
    yOpen.push_back(config.initialValue);

    result.points.push_back({
        0, config.setpoint, config.setpoint - y[0], 0.0, y[0], yOpen[0]
        });

    int convergenceCounter = 0;
    bool openLoopStopped = false;

    for (int tau = 0; tau < config.maxSteps; ++tau) {
        const StepOutcome step = executeStep(
            model, pid, config, tau, y, u, yOpen, uOpen, openLoopStopped);

        const double error = config.setpoint - step.nextY;
        result.points.push_back({
            tau + 1, config.setpoint, error,
            step.control, step.nextY, step.nextOpen
            });

        if (config.stopOnError &&
            updateConvergence(error, config, convergenceCounter)) {
            break;
        }
    }

    return result;
}

void Simulator::printTable(const SimulationResult& result) const {
    std::cout << "\nРезультаты моделирования\n";
    std::cout << "+------+----------+----------+----------+----------+----------+\n";
    std::cout << "| tau  | w        | e        | u        | y        | y_open   |\n";
    std::cout << "+------+----------+----------+----------+----------+----------+\n";
    std::cout << std::fixed << std::setprecision(5);

    for (const auto& p : result.points) {
        std::cout << "| " << std::setw(4) << p.tau << " | "
            << std::setw(8) << p.setpoint << " | "
            << std::setw(8) << p.error << " | "
            << std::setw(8) << p.control << " | "
            << std::setw(8) << p.output << " | "
            << std::setw(8) << p.openLoop << " |\n";
    }
    std::cout << "+------+----------+----------+----------+----------+----------+\n";
}

void Simulator::saveCsv(const std::filesystem::path& path,
    const DynamicModel& model,
    const SimulationResult& result) const {
    if (!path.parent_path().empty())
        std::filesystem::create_directories(path.parent_path());

    std::ofstream file(path);
    if (!file)
        throw SimulationException("Не удалось создать CSV-файл.");

    file.imbue(std::locale::classic());
    file << "tau,setpoint,error,control,output,open_loop,kp,ki,kd,dt,model_code,model_name\n";
    file << std::setprecision(12);

    for (const auto& p : result.points) {
        file << p.tau << ','
            << p.setpoint << ','
            << p.error << ','
            << p.control << ','
            << p.output << ','
            << p.openLoop << ','
            << result.kp << ','
            << result.ki << ','
            << result.kd << ','
            << result.dt << ','
            << "\"" << model.number() << "\","
            << "\"" << model.name() << "\"\n";
    }
}