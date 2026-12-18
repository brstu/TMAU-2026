/**
 * @file PIDTuner.h
 * @brief Интерфейс сравнительного подбора коэффициентов по численному критерию.
 */

#ifndef PID_TUNER_H
#define PID_TUNER_H

#include "ResponseMetrics.h"

#include <cstddef>
#include <vector>

/** @brief Gains of the proportional, integral and derivative terms. */
struct PIDGains {
    double kp; ///< Пропорциональная составляющая.
    double ki; ///< Интегральная составляющая.
    double kd; ///< Дифференциальная составляющая.
};

/** @brief Limits and the admissible tracking error during comparative tuning. */
struct TuningOptions {
    double minControl = -5.0;
    double maxControl = 5.0;
    double tolerance = 0.05;
};

/** @brief Best valid candidate according to MAE and search statistics. */
struct TuningResult {
    PIDGains gains;
    ResponseMetrics metrics;
    std::size_t evaluatedCandidates; ///< Число пригодных рассчитанных вариантов.
    std::size_t rejectedCandidates; ///< Число отброшенных вариантов.
};

/**
 * @brief Compares gain combinations on the same fixed simulation horizon.
 * @param model Controlled plant; its initial state comes from config.
 * @param config Fixed-step simulation settings shared by all candidates.
 * @param candidates Gain combinations to investigate in order.
 * @param options Actuator limits and absolute error tolerance.
 * @return Candidate with the lowest mean absolute tracking error.
 * @throws std::invalid_argument If the search is invalid or has no valid response.
 */
// Значение допуска влияет на оценку установления, а выбор кандидата основан на MAE.
TuningResult tunePID(const Model& model, const SimulationConfig& config,
                     const std::vector<PIDGains>& candidates,
                     const TuningOptions& options = {});

#endif
