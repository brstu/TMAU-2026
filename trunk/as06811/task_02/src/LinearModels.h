#pragma once

#include "ModelBase.h"

// Модель 1.10 (вариант 10): y(t+1) = a1*y(t) + b1*u(t) + b2*u(t-2).
class Model1_10 final : public ControlModel {
public:
    Model1_10(double a1, double b1, double b2);

    double nextValue(double u) override;
    void reset() override;

    std::string title() const override { return "Модель 1.10"; }
    std::string csvName() const override { return "Model 1.10"; }
    std::string formula() const override;

    bool supportsStabilityCheck() const override { return true; }
    std::vector<std::complex<double>> characteristicRoots() const override;

    double a1() const { return a1_; }
    double b1() const { return b1_; }
    double b2() const { return b2_; }

private:
    double a1_;
    double b1_;
    double b2_;
    double y_ = 0.0;
    double uPrev1_ = 0.0;
    double uPrev2_ = 0.0;
};

// Базовая линейная модель 1.1: y(t+1) = a*y(t) + b*u(t).
class Model1_1 final : public ControlModel {
public:
    Model1_1(double a, double b);

    double nextValue(double u) override;
    void reset() override;

    std::string title() const override { return "Модель 1.1"; }
    std::string csvName() const override { return "Model 1.1"; }
    std::string formula() const override;

    bool supportsStabilityCheck() const override { return true; }
    std::vector<std::complex<double>> characteristicRoots() const override;

    double a() const { return a_; }
    double b() const { return b_; }

private:
    double a_;
    double b_;
    double y_ = 0.0;
};
