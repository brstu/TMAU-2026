#pragma once
#include "IPlant.h"
#include <cmath>

/**
 * @brief
 */
class Model3_9 : public IPlant {
private:
    double b_;
    double dt_;
    double y_;
    double y0_;
public:
    explicit Model3_9(double b_val, double dt_val = 1.0, double y0 = 0.0);
    void reset() override;
    double update(double control, double disturbance = 0.0) override;
    double get_output() const override { return y_; }
    std::string get_name() const override { return "Model 3.9 (Diff Eq)"; }
};