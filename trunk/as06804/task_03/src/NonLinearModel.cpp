/**
 * @file NonLinearModel.cpp
 * @brief Реализация нелинейной модели 2.6.
 */

#include "NonLinearModel.h"

NonLinearModel::NonLinearModel(double a1_, double a2_, double b_,
                               double start_y, double dt_)
    : Model(start_y, dt_), a1(a1_), a2(a2_), b(b_) {}

void NonLinearModel::step(double u) {
    const double current_y = getY();

    if (first_step) {
        // В ЛР №1 начальное предыдущее состояние равно y(0).
        y_prev = current_y;
        first_step = false;
    }

    const double y_next = a1 * current_y * current_y * current_y
                        - a2 * y_prev
                        + b * u * u;
    setY(y_next);
    y_prev = current_y;
}

const char* NonLinearModel::getName() const {
    return "Model 2.6 (нелинейная, кубическая)";
}
