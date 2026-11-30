#pragma once

#include "Model.h"
#include <string>
#include <vector>

// dy/dt = a·y³ + b·u
// Численное решение методом Эйлера:
// y_{τ+1} = y_τ + Δt·(a·y_τ³ + b·u_τ)
class Model_3_6 : public Model
{
public:
    Model_3_6(double a_val, double b_val, double dt_val);

    double processStep(double u) override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;
    std::vector<double> characteristicCoefficients() const override;
    void setInitialState(const std::vector<double>& init) override;
    double getState() const override;

    double getA() const;
    double getB() const;
    double getDt() const;

private:
    double a;
    double b;
    double dt;
    double y = 0.0;
};