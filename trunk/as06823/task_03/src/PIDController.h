#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

/**
 * @brief Настройки дискретного ПИД-регулятора.
 */
struct PIDConfig {
    double kp = 1.0;
    double ki = 0.1;
    double kd = 0.01;

    double dt = 0.1;

    double minOutput = 0.0;
    double maxOutput = 100.0;
};

/**
 * @brief Инкрементный дискретный ПИД-регулятор.
 *
 * Использует приращение управляющего воздействия:
 *
 * du(k) = Kp*(e(k)-e(k-1))
 *       + Ki*dt*e(k)
 *       + Kd/dt*(e(k)-2e(k-1)+e(k-2)).
 *
 * Итоговое управление ограничивается физическими пределами
 * исполнительного устройства.
 */
class PIDController {
public:
    /**
     * @brief Конструирует регулятор.
     * @param config Параметры ПИД-регулятора.
     */
    explicit PIDController(const PIDConfig& config)
        : config_(config) {
        validateConfig();
    }

    /**
     * @brief Рассчитывает управляющее воздействие.
     * @param setpoint Заданное значение.
     * @param measurement Фактическое значение.
     * @return Ограниченное управляющее воздействие.
     */
    double calculate(double setpoint, double measurement) {
        if (!std::isfinite(setpoint) ||
            !std::isfinite(measurement)) {
            throw std::invalid_argument(
                "Заданное и фактическое значения должны быть конечными."
            );
        }

        const double error = setpoint - measurement;

        const double deltaP =
            config_.kp * (error - previousError_);

        const double deltaI =
            config_.ki * config_.dt * error;

        const double deltaD =
            config_.kd / config_.dt *
            (error - 2.0 * previousError_ +
             previousPreviousError_);

        const double candidate =
            previousOutput_ + deltaP + deltaI + deltaD;

        // Ограничение выходного воздействия.
        // В инкрементной реализации ограниченное значение
        // сохраняется как предыдущее, поэтому накопление
        // управляющего сигнала за пределами актуатора исключено.
        const double output = std::clamp(
            candidate,
            config_.minOutput,
            config_.maxOutput
        );

        previousPreviousError_ = previousError_;
        previousError_ = error;

        previousOutput_ = output;
        currentError_ = error;

        return output;
    }

    /**
     * @brief Сбрасывает состояние регулятора.
     * @param initialOutput Начальное управление.
     */
    void reset(double initialOutput = 0.0) {
        if (!std::isfinite(initialOutput)) {
            throw std::invalid_argument(
                "Начальное управление должно быть конечным."
            );
        }

        previousError_ = 0.0;
        previousPreviousError_ = 0.0;
        currentError_ = 0.0;

        previousOutput_ = std::clamp(
            initialOutput,
            config_.minOutput,
            config_.maxOutput
        );
    }

    double getOutput() const noexcept {
        return previousOutput_;
    }

    double getError() const noexcept {
        return currentError_;
    }

    const PIDConfig& getConfig() const noexcept {
        return config_;
    }

private:
    PIDConfig config_;

    double previousError_ = 0.0;
    double previousPreviousError_ = 0.0;

    double previousOutput_ = 0.0;
    double currentError_ = 0.0;

    void validateConfig() const {
        if (!std::isfinite(config_.kp) ||
            !std::isfinite(config_.ki) ||
            !std::isfinite(config_.kd) ||
            config_.kp < 0.0 ||
            config_.ki < 0.0 ||
            config_.kd < 0.0) {
            throw std::invalid_argument(
                "Коэффициенты ПИД должны быть конечными "
                "и неотрицательными."
            );
        }

        if (!std::isfinite(config_.dt) || config_.dt <= 0.0) {
            throw std::invalid_argument(
                "Шаг дискретизации должен быть положительным."
            );
        }

        if (!std::isfinite(config_.minOutput) ||
            !std::isfinite(config_.maxOutput) ||
            config_.minOutput >= config_.maxOutput) {
            throw std::invalid_argument(
                "Некорректные границы управляющего воздействия."
            );
        }
    }
};