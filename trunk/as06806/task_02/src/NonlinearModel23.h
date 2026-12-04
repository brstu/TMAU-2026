#pragma once

#include "Model.h"

// Модель 2.3 (нелинейность «зона нечувствительности»):
// y(t+1) = a*y(t) + b*deadzone(u(t))
class NonlinearModel23 : public Model {
private:
    double a_;
    double b_;
    double delta_;
    double y0_;
    double yTau_;

public:
    NonlinearModel23(
        double a,
        double b,
        double delta,
        double y0 = 0.0
    );

    double step(double u) override;
    void reset() override;

    std::string name() const override;
    std::string csvName() const override;
    std::string equation() const override;

    double deadzone(double u) const;
    double delta() const { return delta_; }
};
