#include "models.h"

#include <cmath>

Model14::Model14(double aValue, double bValue) : a(aValue), b(bValue) {}

double Model14::nextStep(double yCurrent, double,
    double uCurrent, double uPrevious,
    double) const {
    return a * yCurrent + b * (uCurrent - uPrevious);
}

std::string Model14::name() const {
    return "Model 1.4 — дискретный интегратор с потерями";
}

Model26::Model26(double a1Value, double a2Value, double bValue)
    : a1(a1Value), a2(a2Value), b(bValue) {
}

double Model26::nextStep(double yCurrent, double yPrevious,
    double uCurrent, double,
    double) const {
    return a1 * yCurrent * yCurrent * yCurrent
        - a2 * yPrevious
        + b * uCurrent * uCurrent;
}

std::string Model26::name() const {
    return "Model 2.6 — асимметричная полиномиальная модель";
}

Model38::Model38(double a1Value, double a2Value, double bValue)
    : a1(a1Value), a2(a2Value), b(bValue) {
}

double Model38::nextStep(double yCurrent, double,
    double uCurrent, double,
    double deltaT) const {
    const double derivative =
        -a1 * yCurrent - a2 * yCurrent * yCurrent + b * uCurrent;
    return yCurrent + deltaT * derivative;
}

std::string Model38::name() const {
    return "Model 3.8 — линейно-квадратичное затухание";
}

std::unique_ptr<Model> createModel(int choice, double& deltaT) {
    if (choice == 1) {
        // a=1.0 -> устойчивый статический канал y = b*u;
        // b=0.2 -> u* = 5 для w=1 (в пределах [0, 20]), без взрывов.
        return std::make_unique<Model14>(1.0, 0.2);
    }
    if (choice == 2) {
        // a1=1e-4 убирает кубический взрыв, a2=0.05 даёт мягкое затухание,
        // b=0.05 -> при u=2.1 y1=0.22, равновесие w=1 при u~4.6, w=20 при u~20.
        return std::make_unique<Model26>(0.0001, 0.05, 0.05);
    }
    if (deltaT <= 0.0) {
        deltaT = 0.1;
    }
    // Классическая тепловая модель: хорошо сходится при w=1 и w=20.
    return std::make_unique<Model38>(0.5, 0.1, 1.0);
}