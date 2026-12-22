#ifndef TASK03_NONLINEAR_MODEL_H
#define TASK03_NONLINEAR_MODEL_H

#include "Model.h"

/**
 * @file NonLinearModel.h
 * @brief Нелинейная дискретная модель 2.6.
 */

/**
 * @class NonLinearModel
 * @brief Модель 2.6 варианта 4:
 * @f[
 *   y_{k+1} = a_1\,y_k^3 - a_2\,y_{k-1} + b\,u_k^2.
 * @f]
 *
 * На первом такте предыдущее состояние считается равным начальному
 * (@f$y_{-1}=y_0@f$). Вход входит в квадрате, поэтому знак управления
 * не влияет на направление изменения выхода.
 */
class NonLinearModel : public Model {
private:
    double a1;                 ///< коэффициент @f$a_1@f$.
    double a2;                 ///< коэффициент @f$a_2@f$.
    double b;                  ///< коэффициент @f$b@f$.
    double y_prev = 0.0;       ///< предыдущее состояние @f$y_{k-1}@f$.
    bool first_step = true;    ///< признак первого такта.

public:
    /**
     * @param a1_ коэффициент @f$a_1@f$.
     * @param a2_ коэффициент @f$a_2@f$.
     * @param b_ коэффициент @f$b@f$.
     * @param start_y начальное состояние @f$y_0@f$.
     * @param dt_ шаг квантования (для модели 2.6 обычно 1).
     */
    NonLinearModel(double a1_, double a2_, double b_, double start_y, double dt_);

    /// @copydoc Model::step
    void step(double u) override;

    /// @copydoc Model::getName
    const char* getName() const override;
};

#endif // TASK03_NONLINEAR_MODEL_H
