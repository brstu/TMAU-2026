#pragma once

#include "ProcessModel.h"

namespace lab01 {

/**
 * @brief Модель 2.9 — нелинейная модуляция входа квадратным корнем.
 *
 * Разностное уравнение:
 * \f[
 *   y_{t+1} = a y_t + b\,\operatorname{sign}(u_t)\sqrt{|u_t|}.
 * \f]
 * Однородная часть \f$y_{t+1}=a y_t\f$ устойчива при \f$|a|<1\f$.
 */
class SqrtModulatedModel final : public ProcessModel {
public:
    /**
     * @param a Коэффициент обратной связи.
     * @param b Коэффициент усиления нелинейности.
     * @throws std::invalid_argument Если коэффициент не является конечным числом.
     */
    SqrtModulatedModel(double a, double b);

    double advance(double input) override;
    void reset() override;
    StabilityReport stability() const override;
    const char* displayName() const override;

private:
    double a_; ///< Коэффициент обратной связи.
    double b_; ///< Коэффициент усиления корня.
};

} // namespace lab01
