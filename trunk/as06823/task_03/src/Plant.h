#pragma once

#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>

/**
 * @brief Ошибка вычислений объекта управления.
 */
class PlantCalculationError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

/**
 * @brief Тип математической модели.
 */
enum class PlantType {
    Model16 = 1,
    Model28 = 2,
    Model310 = 3
};

/**
 * @brief Интерфейс объекта управления.
 */
class Plant {
public:
    virtual ~Plant() = default;

    /**
     * @brief Рассчитывает следующее состояние объекта.
     * @param control Управляющее воздействие.
     * @param disturbance Внешнее возмущение.
     */
    virtual double step(
        double control,
        double disturbance = 0.0
    ) = 0;

    virtual double value() const noexcept = 0;

    virtual void reset(double initialValue = 0.0) = 0;

    virtual std::string name() const = 0;

    /**
     * @brief Создаёт независимую копию объекта с теми же параметрами.
     */
    virtual std::unique_ptr<Plant> clone() const = 0;

protected:
    static void validateFinite(
        double value,
        const char* parameter
    ) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument(
                std::string(parameter) +
                " должно быть конечным числом."
            );
        }
    }

    static void validateResult(double result) {
        if (!std::isfinite(result)) {
            throw PlantCalculationError(
                "При моделировании получено некорректное значение."
            );
        }
    }
};

/**
 * @brief Параметры Model 1.6.
 */
struct Model16Config {
    double a1 = 1.20;
    double a2 = -0.54;
    double a3 = 0.068;
    double b = 0.1;
};

/**
 * @brief Линейная дискретная модель третьего порядка.
 *
 * y(k+1) = a1*y(k) + a2*y(k-1) + a3*y(k-2)
 *          + b*(u(k)+z(k)).
 */
class Model16 final : public Plant {
public:
    explicit Model16(const Model16Config& config = {})
        : config_(config) {
        validateConfig();
        reset();
    }

    double step(
        double control,
        double disturbance = 0.0
    ) override {
        validateFinite(control, "Управление");
        validateFinite(disturbance, "Возмущение");

        const double input = control + disturbance;
        validateFinite(input, "Суммарное воздействие");

        const double next =
            config_.a1 * current_ +
            config_.a2 * previous1_ +
            config_.a3 * previous2_ +
            config_.b * input;

        validateResult(next);

        previous2_ = previous1_;
        previous1_ = current_;
        current_ = next;

        return current_;
    }

    double value() const noexcept override {
        return current_;
    }

    void reset(double initialValue = 0.0) override {
        validateFinite(initialValue, "Начальное состояние");

        current_ = initialValue;
        previous1_ = initialValue;
        previous2_ = initialValue;
    }

    std::string name() const override {
        return "Model 1.6";
    }

    std::unique_ptr<Plant> clone() const override {
        return std::make_unique<Model16>(config_);
    }

    const Model16Config& config() const noexcept {
        return config_;
    }

private:
    Model16Config config_;

    double current_ = 0.0;
    double previous1_ = 0.0;
    double previous2_ = 0.0;

    void validateConfig() const {
        validateFinite(config_.a1, "a1");
        validateFinite(config_.a2, "a2");
        validateFinite(config_.a3, "a3");
        validateFinite(config_.b, "b");
    }
};

/**
 * @brief Параметры Model 2.8.
 */
struct Model28Config {
    double a = 0.01;
    double b = 0.5;
    double c = 0.001;
};

/**
 * @brief Нелинейная модель с логистической составляющей.
 *
 * y(k+1) = a*y(k)*(1-y(k))
 *          + b*(u(k)+z(k))
 *          + c*sin(y(k-1)*(u(k)+z(k))).
 */
class Model28 final : public Plant {
public:
    explicit Model28(const Model28Config& config = {})
        : config_(config) {
        validateConfig();
        reset();
    }

    double step(
        double control,
        double disturbance = 0.0
    ) override {
        validateFinite(control, "Управление");
        validateFinite(disturbance, "Возмущение");

        const double input = control + disturbance;
        validateFinite(input, "Суммарное воздействие");

        const double next =
            config_.a * current_ * (1.0 - current_) +
            config_.b * input +
            config_.c * std::sin(previous_ * input);

        validateResult(next);

        previous_ = current_;
        current_ = next;

        return current_;
    }

    double value() const noexcept override {
        return current_;
    }

    void reset(double initialValue = 0.0) override {
        validateFinite(initialValue, "Начальное состояние");

        current_ = initialValue;
        previous_ = initialValue;
    }

    std::string name() const override {
        return "Model 2.8";
    }

    std::unique_ptr<Plant> clone() const override {
        return std::make_unique<Model28>(config_);
    }

    const Model28Config& config() const noexcept {
        return config_;
    }

private:
    Model28Config config_;

    double current_ = 0.0;
    double previous_ = 0.0;

    void validateConfig() const {
        validateFinite(config_.a, "a");
        validateFinite(config_.b, "b");
        validateFinite(config_.c, "c");
    }
};

/**
 * @brief Параметры Model 3.10.
 */
struct Model310Config {
    double a = 0.5;
    double b = 0.0;
    double dt = 0.1;
};

/**
 * @brief Дифференциальная модель, решаемая методом Эйлера.
 *
 * dy/dt = -a*y + b + u + z.
 *
 * y(k+1) = y(k) + dt*(-a*y(k)+b+u(k)+z(k)).
 */
class Model310 final : public Plant {
public:
    explicit Model310(const Model310Config& config = {})
        : config_(config) {
        validateConfig();
        reset();
    }

    double step(
        double control,
        double disturbance = 0.0
    ) override {
        validateFinite(control, "Управление");
        validateFinite(disturbance, "Возмущение");

        const double derivative =
            -config_.a * current_ +
            config_.b +
            control +
            disturbance;

        const double next =
            current_ + config_.dt * derivative;

        validateResult(next);

        current_ = next;

        return current_;
    }

    double value() const noexcept override {
        return current_;
    }

    void reset(double initialValue = 0.0) override {
        validateFinite(initialValue, "Начальное состояние");
        current_ = initialValue;
    }

    std::string name() const override {
        return "Model 3.10";
    }

    std::unique_ptr<Plant> clone() const override {
        return std::make_unique<Model310>(config_);
    }

    const Model310Config& config() const noexcept {
        return config_;
    }

private:
    Model310Config config_;
    double current_ = 0.0;

    void validateConfig() const {
        validateFinite(config_.a, "a");
        validateFinite(config_.b, "b");
        validateFinite(config_.dt, "dt");

        if (config_.dt <= 0.0) {
            throw std::invalid_argument(
                "Шаг интегрирования должен быть положительным."
            );
        }
    }
};

/**
 * @brief Создаёт объект управления заданного типа.
 */
inline std::unique_ptr<Plant> createPlant(PlantType type) {
    switch (type) {
        case PlantType::Model16:
            return std::make_unique<Model16>();

        case PlantType::Model28:
            return std::make_unique<Model28>();

        case PlantType::Model310:
            return std::make_unique<Model310>();

        default:
            throw std::invalid_argument(
                "Неизвестный тип объекта управления."
            );
    }
}