#pragma once

#include "Model.h"
#include <queue>
#include <string>
#include <vector>

// y_{τ+1} = a·y_τ + b·u_{τ-k}
class Model_1_2 : public Model
{
public:
    Model_1_2(double a_val, double b_val, int k_val);

    double processStep(double u) override;
    void resetState() override;
    std::string getName() const override;
    std::string getEquation() const override;
    std::vector<double> characteristicCoefficients() const override;
    void setInitialState(const std::vector<double>& init) override;
    double getState() const override;

    double getA() const;
    double getB() const;
    int getK() const;

private:
    double a;
    double b;
    int k;
    double y = 0.0;
    std::queue<double> u_history;
};