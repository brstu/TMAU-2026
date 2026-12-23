#pragma once
#include <stdexcept>
#include <string>

namespace var8_sau {

class ModelDomainException : public std::runtime_error {
public:
    explicit ModelDomainException(const std::string& msg)
        : std::runtime_error(msg) {}
};

class IDynamicPlant {
public:
    virtual ~IDynamicPlant() = default;
    virtual void resetState(double y0) = 0;
    virtual double output() const = 0;
    virtual void stepForward(double u, double dt) = 0;
    virtual std::string name() const = 0;
};

class Plant8Model1_8 : public IDynamicPlant {
public:
    Plant8Model1_8(double a1, double a2, double b1, double b2);
    void resetState(double y0) override;
    double output() const override;
    void stepForward(double u, double dt) override;
    std::string name() const override;

private:
    double a1_;
    double a2_;
    double b1_;
    double b2_;
    double yPrev1_;
    double yPrev2_;
    double uPrev1_;
    double uPrev2_;
};

class Plant8Model2_10 : public IDynamicPlant {
public:
    Plant8Model2_10(double alpha, double beta);
    void resetState(double y0) override;
    double output() const override;
    void stepForward(double u, double dt) override;
    std::string name() const override;

private:
    double alpha_;
    double beta_;
    double y_;
};

class Plant8Model3_2 : public IDynamicPlant {
public:
    explicit Plant8Model3_2(double beta);
    void resetState(double y0) override;
    double output() const override;
    void stepForward(double u, double dt) override;
    std::string name() const override;

private:
    double beta_;
    double y_;
};

} // namespace var8_sau
