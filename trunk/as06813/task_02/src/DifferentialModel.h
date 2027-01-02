#ifndef DIFFERENTIAL_MODEL_H
#define DIFFERENTIAL_MODEL_H

#include "Input.h"
#include "Model.h"

// Model 3.1: dy/dt = -a*y, integrated with explicit Euler method.
class DifferentialModel : public Model {
private:
    double a_ = 0.5;
    double dt_ = 0.1;

public:
    DifferentialModel() = default;
    DifferentialModel(double a, double dt) : a_(a), dt_(dt) {}

    void readParameters() override { readParameters(std::cin, std::cout); }
    void readParameters(std::istream& input, std::ostream& output) override {
        output << "Коэффициенты модели 3.1 (Enter - значение по умолчанию):\n";
        a_ = readCoef("a", a_, input, output);
        dt_ = readCoef("dt", dt_, 0.0001, 100.0, input, output);
    }

    double nextStep(double, double step) override {
        const double current = getOutput();
        const double next = current + step * (-a_ * current);
        setOutput(next);
        return next;
    }

    void reset() override { setOutput(1.0); }
    double timeStep() const override { return dt_; }
    double a() const { return a_; }
    std::string name() const override { return "Дифференциальная модель 3.1"; }
    std::string code() const override { return "3.1"; }
};

#endif
