#pragma once

#include "Model.h"

// Модель 2.1 (нелинейная):
// y(t+1) = a*y(t) - b*y(t-1)^2 + c*u(t) + d*sin(u(t-1))
class NonlinearModel21 : public Model {
private:
    double a_;
    double b_;
    double c_;
    double d_;

    double y0_;
    double yMinus1Init_;
    double uMinus1Init_;

    double yTau_;
    double yTauMinus1_;
    double uTauMinus1_;

public:
    NonlinearModel21(
        double a,
        double b,
        double c,
        double d,
        double y0 = 0.0,
        double yMinus1 = 0.0,
        double uMinus1 = 0.0
    );

    double step(double u) override;
    void reset() override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;
};
