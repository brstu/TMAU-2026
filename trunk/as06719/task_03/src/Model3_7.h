/**
 * @file Model3_7.h
 * @brief Модель 3.7 — дифференциальное уравнение (вариант 19).
 */
#ifndef MODEL_3_7_H
#define MODEL_3_7_H

#include "Model.h"

/**
 * @brief Апериодическое звено, заданное дифференциальным уравнением.
 *
 * @f[ \frac{dy}{dt} = -e^{a} y + b u @f]
 *
 * Численное решение — явный метод Эйлера:
 * @f[ y_{t+1} = y_t + \Delta t\,(-e^{a} y_t + b u_t) @f]
 */
class Model3_7 : public Model {
public:
    /**
     * @param coeffA   Коэффициент @f$a@f$ (скорость затухания @f$e^a@f$).
     * @param coeffB   Коэффициент @f$b@f$ при входе.
     * @param timeStep Шаг интегрирования @f$\Delta t > 0@f$.
     * @throw std::invalid_argument если @p timeStep не положителен.
     */
    Model3_7(double coeffA, double coeffB, double timeStep);

    double calculateNext(double input) override;
    void reset() override;
    std::string name() const override { return "Differential equation 3.7"; }
    double timeStep() const override { return dt; }

private:
    double a;
    double b;
    double dt;
};

#endif // MODEL_3_7_H
