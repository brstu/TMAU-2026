#ifndef LOGISTIC_MODEL_H
#define LOGISTIC_MODEL_H

#include "Model.h"
#include "Input.h"
#include <cmath>

/** @brief Модель 2.8: y(k+1)=a*y(k)*(1-y(k))+b*u(k)+c*sin(y(k-1)*u(k)). */
class LogisticModel : public Model {
    double a = 2.5;
    double b = 0.3;
    double c = 0.2;
    double yPrev = 0.0; ///< Выход объекта на предыдущем такте.
public:
    LogisticModel() = default;
    LogisticModel(double aCoef, double bCoef, double cCoef) : a(aCoef), b(bCoef), c(cCoef) {}
    /** @brief Вычисляет следующий отсчёт исходного нелинейного объекта. */
    double step(double u) override {
        double current = output();
        double next = a * current * (1.0 - current) + b * u + c * std::sin(yPrev * u);
        yPrev = current;
        setOutput(next);
        return next;
    }
    void reset() override {
        setOutput(0.0);
        yPrev = 0.0;
    }
    void readParameters(std::istream& in, std::ostream& out) override {
        out << "Параметры модели 2.8 (Enter — по умолчанию):\n";
        a = readCoef("a",a,in,out);
        b = readCoef("b",b,in,out);
        c = readCoef("c",c,in,out);
    }
    std::unique_ptr<Model> clone() const override { return std::make_unique<LogisticModel>(*this); }
    std::string name() const override { return "Нелинейная модель 2.8"; }
    std::string code() const override { return "2.8"; }
};
#endif
