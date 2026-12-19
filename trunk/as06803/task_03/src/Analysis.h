/** @file Analysis.h
 *  @brief Оценка переходного процесса и подбор коэффициентов по MAE.
 */
#pragma once

#include "Simulation.h"
#include <cstddef>
#include <optional>
#include <vector>

/** @brief Numerical quality measures of a simulated closed-loop response. */
struct ResponseMetrics {
    double meanAbsoluteError; ///< Среднее абсолютное рассогласование по всем точкам.
    double rootMeanSquareError; ///< Корень из среднего квадрата ошибки.
    double integralAbsoluteError; ///< Интеграл абсолютной ошибки методом трапеций.
    double maximumAbsoluteError; ///< Наибольший модуль рассогласования.
    double finalAbsoluteError; ///< Абсолютная ошибка последнего измерения.
    std::optional<int> settlingStep; ///< Начало последнего непрерывного пребывания в допуске.
};

/**
 * @brief Computes quality measures from equally spaced simulation points.
 * @param points Response samples, including the initial point.
 * @param deltaT Time between consecutive samples.
 * @param tolerance Permitted absolute tracking error.
 * @return Metrics; settlingStep is empty if the final sample is outside the tolerance.
 * @throws std::invalid_argument If the samples or calculation parameters are invalid.
 */
ResponseMetrics evaluateResponse(const std::vector<SimulationPoint>& points,
                                 double deltaT, double tolerance);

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
TuningResult tunePID(const Model& model, const SimulationConfig& config,
                     const std::vector<PIDGains>& candidates,
                     const TuningOptions& options = {});
