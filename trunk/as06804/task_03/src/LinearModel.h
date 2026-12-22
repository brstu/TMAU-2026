#ifndef TASK03_LINEAR_MODEL_H
#define TASK03_LINEAR_MODEL_H

#include "Model.h"

/**
 * @file LinearModel.h
 * @brief Линейная дискретная модель 1.4 (дискретный интегратор с потерями).
 */

/**
 * @class LinearModel
 * @brief Модель 1.4 варианта 4:
 * @f[
 *   y_{k+1} = a\,y_k + b\,(u_k - u_{k-1}).
 * @f]
 *
 * На первом такте предыдущее управление считается равным текущему
 * (@f$u_{-1}=u_0@f$), поэтому начальный скачок не создаёт искусственного
 * импульса. Модель реагирует на приращение управления, а не на его
 * абсолютное значение.
 */
class LinearModel : public Model {
private:
    double a;              ///< коэффициент @f$a@f$.
    double b;              ///< коэффициент @f$b@f$.
    double u_prev = 0.0;   ///< предыдущее управление @f$u_{k-1}@f$.
    bool first_step = true; ///< признак первого такта.

public:
    /**
     * @param a_ коэффициент @f$a@f$.
     * @param b_ коэффициент @f$b@f$.
     * @param start_y начальное состояние @f$y_0@f$.
     * @param dt_ шаг квантования (для модели 1.4 обычно 1).
     */
    LinearModel(double a_, double b_, double start_y, double dt_);

    /// @copydoc Model::step
    void step(double u) override;

    /// @copydoc Model::getName
    const char* getName() const override;
};

#endif // TASK03_LINEAR_MODEL_H
