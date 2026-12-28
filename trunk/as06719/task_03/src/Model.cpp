#include "Model.h"

#include <algorithm>
#include <stdexcept>

// ===============================
// Линейная модель 1.10
// ===============================

Model110::Model110(double a1, double b1, double b2)
    : a1(a1),
      b1(b1),
      b2(b2) {
}

double Model110::step(double u, double dt) {
    (void)dt;

    const double newY = a1 * y + b1 * u + b2 * u2;

    u2 = u1;
    u1 = u;
    y = newY;

    return y;
}

void Model110::reset(double initial) {
    y = initial;
    u1 = 0.0;
    u2 = 0.0;
}

double Model110::getOutput() const {
    return y;
}

// ===============================
// Нелинейная модель 2.2
// ===============================

Model22::Model22(double a, double b,
                 double uMin, double uMax)
    : a(a),
      b(b),
      uMin(uMin),
      uMax(uMax) {

    if (uMin > uMax) {
        throw std::invalid_argument(
            "Минимальное управление не может быть больше максимального"
        );
    }
}

double Model22::step(double u, double dt) {
    (void)dt;

    const double saturatedU = std::clamp(u, uMin, uMax);

    y = a * y + b * saturatedU;

    return y;
}

void Model22::reset(double initial) {
    y = initial;
}

double Model22::getOutput() const {
    return y;
}

// ===============================
// Дифференциальная модель 3.4
// ===============================

Model34::Model34(double a)
    : a(a) {
}

double Model34::step(double u, double dt) {
    (void)u;

    y = y - dt * a * y * y;

    return y;
}

void Model34::reset(double initial) {
    y = initial;
}

double Model34::getOutput() const {
    return y;
}
