/**
 * @file Model2_3.h
 * @brief Нелинейная дискретная модель 2.3 (вариант 19).
 */
#ifndef MODEL_2_3_H
#define MODEL_2_3_H

#include "Model.h"

/**
 * @brief Нелинейная модель со второй степенью выхода.
 *
 * @f[ Y_{\tau+1} = a_1 Y_\tau - b_1 Y_{\tau-1}^2 + c_1 u_\tau @f]
 */
class Model2_3 : public Model {
public:
    /**
     * @param coeffA1 Коэффициент @f$a_1@f$.
     * @param coeffB1 Коэффициент @f$b_1@f$ при квадратичном члене.
     * @param coeffC1 Коэффициент @f$c_1@f$ при входе.
     */
    Model2_3(double coeffA1, double coeffB1, double coeffC1);

    double calculateNext(double input) override;
    void reset() override;
    std::string name() const override { return "Nonlinear 2.3"; }

private:
    double a1;
    double b1;
    double c1;
    double y_prev1 = 0.0; ///< @f$Y_{\tau-1}@f$
};

#endif // MODEL_2_3_H
