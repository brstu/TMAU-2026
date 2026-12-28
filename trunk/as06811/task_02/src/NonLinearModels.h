#pragma once

#include "ModelBase.h"

// Модель 2.2 (вариант 10): нелинейное насыщение исполнительного органа.
class Model2_2 final : public ControlModel {
public:
    Model2_2(double a, double b, double uMin, double uMax);

    double nextValue(double u) override;
    void reset() override;

    std::string title() const override { return "Модель 2.2"; }
    std::string csvName() const override { return "Model 2.2"; }
    std::string formula() const override;

    double clampInput(double u) const;
    double a() const { return a_; }
    double b() const { return b_; }
    double uMin() const { return uMin_; }
    double uMax() const { return uMax_; }

private:
    double a_;
    double b_;
    double uMin_;
    double uMax_;
    double y_ = 0.0;
};

// Модель 2.3: нелинейность типа «зона нечувствительности» с порогом delta >= 0.
class Model2_3 final : public ControlModel {
public:
    Model2_3(double a, double b, double delta);

    double nextValue(double u) override;
    void reset() override;

    std::string title() const override { return "Модель 2.3"; }
    std::string csvName() const override { return "Model 2.3"; }
    std::string formula() const override;

    double applyDeadZone(double u) const;
    double a() const { return a_; }
    double b() const { return b_; }
    double delta() const { return delta_; }

private:
    double a_;
    double b_;
    double delta_;
    double y_ = 0.0;
};
