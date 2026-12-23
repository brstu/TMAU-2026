#ifndef SIMULATION_H
#define SIMULATION_H

#include "Model.h"
#include "PIDController.h"
#include <cmath>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <vector>

/** @brief Режимы симуляции: заданное число тактов или достижение точности. */
enum class SimulationMode { FixedSteps, UntilTolerance };
/** @brief Причина завершения моделирования. */
enum class StopReason { FixedSteps, ToleranceReached, StepLimit, Diverged };

/** @brief Настройки экспериментального прогона. */
struct SimulationConfig {
    double setpoint = 0.5; ///< Постоянная заданная величина g.
    SimulationMode mode = SimulationMode::FixedSteps;
    std::size_t maxSteps = 100; ///< Число тактов A или защитный лимит B.
    double tolerance = 0.02; ///< Допустимая абсолютная ошибка в режиме B.
    std::size_t holdSteps = 5; ///< Число последовательных отсчётов в допуске.
};

/** @brief Одна строка результатов; u приложено в предыдущем интервале. */
struct SimulationPoint {
    std::size_t k;
    double t;
    double g;
    double y;
    double e;
    double u;
    double yOpen;
};

/** @brief Результаты расчёта и причина остановки. */
struct SimulationResult {
    std::vector<SimulationPoint> points;
    StopReason reason;
};

/**
 * @brief Выполняет замкнутую симуляцию и параллельный разомкнутый эксперимент.
 * @details Строка k=0 — начальные условия (сигнал ещё не приложен).
 * Для k>=1 сигнал u[k-1] рассчитан по ошибке предыдущей строки;
 * e и y в текущей строке относятся к состоянию ПОСЛЕ шага.
 * Разомкнутый объект получает постоянный скачок амплитуды g.
 * В режиме B остановка после holdSteps последовательных попаданий в допуск.
 * @param model Объект из ЛР №1; сбрасывается перед расчётом.
 * @param pid ПИД-регулятор; сбрасывается перед расчётом.
 * @param cfg Настройки моделирования.
 * @return Набор отсчётов и статус завершения.
 */
inline SimulationResult runSimulation(Model& model, PIDController& pid,
                                      const SimulationConfig& cfg) {
    const double dt = model.timeStep();
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(cfg.setpoint) ||
        cfg.maxSteps == 0 || cfg.maxSteps > 100000 ||
        !std::isfinite(cfg.tolerance) || cfg.tolerance <= 0 || cfg.holdSteps == 0)
        throw std::invalid_argument("Invalid simulation settings");

    auto openModel = model.clone();
    model.reset();
    openModel->reset();
    pid.reset();
    SimulationResult result{{}, cfg.mode == SimulationMode::FixedSteps
                                 ? StopReason::FixedSteps : StopReason::StepLimit};
    result.points.reserve(cfg.maxSteps + 1);
    result.points.push_back({0, 0., cfg.setpoint, model.output(),
        cfg.setpoint - model.output(), 0., openModel->output()});
    std::size_t consecutive = 0;
    bool openValid = true;
    constexpr double divergenceLimit = 1e12;

    for (std::size_t k = 1; k <= cfg.maxSteps; ++k) {
        double u;
        try {
            u = pid.update(cfg.setpoint - model.output(), dt);
        } catch (const std::overflow_error&) {
            result.reason = StopReason::Diverged;
            return result;
        }
        const double y = model.step(u);
        if (!std::isfinite(y) || std::abs(y) > divergenceLimit) {
            result.reason = StopReason::Diverged;
            return result;
        }
        double yOpen = std::numeric_limits<double>::quiet_NaN();
        if (openValid) {
            yOpen = openModel->step(cfg.setpoint);
            if (!std::isfinite(yOpen) || std::abs(yOpen) > divergenceLimit) {
                openValid = false;
                yOpen = std::numeric_limits<double>::quiet_NaN();
            }
        }
        const double e = cfg.setpoint - y;
        result.points.push_back({k, static_cast<double>(k) * dt, cfg.setpoint, y, e, u, yOpen});
        if (cfg.mode == SimulationMode::UntilTolerance) {
            consecutive = std::abs(e) <= cfg.tolerance ? consecutive + 1 : 0;
            if (consecutive >= cfg.holdSteps) {
                result.reason = StopReason::ToleranceReached;
                break;
            }
        }
    }
    return result;
}
#endif
