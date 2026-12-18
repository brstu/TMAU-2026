/**
 * @file ResponseMetrics.cpp
 * @brief Численная обработка отсчётов ошибок регулирования.
 */

#include "ResponseMetrics.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

ResponseMetrics evaluateResponse(const std::vector<SimulationPoint>& points,
                                 double deltaT, double tolerance) {
    if (points.empty() || !std::isfinite(deltaT) || deltaT <= 0.0 ||
        !std::isfinite(tolerance) || tolerance <= 0.0) {
        throw std::invalid_argument("Invalid response analysis parameters.");
    }

    // Все метрики вычисляются по одной последовательности измерений, включая начальное состояние.
    ResponseMetrics metrics{};
    double squaredErrorSum = 0.0;
    double previousAbsoluteError = 0.0;
    bool firstPoint = true;

    for (const auto& point : points) {
        if (!std::isfinite(point.error)) {
            throw std::invalid_argument("Response contains a non-finite error.");
        }

    // Модуль исключает взаимное уничтожение положительных и отрицательных ошибок.
        const double magnitude = std::abs(point.error);
        metrics.meanAbsoluteError += magnitude;
        squaredErrorSum += magnitude * magnitude;
        metrics.maximumAbsoluteError =
            std::max(metrics.maximumAbsoluteError, magnitude);

        if (!firstPoint) {
            // Trapezoidal integration of the absolute error.
            metrics.integralAbsoluteError +=
                0.5 * (previousAbsoluteError + magnitude) * deltaT;
        }
        firstPoint = false;
        previousAbsoluteError = magnitude;

        // A later departure invalidates an earlier candidate settling step.
        if (magnitude > tolerance) {
            metrics.settlingStep.reset();
        } else if (!metrics.settlingStep.has_value()) {
            metrics.settlingStep = point.tau;
        }
    }

    // Нормирование MAE и RMSE выполняется по числу сохранённых отсчётов, а не числу переходов.
    const double sampleCount = static_cast<double>(points.size());
    metrics.meanAbsoluteError /= sampleCount;
    metrics.rootMeanSquareError = std::sqrt(squaredErrorSum / sampleCount);
    metrics.finalAbsoluteError = previousAbsoluteError;
    return metrics;
}
