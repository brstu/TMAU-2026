/**
 * @file DiffEqModel.cpp
 * @brief Реализация дифференциальной модели 3.8.
 */

#include "DiffEqModel.h"

DiffEqModel::DiffEqModel(double a1_, double a2_, double b_,
                         double start_y, double dt_)
    : Model(start_y, dt_), a1(a1_), a2(a2_), b(b_) {}

void DiffEqModel::step(double u) {
    const double current_y = getY();
    const double dydt = -a1 * current_y - a2 * current_y * current_y + b * u;
    setY(current_y + getDt() * dydt);
}

const char* DiffEqModel::getName() const {
    return "Model 3.8 (дифференциальное уравнение, метод Эйлера)";
}
