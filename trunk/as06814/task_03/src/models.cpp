/**
 * @file models.cpp
 * @brief Реализация математических моделей объектов управления Варианта 14.
 */

#include "models.h"

LinearModel1_4::LinearModel1_4(double a_val, double b_val)
    : a(a_val), b(b_val) {}

double LinearModel1_4::step(double u, double dt) {
    (void)dt;
    y_curr = a * y_curr + b * (u - u_prev);
    u_prev = u;
    return y_curr;
}

double LinearModel1_4::getOutput() const {
    return y_curr;
}

void LinearModel1_4::reset(double initial_state) {
    y_curr = initial_state;
    u_prev = 0.0;
}

NonlinearModel2_8::NonlinearModel2_8(double a_val, double b_val, double c_val)
    : a(a_val), b(b_val), c(c_val) {}

double NonlinearModel2_8::step(double controlSignal, double timeStep) {
    (void)timeStep;
    double y_next = a * y_curr * (1.0 - y_curr) + b * controlSignal + c * std::sin(y_prev * controlSignal);
    y_prev = y_curr;
    y_curr = y_next;
    return y_curr;
}

double NonlinearModel2_8::getOutput() const {
    return y_curr;
}

void NonlinearModel2_8::reset(double initial_state) {
    y_curr = initial_state;
    y_prev = 0.0;
}

DiffModel3_2::DiffModel3_2(double b_val)
    : b(b_val) {}

double DiffModel3_2::step(double u, double dt) {
    y_curr += dt * b * u;
    return y_curr;
}

double DiffModel3_2::getOutput() const {
    return y_curr;
}

void DiffModel3_2::reset(double initial_state) {
    y_curr = initial_state;
}