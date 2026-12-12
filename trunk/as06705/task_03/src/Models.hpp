#pragma once
#include "IPlant.hpp"

class ThirdOrderLinear final : public IPlant {
public:
    ThirdOrderLinear(double a1=0.4, double a2=0.2, double a3=0.1, double b=0.2);
    void reset() override;
    double step(double control, double disturbance=0.0) override;
    std::string name() const override;
private:
    double a1_, a2_, a3_, b_;
    double y0_=0.0, y1_=0.0, y2_=0.0;
};

class LogisticMap final : public IPlant {
public:
    LogisticMap(double a=2.0, double b=0.08, double c=0.01, double initial=0.0);
    void reset() override;
    double step(double control, double disturbance=0.0) override;
    std::string name() const override;
private:
    double a_, b_, c_, initial_, current_=0.0, previous_=0.0;
};

class OffsetODE final : public IPlant {
public:
    OffsetODE(double a=1.0, double b=0.0, double dt=0.01, double initial=0.0);
    void reset() override;
    double step(double control, double disturbance=0.0) override;
    std::string name() const override;
private:
    double a_, b_, dt_, initial_, y_=0.0;
};