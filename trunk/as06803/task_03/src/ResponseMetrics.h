#ifndef RESPONSE_METRICS_H
#define RESPONSE_METRICS_H

#include "Simulation.h"

#include <optional>

/** @brief Numerical quality measures of a simulated closed-loop response. */
struct ResponseMetrics {
    double meanAbsoluteError;
    double rootMeanSquareError;
    double integralAbsoluteError;
    double maximumAbsoluteError;
    double finalAbsoluteError;
    std::optional<int> settlingStep;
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

#endif
