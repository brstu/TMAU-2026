#ifndef TASK03_DIFFEQ_MODEL_H
#define TASK03_DIFFEQ_MODEL_H

#include "Model.h"

/**
 * @file DiffEqModel.h
 * @brief Дифференциальная модель 3.8, интегрируемая методом Эйлера.
 */

/**
 * @class DiffEqModel
 * @brief Модель 3.8 варианта 4:
 * @f[
 *   \frac{dy}{dt} = -a_1 y - a_2 y^2 + b u,
 * @f]
 * дискретизованная явным методом Эйлера:
 * @f[
 *   y_{k+1} = y_k + \Delta t\,(-a_1 y_k - a_2 y_k^2 + b u_k).
 * @f]
 */
class DiffEqModel : public Model {
private:
    double a1; ///< коэффициент @f$a_1@f$.
    double a2; ///< коэффициент @f$a_2@f$.
    double b;  ///< коэффициент @f$b@f$.

public:
    /**
     * @param a1_ коэффициент @f$a_1@f$.
     * @param a2_ коэффициент @f$a_2@f$.
     * @param b_ коэффициент @f$b@f$.
     * @param start_y начальное состояние @f$y_0@f$.
     * @param dt_ шаг интегрирования @f$\Delta t > 0@f$.
     */
    DiffEqModel(double a1_, double a2_, double b_, double start_y, double dt_);

    /// @copydoc Model::step
    void step(double u) override;

    /// @copydoc Model::getName
    const char* getName() const override;
};

#endif // TASK03_DIFFEQ_MODEL_H
