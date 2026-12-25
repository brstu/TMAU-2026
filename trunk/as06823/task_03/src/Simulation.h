#pragma once

#include "PIDController.h"
#include "Plant.h"

#include <cmath>
#include <cstddef>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

/**
 * @brief Режим симуляции.
 */
enum class SimulationMode {
    FixedSteps,
    UntilTolerance
};

/**
 * @brief Причина остановки симуляции.
 */
enum class SimulationStopReason {
    FixedStepCountReached,
    ToleranceReached,
    MaximumStepsReached
};

/**
 * @brief Специализированная ошибка доступа к результатам симуляции.
 */
class SimulationResultError final : public std::logic_error {
public:
    using std::logic_error::logic_error;
};

/**
 * @brief Специализированная ошибка выполнения симуляции.
 */
class SimulationError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Конфигурация симуляции.
 */
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps;

    double setpoint = 20.0;
    double initialTemperature = 0.0;
    double disturbance = 0.0;

    // Постоянное управление для открытого объекта.
    double openLoopControl = 1.0;

    std::size_t steps = 100;

    double tolerance = 0.01;
    std::size_t maxSteps = 10000;
    std::size_t settlingSamples = 5;
};

/**
 * @brief Результат одного временного шага.
 */
struct SimulationPoint {
    std::size_t step = 0;
    double time = 0.0;
    double setpoint = 0.0;
    double temperature = 0.0;
    double error = 0.0;
    double control = 0.0;
    double disturbance = 0.0;
    double openLoopTemperature = 0.0;
};

/**
 * @brief Полный результат симуляции.
 */
struct SimulationResult {
    std::vector<SimulationPoint> points;

    SimulationStopReason stopReason =
        SimulationStopReason::FixedStepCountReached;

    /**
     * @brief Возвращает количество выполненных шагов.
     */
    std::size_t stepsExecuted() const noexcept {
        return points.empty() ? 0 : points.size() - 1;
    }

    /**
     * @brief Проверяет достижение заданной точности.
     */
    bool reachedTolerance() const noexcept {
        return stopReason == SimulationStopReason::ToleranceReached;
    }

    /**
     * @brief Возвращает последний результат моделирования.
     * @throws SimulationResultError Если результаты отсутствуют.
     */
    const SimulationPoint& lastPoint() const {
        if (points.empty()) {
            throw SimulationResultError(
                "Результаты моделирования отсутствуют."
            );
        }

        return points.back();
    }
};

/**
 * @brief Замкнутая система управления с ПИД-регулятором.
 */
class Simulation {
public:
    /**
     * @brief Создаёт симуляцию для выбранного объекта.
     * @param plant Объект управления.
     * @param pidConfig Конфигурация ПИД-регулятора.
     */
    Simulation(
        std::unique_ptr<Plant> plant,
        const PIDConfig& pidConfig
    )
        : plant_(std::move(plant)),
          controller_(pidConfig) {

        if (!plant_) {
            throw std::invalid_argument(
                "Объект управления не задан."
            );
        }

        openLoopPlant_ = plant_->clone();
    }

    /**
     * @brief Выполняет симуляцию.
     * @param config Параметры моделирования.
     * @return Полный результат моделирования.
     */
    SimulationResult run(const SimulationConfig& config) {
        validateConfig(config);

        plant_->reset(config.initialTemperature);
        openLoopPlant_->reset(config.initialTemperature);
        controller_.reset();

        SimulationResult result;

        const double dt = controller_.getConfig().dt;

        const double initialError =
            config.setpoint - config.initialTemperature;

        result.points.push_back({
            0,
            0.0,
            config.setpoint,
            config.initialTemperature,
            initialError,
            0.0,
            config.disturbance,
            config.initialTemperature
        });

        if (config.mode == SimulationMode::FixedSteps) {
            runFixedSteps(config, result, dt);
        }
        else {
            runUntilTolerance(config, result, dt);
        }

        return result;
    }

    /**
     * @brief Возвращает название объекта управления.
     */
    std::string plantName() const {
        return plant_->name();
    }

private:
    static constexpr std::size_t MAX_FIXED_STEPS = 1000000;

    std::unique_ptr<Plant> plant_;
    std::unique_ptr<Plant> openLoopPlant_;
    PIDController controller_;

    /**
     * @brief Проверяет корректность конфигурации симуляции.
     * @throws std::invalid_argument При некорректных параметрах.
     */
    static void validateConfig(const SimulationConfig& config) {
        if (!std::isfinite(config.setpoint) ||
            !std::isfinite(config.initialTemperature) ||
            !std::isfinite(config.disturbance) ||
            !std::isfinite(config.openLoopControl)) {

            throw std::invalid_argument(
                "Параметры симуляции должны быть конечными."
            );
        }

        if (config.mode == SimulationMode::FixedSteps) {
            if (config.steps > MAX_FIXED_STEPS) {
                throw std::invalid_argument(
                    "Количество шагов превышает допустимый предел."
                );
            }
        }
        else if (config.mode == SimulationMode::UntilTolerance) {
            if (!std::isfinite(config.tolerance) ||
                config.tolerance <= 0.0) {

                throw std::invalid_argument(
                    "Допуск должен быть положительным."
                );
            }

            if (config.maxSteps == 0 ||
                config.settlingSamples == 0) {

                throw std::invalid_argument(
                    "Число шагов и контрольных отсчётов "
                    "должно быть больше нуля."
                );
            }
        }
        else {
            throw std::invalid_argument(
                "Неизвестный режим симуляции."
            );
        }
    }

    /**
     * @brief Выполняет один шаг замкнутой и разомкнутой систем.
     * @param config Конфигурация моделирования.
     * @param step Номер шага.
     * @param dt Временной интервал.
     * @return Результат текущего шага.
     * @throws SimulationError Если получены некорректные результаты.
     */
    SimulationPoint executeStep(
        const SimulationConfig& config,
        std::size_t step,
        double dt
    ) {
        const double control = controller_.calculate(
            config.setpoint,
            plant_->value()
        );

        const double newTemperature = plant_->step(
            control,
            config.disturbance
        );

        const double openLoopTemperature = openLoopPlant_->step(
            config.openLoopControl,
            config.disturbance
        );

        const double error =
            config.setpoint - newTemperature;

        const double time = static_cast<double>(step) * dt;

        if (!std::isfinite(error) ||
            !std::isfinite(time)) {

            throw SimulationError(
                "Получены некорректные результаты симуляции."
            );
        }

        return {
            step,
            time,
            config.setpoint,
            newTemperature,
            error,
            control,
            config.disturbance,
            openLoopTemperature
        };
    }

    /**
     * @brief Выполняет моделирование с фиксированным числом шагов.
     */
    void runFixedSteps(
        const SimulationConfig& config,
        SimulationResult& result,
        double dt
    ) {
        for (std::size_t step = 1; step <= config.steps; ++step) {
            result.points.push_back(
                executeStep(config, step, dt)
            );
        }

        result.stopReason =
            SimulationStopReason::FixedStepCountReached;
    }

    /**
     * @brief Выполняет моделирование до достижения заданной точности.
     */
    void runUntilTolerance(
        const SimulationConfig& config,
        SimulationResult& result,
        double dt
    ) {
        std::size_t consecutiveSamples = 0;

        for (std::size_t step = 1;
             step <= config.maxSteps;
             ++step) {

            const SimulationPoint point =
                executeStep(config, step, dt);

            result.points.push_back(point);

            if (std::abs(point.error) <= config.tolerance) {
                ++consecutiveSamples;
            }
            else {
                consecutiveSamples = 0;
            }

            if (consecutiveSamples >= config.settlingSamples) {
                result.stopReason =
                    SimulationStopReason::ToleranceReached;

                return;
            }
        }

        result.stopReason =
            SimulationStopReason::MaximumStepsReached;
    }
};