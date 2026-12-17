#pragma once

#include "Model.h"
#include <string>
#include <vector>

// y_{τ+1} = a·y_τ·cos(y_τ) + b·ln(1 + |u_τ|)
class Model_2_4 : public Model
{
public:
    Model_2_4(double a_val, double b_val);

    double processStep(double u) override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;
    std::vector<double> characteristicCoefficients() const override;
    void setInitialState(const std::vector<double>& init) override;
    double getState() const override;

    double getA() const;
    double getB() const;

private:
    double a;
    double b;
    double y = 0.0;
};