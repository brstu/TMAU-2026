#pragma once

#include "Model.h"

// Модель 2.2 (нелинейность типа «насыщение»):
// y(t+1) = a*y(t) + b*sat(u(t)), sat(u) = clamp(u, Umin, Umax)
class NonlinearModel22 : public Model {
private:
    double a_;
    double b_;
    double uMin_;
    double uMax_;
    double y0_;
    double yTau_;

public:
    NonlinearModel22(
        double a,
        double b,
        double uMin,
        double uMax,
        double y0 = 0.0
    );

    double step(double u) override;
    void reset() override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

    double saturate(double u) const;
    double uMin() const { return uMin_; }
    double uMax() const { return uMax_; }
};
