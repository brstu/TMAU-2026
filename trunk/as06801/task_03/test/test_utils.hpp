#pragma once
// Вспомогательные средства тестов: сравнение с допуском и конфигурации симуляции.
#include <gtest/gtest.h>

#include <cmath>

#include "Model.h"
#include "PidController.h"
#include "Simulation.h"

namespace test_utils {

// Сравнение вещественных чисел с абсолютной погрешностью.
inline ::testing::AssertionResult near(double actual, double expected, double tolerance = 1e-9) {
    const double diff = std::abs(actual - expected);
    if (diff <= tolerance) {
        return ::testing::AssertionSuccess();
    }
    return ::testing::AssertionFailure()
           << "actual=" << actual << " expected=" << expected
           << " diff=" << diff << " tolerance=" << tolerance;
}

// Конфигурация режима А по умолчанию.
inline tmau::as06801::SimulationConfig modeA() {
    tmau::as06801::SimulationConfig cfg;
    cfg.mode = tmau::as06801::SimulationMode::FixedSteps;
    cfg.steps = 10;
    cfg.setpoint = 60.0;
    cfg.initialOutput = 20.0;
    cfg.dt = 0.1;
    return cfg;
}

// Конфигурация режима Б по умолчанию.
inline tmau::as06801::SimulationConfig modeB() {
    tmau::as06801::SimulationConfig cfg;
    cfg.mode = tmau::as06801::SimulationMode::UntilError;
    cfg.tolerance = 0.5;
    cfg.maxSteps = 5000;
    cfg.setpoint = 60.0;
    cfg.initialOutput = 20.0;
    cfg.dt = 0.1;
    return cfg;
}

}  // namespace test_utils
