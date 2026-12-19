/**
 * @file control_loop.cpp
 * @brief Реализация моделирования замкнутой САУ (Режимы А и Б) и экспорта данных в CSV.
 */

#include "control_loop.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>

namespace var17_pid {

namespace {

constexpr int kMaxAllowedSteps = 200000;

void verifySettings(const LoopSettings& settings) {
    if (!std::isfinite(settings.targetValue) || !std::isfinite(settings.initialOutput)) {
        throw ObjectStateError("Уставка и начальное состояние должны быть конечными числами.");
    }
    if (!std::isfinite(settings.deltaT) || settings.deltaT <= 0.0) {
        throw ObjectStateError("Шаг дискретизации delta_t должен быть строго положительным.");
    }
    if (settings.stepLimit < 1 || settings.stepLimit > kMaxAllowedSteps) {
        throw ObjectStateError("Количество шагов должно лежать в диапазоне [1; 200000].");
    }
    if (settings.mode == RunStopMode::ErrorBandSettled) {
        if (!std::isfinite(settings.epsilon) || settings.epsilon <= 0.0) {
            throw ObjectStateError("Допуск ошибки epsilon должен быть строго положительным.");
        }
        if (settings.holdTicks < 1) {
            throw ObjectStateError("Число тактов удержания в зоне допуска должно быть >= 1.");
        }
    }
}

bool checkSettled(const LoopSettings& settings, double errorVal, int& ticksInZone) noexcept {
    if (settings.mode != RunStopMode::ErrorBandSettled) {
        return false;
    }
    if (std::abs(errorVal) <= settings.epsilon) {
        ++ticksInZone;
        return ticksInZone >= settings.holdTicks;
    }
    ticksInZone = 0;
    return false;
}

} // namespace

ControlLoopRunner::ControlLoopRunner(ThermalObjectBase& object, RecurrentPidController& controller) noexcept
    : object_(object), controller_(controller) {}

std::vector<StepSnapshot> ControlLoopRunner::simulate(const LoopSettings& settings) {
    verifySettings(settings);

    object_.initialize(settings.initialOutput);
    controller_.clearHistory();

    std::vector<StepSnapshot> history;
    history.reserve(static_cast<std::size_t>(settings.stepLimit) + 1);

    int ticksInZone = 0;

    for (int tau = 0; tau <= settings.stepLimit; ++tau) {
        const double yVal = object_.state();
        const double errVal = settings.targetValue - yVal;
        const double uVal = controller_.update(settings.targetValue, yVal, settings.deltaT);

        history.push_back(StepSnapshot{
            tau,
            static_cast<double>(tau) * settings.deltaT,
            settings.targetValue,
            yVal,
            errVal,
            uVal
        });

        if (tau == settings.stepLimit || checkSettled(settings, errVal, ticksInZone)) {
            break;
        }

        object_.advance(uVal, settings.deltaT);
    }

    return history;
}

void ControlLoopRunner::writeCsv(const std::string& fileName, const std::vector<StepSnapshot>& snapshots) {
    std::ofstream file(fileName);
    if (!file.is_open()) {
        throw ObjectStateError("Не удалось открыть файл для записи CSV: " + fileName);
    }

    file << "tau,t,w,y,e,u\n" << std::fixed << std::setprecision(8);
    for (const auto& item : snapshots) {
        file << item.tau << ','
             << item.timeSec << ','
             << item.target << ','
             << item.output << ','
             << item.error << ','
             << item.control << '\n';
    }
}

} // namespace var17_pid
