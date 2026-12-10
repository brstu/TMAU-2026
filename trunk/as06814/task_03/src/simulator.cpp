/**
 * @file simulator.cpp
 * @brief Реализация симуляции замкнутой САУ (Режимы А и Б) и экспорта результатов в CSV.
 */

#include "simulator.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <string_view>

namespace {

/**
 * @brief Проверяет, что путь пригоден для записи CSV-файла.
 * @param filePath Путь, введённый пользователем.
 * @return true, если путь не пуст, не содержит перехода по каталогам
 *         и управляющих символов.
 */
bool isSafeCsvPath(std::string_view filePath) {
    if (filePath.empty() || filePath.find("..") != std::string::npos) {
        return false;
    }
    return std::none_of(filePath.begin(), filePath.end(), [](char symbol) {
        const auto code = static_cast<unsigned char>(symbol);
        return code < 0x20U || code == 0x7FU;
    });
}

/**
 * @brief Обновляет счётчик тактов удержания ошибки в заданном коридоре.
 * @param error Текущая ошибка регулирования.
 * @param config Конфигурация симуляции.
 * @param counter Счётчик подряд идущих тактов в коридоре.
 * @return true, если установившийся режим достигнут на текущем такте.
 */
bool updateSteadyStateCounter(double error, const SimulationConfig& config, int& counter) {
    if (config.mode != SimulationMode::SteadyTolerance) {
        return false;
    }
    if (std::abs(error) > config.tolerance) {
        counter = 0;
        return false;
    }
    ++counter;
    return counter >= std::max(1, config.steadyHoldSteps);
}

} // namespace

Simulator::Simulator(IPlant& plant, PidRegulator& regulator)
    : plant_(plant), regulator_(regulator) {}

std::vector<LoopRecord> Simulator::run(const SimulationConfig& config) {
    // Инициализация начальных состояний
    plant_.reset(config.initialOutput);
    regulator_.reset();
    steadyStateReached_ = false;

    const int maxSteps = std::max(0, config.maxSteps);

    std::vector<LoopRecord> records;
    records.reserve(static_cast<std::size_t>(maxSteps) + 1);

    int consecutiveInBand = 0;

    for (int step = 0; step <= maxSteps; ++step) {
        const double y = plant_.getOutput();
        const double e = config.setpoint - y;
        const double u = regulator_.compute(config.setpoint, y);

        records.push_back({step, step * config.dt, config.setpoint, y, e, u});

        // Проверка достижения установившегося режима (Режим Б)
        if (updateSteadyStateCounter(e, config, consecutiveInBand)) {
            steadyStateReached_ = true;
            break;
        }

        if (step < maxSteps) {
            plant_.step(u, config.dt);
        }
    }

    return records;
}

bool Simulator::exportToCsv(const std::string& filePath,
                            const std::vector<LoopRecord>& records) const {
    if (!isSafeCsvPath(filePath)) {
        return false;
    }

    // Открытие файла для записи
    std::ofstream out(filePath); // NOSONAR: путь проверен в isSafeCsvPath()
    if (!out.is_open()) {
        return false;
    }

    out << "step,time,setpoint,output,error,control\n";
    out << std::fixed << std::setprecision(6);

    for (const auto& rec : records) {
        out << rec.step << ","
            << rec.time << ","
            << rec.setpoint << ","
            << rec.output << ","
            << rec.error << ","
            << rec.control << "\n";
    }

    return static_cast<bool>(out);
}
