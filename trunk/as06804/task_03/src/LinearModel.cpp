/**
 * @file LinearModel.cpp
 * @brief Реализация линейной модели 1.4.
 */

#include "LinearModel.h"

LinearModel::LinearModel(double a_, double b_, double start_y, double dt_)
    : Model(start_y, dt_), a(a_), b(b_) {}

void LinearModel::step(double u) {
    if (first_step) {
        // В ЛР №1 на первом такте принимается u[-1] = u[0].
        u_prev = u;
        first_step = false;
    }

    const double y_next = a * getY() + b * (u - u_prev);
    setY(y_next);
    u_prev = u;
}

const char* LinearModel::getName() const {
    return "Model 1.4 (линейная, дискретный интегратор с потерями)";
}
