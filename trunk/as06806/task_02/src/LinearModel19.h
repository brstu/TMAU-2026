#pragma once

#include "Model.h"

// Модель 1.9 (линейная 3-го порядка):
// y(t+1) = a1*y(t) + a2*y(t-1) + a3*y(t-2) + b1*u(t)
class LinearModel19 : public Model {
private:
    double a1_;
    double a2_;
    double a3_;
    double b1_;

    double y0_;
    double yMinus1Init_;
    double yMinus2Init_;

    double yTau_;
    double yTauMinus1_;
    double yTauMinus2_;

public:
    LinearModel19(
        double a1,
        double a2,
        double a3,
        double b1,
        double y0 = 0.0,
        double yMinus1 = 0.0,
        double yMinus2 = 0.0
    );

    double step(double u) override;
    void reset() override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

    bool isLinear() const override {
        return true;
    }

    std::vector<std::complex<double>> poles() const override;

    double a1() const { return a1_; }
    double a2() const { return a2_; }
    double a3() const { return a3_; }
    double b1() const { return b1_; }
};
