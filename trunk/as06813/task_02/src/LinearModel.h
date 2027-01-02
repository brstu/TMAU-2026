#ifndef LINEAR_MODEL_H
#define LINEAR_MODEL_H

#include "Model.h"
#include "Input.h"

// Model 1.3: y(k+1) = a1*y(k) + a2*y(k-1) + b*u(k).
class LinearModel : public Model {
private:
    double a1_ = 0.8;
    double a2_ = -0.2;
    double b_ = 0.5;
    double yPrevious_ = 0.0;

public:
    LinearModel() = default;
    LinearModel(double a1, double a2, double b) : a1_(a1), a2_(a2), b_(b) {}

    void readParameters() override { readParameters(std::cin, std::cout); }
    void readParameters(std::istream& input, std::ostream& output) override {
        output << "Коэффициенты модели 1.3 (Enter - значение по умолчанию):\n";
        a1_ = readCoef("a1", a1_, input, output);
        a2_ = readCoef("a2", a2_, input, output);
        b_ = readCoef("b", b_, input, output);
    }

    double nextStep(double u, double) override {
        const double current = getOutput();
        const double next = a1_ * current + a2_ * yPrevious_ + b_ * u;
        yPrevious_ = current;
        setOutput(next);
        return next;
    }

    void reset() override {
        Model::reset();
        yPrevious_ = 0.0;
    }

    double a1() const { return a1_; }
    double a2() const { return a2_; }
    double b() const { return b_; }
    std::string name() const override { return "Линейная модель 1.3"; }
    std::string code() const override { return "1.3"; }
};

#endif
