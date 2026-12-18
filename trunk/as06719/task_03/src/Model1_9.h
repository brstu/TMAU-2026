/**
 * @file Model1_9.h
 * @brief Линейная дискретная модель 1.9 (вариант 19).
 */
#ifndef MODEL_1_9_H
#define MODEL_1_9_H

#include "Model.h"

#include <array>

/**
 * @brief Линейная модель третьего порядка.
 *
 * @f[ Y_{\tau+1} = a_1 Y_\tau + a_2 Y_{\tau-1} + a_3 Y_{\tau-2} + b_1 u_\tau @f]
 */
class Model1_9 : public Model {
public:
    /**
     * @param coeffA1 Коэффициент @f$a_1@f$ при @f$Y_\tau@f$.
     * @param coeffA2 Коэффициент @f$a_2@f$ при @f$Y_{\tau-1}@f$.
     * @param coeffA3 Коэффициент @f$a_3@f$ при @f$Y_{\tau-2}@f$.
     * @param coeffB1 Коэффициент @f$b_1@f$ при входе.
     */
    Model1_9(double coeffA1, double coeffA2, double coeffA3, double coeffB1);

    double calculateNext(double input) override;
    void reset() override;
    std::string name() const override { return "Linear 1.9"; }

private:
    std::array<double, 3> feedback; ///< Коэффициенты обратной связи в порядке задержек.
    double inputGain;
    std::array<double, 3> history{}; ///< Выходы от текущего к самому старому.
};

#endif // MODEL_1_9_H
