#include "simulator.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <stdexcept>
#include <string>

SimulationResult Simulator::run(const DynamicModel& model,
    PIDController pid,
    const SimulationConfig& config) const {
    if (config.maxSteps < 1)
        throw std::invalid_argument("Количество шагов должно быть положительным.");
    if (!std::isfinite(config.setpoint) || !std::isfinite(config.initialValue))
        throw std::invalid_argument("Задание и начальное значение должны быть числами.");
    if (config.dt <= 0.0)
        throw std::invalid_argument("Шаг dt должен быть положительным.");
    if (config.stopOnError && config.errorTolerance <= 0.0)
        throw std::invalid_argument("Допуск ошибки должен быть > 0.");
    if (config.stopOnError && config.consecutiveSteps < 1)
        throw std::invalid_argument("Число шагов подряд должно быть >= 1.");

    pid.reset();

    SimulationResult result;
    result.kp = pid.getKp();
    result.ki = pid.getKi();
    result.kd = pid.getKd();
    result.dt = config.dt;
    result.points.reserve(static_cast<std::size_t>(config.maxSteps) + 1);

    std::vector<double> y, u, yOpen, uOpen;
    y.reserve(static_cast<std::size_t>(config.maxSteps) + 1);
    u.reserve(static_cast<std::size_t>(config.maxSteps) + 1);
    yOpen.reserve(static_cast<std::size_t>(config.maxSteps) + 1);
    uOpen.reserve(static_cast<std::size_t>(config.maxSteps) + 1);

    y.push_back(config.initialValue);
    yOpen.push_back(config.initialValue);

    result.points.push_back({
        0, config.setpoint, config.setpoint - y[0], 0.0, y[0], yOpen[0]
        });

    int convergenceCounter = 0;
    bool openLoopStopped = false;

    for (int tau = 0; tau < config.maxSteps; ++tau) {
        const double control = pid.calculate(
            config.setpoint, y[static_cast<std::size_t>(tau)], config.dt);
        u.push_back(control);

        const double nextY = model.calculateNext(tau, y, u);
        if (!std::isfinite(nextY))
            throw std::runtime_error(
                "Получено некорректное значение на шаге " + std::to_string(tau + 1));

        y.push_back(nextY);
        const double nextError = config.setpoint - nextY;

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

        result.points.push_back({
            tau + 1, config.setpoint, nextError, control, nextY, nextOpen
            });

        if (config.stopOnError) {
            if (std::abs(nextError) <= config.errorTolerance) {
                if (++convergenceCounter >= config.consecutiveSteps) break;
            }
            else {
                convergenceCounter = 0;
            }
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
        throw std::runtime_error("Не удалось создать CSV-файл.");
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