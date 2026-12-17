#pragma once

#include "ProcessModel.h"

namespace lab01 {

/**
 * @brief Модель 1.7 — линейный объект с памятью по входу.
 *
 * Разностное уравнение:
 * \f[
 *   y_{t+1} = a y_t + b_1 u_t + b_2 u_{t-1} + b_3 u_{t-2}.
 * \f]
 * Для расчёта хранятся два предыдущих значения входа. Свободное движение
 * устойчиво при \f$|a| < 1\f$; коэффициенты \f$b_i\f$ влияют на форму
 * переходного процесса, но не на устойчивость.
 */
class MemoryInputModel final : public ProcessModel {
public:
    /**
     * @param a Коэффициент обратной связи.
     * @param b1 Коэффициент при текущем входе.
     * @param b2 Коэффициент при входе на один такт назад.
     * @param b3 Коэффициент при входе на два такта назад.
     * @throws std::invalid_argument Если коэффициент не является конечным числом.
     */
    MemoryInputModel(double a, double b1, double b2, double b3);

    double advance(double input) override;
    void reset() override;
    StabilityReport stability() const override;
    const char* displayName() const override;

private:
    double a_;                 ///< Коэффициент обратной связи.
    double b1_;                ///< Коэффициент при u(t).
    double b2_;                ///< Коэффициент при u(t-1).
    double b3_;                ///< Коэффициент при u(t-2).
    double previousInput1_ = 0.0; ///< u(t-1).
    double previousInput2_ = 0.0; ///< u(t-2).
};

} // namespace lab01
