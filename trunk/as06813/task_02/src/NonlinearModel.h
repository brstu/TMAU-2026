#ifndef NONLINEAR_MODEL_H
#define NONLINEAR_MODEL_H

#include "Input.h"
#include "Model.h"

// Model 2.7: relay element with hysteresis.
class NonlinearModel : public Model {
private:
    double a_ = 0.7;
    double b_ = 0.5;
    double epsilon_ = 0.2;

    double relay(double u) const {
        if (u > epsilon_ || (u >= -epsilon_ && getOutput() > 0.0)) return 1.0;
        return -1.0;
    }

public:
    NonlinearModel() = default;
    NonlinearModel(double a, double b, double epsilon)
        : a_(a), b_(b), epsilon_(epsilon) {}

    void readParameters() override { readParameters(std::cin, std::cout); }
    void readParameters(std::istream& input, std::ostream& output) override {
        output << "Коэффициенты модели 2.7 (Enter - значение по умолчанию):\n";
        a_ = readCoef("a", a_, input, output);
        b_ = readCoef("b", b_, input, output);
        epsilon_ = readCoef("epsilon", epsilon_, 0.0, 1000.0, input, output);
    }

    double nextStep(double u, double) override {
        const double next = a_ * getOutput() + b_ * relay(u);
        setOutput(next);
        return next;
    }

    double a() const { return a_; }
    double b() const { return b_; }
    double epsilon() const { return epsilon_; }
    std::string name() const override { return "Нелинейная модель 2.7"; }
    std::string code() const override { return "2.7"; }
};

#endif
