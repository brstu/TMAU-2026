#pragma once
#include "IPlant.h"
#include <cmath>

/**
 * @brief 
 */
class Model1_1 : public IPlant {
private:
    double a_;
    double b_;
    double y_;
    double y0_;
public:
    explicit Model1_1(double a_val, double b_val, double y0 = 0.0);
    void reset() override;
    double update(double control, double disturbance = 0.0) override;
    double get_output() const override { return y_; }
    std::string get_name() const override { return "Model 1.1 (Linear)"; }
};