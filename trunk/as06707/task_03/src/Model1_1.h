#pragma once
#include "IPlant.h"
#include <cmath>

/**
 * @brief Линейная модель 1.1 (Вариант 11): y[k+1] = a*y[k] + b*u[k].
 */
class Model1_1 : public IPlant {
private:
    double a, b;
    double y;
public:
    Model1_1(double a_val, double b_val, double y0 = 0.0);
    double update(double u) override;
    void reset(double start_val) override;
    double get_output() const override { return y; }
    std::string get_name() const override { return "Model 1.1 (Linear)"; }
};