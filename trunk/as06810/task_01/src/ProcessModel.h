#pragma once

#include <string>

namespace lab01 {

/**
 * @brief Результат анализа устойчивости модели.
 */
struct StabilityReport {
    bool stable = true;          ///< true, если свободное движение сходится.
    std::string explanation;     ///< Текстовое пояснение критерия.
};

/**
 * @brief Общий интерфейс дискретной модели объекта.
 *
 * Наследники реализуют один шаг разностного уравнения и собственный
 * критерий устойчивости. Текущее значение выхода хранится в базовом классе,
 * чтобы клиентский код мог единообразно читать y(t).
 */
class ProcessModel {
public:
    virtual ~ProcessModel() = default;

    /**
     * @brief Выполнить один шаг модели.
     * @param input Входное воздействие u(t).
     * @return Значение выхода y(t+1).
     */
    virtual double advance(double input) = 0;

    /** @brief Вернуть модель в начальное состояние. */
    virtual void reset() = 0;

    /** @brief Проверить устойчивость и получить пояснение. */
    virtual StabilityReport stability() const = 0;

    /** @brief Короткое имя модели для консоли и отчёта. */
    virtual const char* displayName() const = 0;

    /** @brief Текущее значение выхода y(t). */
    double output() const noexcept { return output_; }

    /**
     * @brief Принудительно задать текущий выход.
     * @param value Новое значение y(t).
     */
    void setOutput(double value) noexcept { output_ = value; }

protected:
    /** @brief Обновить выход из наследника. */
    void updateOutput(double value) noexcept { output_ = value; }

private:
    double output_ = 0.0; ///< Начальное состояние по умолчанию.
};

} // namespace lab01
