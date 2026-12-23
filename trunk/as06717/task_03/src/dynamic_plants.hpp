#pragma once
#include <stdexcept>
#include <string>

namespace var8_sau {

class ModelDomainException : public std::runtime_error {
public:
    explicit ModelDomainException(const std::string& msg) : std::runtime_error(msg) {}
};

class PidParameterException : public std::runtime_error {
public:
    explicit PidParameterException(const std::string& msg) : std::runtime_error(msg) {}
};

class IDynamicPlant {
public:
    virtual ~IDynamicPlant() = default;
    virtual double step(double u) = 0;
    virtual void reset(double y0) = 0;
    virtual std::string name() const = 0;
};

class Plant8Model1_8 : public IDynamicPlant {
public:
    Plant8Model1_8(double a1, double a2, double b1, double b2);
    double step(double u) override;
    void reset(double y0) override;
    std::string name() const override;
private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;
    double y_prev1_;
    double y_prev2_;
    double u_prev1_;
    double u_prev2_;
};

class Plant8Model2_10 : public IDynamicPlant {
public:
    Plant8Model2_10(double alpha, double beta);
    double step(double u) override;
    void reset(double y0) override;
    std::string name() const override;
private:
    double alpha_;
    double beta_;
    double y_;
};

class Plant8Model3_2 : public IDynamicPlant {
public:
    explicit Plant8Model3_2(double beta);
    double step(double u) override;
    void reset(double y0) override;
    std::string name() const override;
private:
    double beta_;
    double y_;
};

} // namespace var8_sau
