#pragma once
#include "IPlant.h"
#include <cmath>

/**
 * @brief Модель 3.9 (Вариант 11): dy/dt = b*tanh(u). (Метод Эйлера).
 */
class Model3_9 : public IPlant {
private:
    double b;
    double y;
public:
    Model3_9(double b_val, double y0 = 0.0);
    double update(double u) override;
    void reset(double start_val) override;
    double get_output() const override { return y; }
    std::string get_name() const override { return "Model 3.9 (Diff Eq)"; }
};