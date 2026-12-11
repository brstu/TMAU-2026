#pragma once
#include "IPlant.h"
#include <cmath>

/**
 * @brief Нелинейная модель 2.5 (Вариант 11): y[k+1] = a*y[k] + b*sign(u)*(1-exp(-|u|)).
 */
class Model2_5 : public IPlant {
private:
    double a, b;
    double y;
public:
    Model2_5(double a_val, double b_val, double y0 = 0.0);
    double update(double u) override;
    void reset(double start_val) override;
    double get_output() const override { return y; }
    std::string get_name() const override { return "Model 2.5 (Nonlinear)"; }
};