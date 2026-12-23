#ifndef DISCRETE_INTEGRATOR_H
#define DISCRETE_INTEGRATOR_H

#include "Model.h"
#include "Input.h"

/** @brief Модель 1.4: y(k+1)=a*y(k)+b*(u(k)-u(k-1)). */
class DiscreteIntegrator : public Model {
    double a = 0.6;
    double b = 1.0;
    double uPrev = 0.0; ///< Предыдущее входное воздействие.
public:
    DiscreteIntegrator() = default;
    DiscreteIntegrator(double aCoef, double bCoef) : a(aCoef), b(bCoef) {}
    /** @brief Сохраняет формулу объекта из ЛР №1 без изменений. */
    double step(double u) override {
        double next = a * output() + b * (u - uPrev);
        uPrev = u;
        setOutput(next);
        return next;
    }

    void reset() override {
        setOutput(0.0);
        uPrev = 0.0;
    }
    void readParameters(std::istream& in, std::ostream& out) override {
        out << "Параметры модели 1.4 (Enter — по умолчанию):\n";
        a = readCoef("a",a,in,out);
        b = readCoef("b",b,in,out);
    }
    double coefficientA() const { return a; }
    std::unique_ptr<Model> clone() const override { return std::make_unique<DiscreteIntegrator>(*this); }
    std::string name() const override { return "Линейная модель 1.4"; }
    std::string code() const override { return "1.4"; }
};
#endif
