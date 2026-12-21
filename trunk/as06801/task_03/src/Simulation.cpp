/**
 * @file Simulation.cpp
 * @brief Реализация симуляции замкнутой системы, вывода таблицы и CSV.
 */

#include "Simulation.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string_view>

namespace tmau::as06801 {

namespace {

constexpr std::size_t kMaxStepsLimit = 1000000;

/// @brief Проверяет корректность конфигурации симуляции.
void validateConfig(const SimulationConfig& config) {
    if (!std::isfinite(config.dt) || config.dt <= 0.0) {
        throw std::invalid_argument("Шаг dt должен быть положительным конечным числом");
    }
    if (!std::isfinite(config.setpoint) || !std::isfinite(config.initialOutput)) {
        throw std::invalid_argument("Задание и начальное значение должны быть конечными числами");
    }
    if (config.mode == SimulationMode::FixedSteps) {
        if (config.steps > kMaxStepsLimit) {
            throw std::invalid_argument("Число шагов n превышает допустимый предел");
        }
    } else {
        if (!std::isfinite(config.tolerance) || config.tolerance < 0.0) {
            throw std::invalid_argument(
                "Допуск epsilon должен быть неотрицательным конечным числом");
        }
        if (config.maxSteps == 0 || config.maxSteps > kMaxStepsLimit) {
            throw std::invalid_argument("Лимит шагов режима Б должен быть в диапазоне 1..1000000");
        }
    }
}

/// @brief Проверяет, что путь относительный и содержит только безопасные символы.
bool isSafeRelativePath(std::string_view path) {
    if (path.empty() || path.find("..") != std::string_view::npos) {
        return false;
    }
    if (path.front() == '/' || path.front() == '\\' || path.find(':') != std::string_view::npos) {
        return false;
    }
    return std::all_of(path.begin(), path.end(), [](const unsigned char symbol) {
        return std::isalnum(symbol) != 0 || symbol == '.' || symbol == '-' || symbol == '_' ||
               symbol == '/' || symbol == '\\';
    });
}

}  // namespace

SimulationResult simulate(const Model& model, PidController& controller,
                          const SimulationConfig& config) {
    validateConfig(config);
    controller.reset();

    const bool byTolerance = config.mode == SimulationMode::UntilError;
    const std::size_t limit = byTolerance ? config.maxSteps : config.steps;

    SimulationResult result;
    result.samples.reserve(limit + 1);

    double output = config.initialOutput;
    double previousOutput = 0.0;
    double appliedControl = controller.output();  // управление, приведшее к текущему y
    std::size_t step = 0;
    bool finished = false;

    while (!finished) {
        const double error = config.setpoint - output;
        result.samples.push_back(
            {step, static_cast<double>(step) * config.dt, config.setpoint, output, error,
             appliedControl});

        if (byTolerance && std::abs(error) <= config.tolerance) {
            result.reason = StopReason::ToleranceReached;
            result.reachedTolerance = true;
            finished = true;
        } else if (step == limit) {
            result.reason = byTolerance ? StopReason::MaxStepsReached : StopReason::Completed;
            finished = true;
        } else {
            const double control = controller.update(error);
            const double next = model.nextStep(output, previousOutput, control, config.dt);
            if (!std::isfinite(next)) {
                result.reason = StopReason::Diverged;
                finished = true;
            } else {
                appliedControl = control;
                previousOutput = output;
                output = next;
                ++step;
            }
        }
    }

    return result;
}

std::string modeLabel(SimulationMode mode) {
    return mode == SimulationMode::FixedSteps ? "Режим А (фиксированное число шагов)"
                                              : "Режим Б (достижение допуска по ошибке)";
}

std::string stopReasonLabel(StopReason reason) {
    switch (reason) {
        case StopReason::Completed: return "выполнены все шаги";
        case StopReason::ToleranceReached: return "допуск достигнут";
        case StopReason::MaxStepsReached: return "исчерпан лимит шагов";
        case StopReason::Diverged: return "расходимость (нечисловое значение)";
    }
    return "неизвестно";
}

void printTable(const std::vector<Sample>& samples, std::ostream& out) {
    out << "+------+----------+----------+------------+------------+------------+\n"
        << "| step |   time   | setpoint |   output   |   error    |  control   |\n"
        << "+------+----------+----------+------------+------------+------------+\n"
        << std::fixed << std::setprecision(4);
    for (const Sample& s : samples) {
        out << "| " << std::setw(4) << s.step << " | " << std::setw(8) << s.time << " | "
            << std::setw(8) << s.setpoint << " | " << std::setw(10) << s.output << " | "
            << std::setw(10) << s.error << " | " << std::setw(10) << s.control << " |\n";
    }
    out << "+------+----------+----------+------------+------------+------------+\n";
}

bool saveCsv(const std::vector<Sample>& samples, const std::string& path) {
    if (!isSafeRelativePath(path)) {
        return false;
    }
    // Путь проверен: относительный, без "..", только безопасные символы.
    const std::filesystem::path filePath(path);
    std::ofstream file(filePath);
    if (!file) {
        return false;
    }
    file << "step,time,setpoint,output,error,control\n" << std::setprecision(12);
    for (const Sample& s : samples) {
        file << s.step << ',' << s.time << ',' << s.setpoint << ',' << s.output << ','
             << s.error << ',' << s.control << '\n';
    }
    return static_cast<bool>(file);
}

}  // namespace tmau::as06801
