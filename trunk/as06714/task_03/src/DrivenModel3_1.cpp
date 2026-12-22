/**
 * @file DrivenModel3_1.cpp
 * @brief Реализация Model 3.1 с каналом управления.
 */
#include "DrivenModel3_1.h"

DrivenModel3_1::DrivenModel3_1(double coeffA, double coeffB, double timeStep, double initialY)
    : Model3_1(coeffA, timeStep, initialY), b_(coeffB), dt_(timeStep) {}

double DrivenModel3_1::calculateNext(double input) {
    // свободное затухание — из ПР №1, вход Model3_1 не использует
    const double decayed = Model3_1::calculateNext(input);
    const double next = decayed + dt_ * b_ * input;
    setY(next);
    return next;
}
