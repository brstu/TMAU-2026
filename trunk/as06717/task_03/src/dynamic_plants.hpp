#pragma once
#include <stdexcept>
#include <string_view>

namespace var8_sau {

class ModelDomainException : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Базовый интерфейс объекта управления
class IDynamicPlant {
public:
    virtual ~IDynamicPlant() = default;
    virtual double stepForward(double u, double dt) = 0;
    virtual double output() const noexcept = 0;
    virtual void resetState(double y0) = 0;
    virtual std::string_view title() const noexcept = 0;
};

// Model 1.8: AR Linear Model
class Plant8Model1_8 final : public IDynamicPlant {
public:
    Plant8Model1_8(double a1, double a2, double b1, double b2, double y0 = 0.0);
    double stepForward(double u, double dt) override;
    double output() const noexcept override;
    void resetState(double y0) override;
    std::string_view title() const noexcept override;
private:
    double a1_, a2_, b1_, b2_;
    double y0_, y1_{0.0};
    double u1_{0.0};
};

// Model 2.10: Tanh Smoothing Model
class Plant8Model2_10 final : public IDynamicPlant {
public:
    Plant8Model2_10(double alpha, double beta, double y0 = 0.0);
    double stepForward(double u, double dt) override;
    double output() const noexcept override;
    void resetState(double y0) override;
    std::string_view title() const noexcept override;
private:
    double alpha_, beta_;
    double y0_;
};

// Model 3.2: Integrator Model
class Plant8Model3_2 final : public IDynamicPlant {
public:
    Plant8Model3_2(double beta, double y0 = 0.0);
    double stepForward(double u, double dt) override;
    double output() const noexcept override;
    void resetState(double y0) override;
    std::string_view title() const noexcept override;
private:
    double beta_;
    double y0_;
};

} // namespace var8_sau