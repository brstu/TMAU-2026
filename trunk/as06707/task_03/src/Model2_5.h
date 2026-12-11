#pragma once
#include "IPlant.h"
#include <cmath>

class Model2_5 : public IPlant {
private:
    double a;
    double b;
    double y;
public:
    explicit Model2_5(double a_val, double b_val, double y0 = 0.0);
    double update(double u) override;
    void reset(double start_val) override;
    double get_output() const override { return y; }
    std::string get_name() const override { return "Model 2.5 (Nonlinear)"; }
};