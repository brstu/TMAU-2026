#pragma once

#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

class InputSignal {
public:
    virtual ~InputSignal() = default;
    virtual double value(int tau) const = 0;
    virtual std::string name() const = 0;
    virtual std::string fileSuffix() const = 0;
};

class StepInput : public InputSignal {
private:
    double constantValue;
public:
    explicit StepInput(double value) : constantValue(value) {}
    double value(int) const override { return constantValue; }
    std::string name() const override { return "Ступенчатое воздействие"; }
    std::string fileSuffix() const override { return "step"; }
};

class ImpulseInput : public InputSignal {
public:
    double value(int tau) const override { return tau == 0 ? 1.0 : 0.0; }
    std::string name() const override { return "Импульсное воздействие"; }
    std::string fileSuffix() const override { return "impulse"; }
};

class HarmonicInput : public InputSignal {
public:
    double value(int tau) const override { return std::sin(static_cast<double>(tau)); }
    std::string name() const override { return "Гармоническое воздействие"; }
    std::string fileSuffix() const override { return "harmonic"; }
};

class Model {
protected:
    double previousOutput = 0.0;
    double currentOutput = 0.0;

    virtual double calculateNext(int tau, double input, double dt) = 0;
    virtual void resetInternal() {}

public:
    virtual ~Model() = default;
    virtual std::string name() const = 0;

    void initialize(double yMinusOne, double yZero) {
        previousOutput = yMinusOne;
        currentOutput = yZero;
        resetInternal();
    }

    double advance(int tau, double input, double dt) {
        double nextOutput = calculateNext(tau, input, dt);
        if (!std::isfinite(nextOutput)) {
            throw std::overflow_error("Получено слишком большое или неопределённое значение y.");
        }
        previousOutput = currentOutput;
        currentOutput = nextOutput;
        return currentOutput;
    }
};

// Model 1.4: y(t+1) = a*y(t) + b*(u(t) - u(t-1))
class Model14 : public Model {
private:
    double a;
    double b;
    double previousInput = 0.0;

protected:
    double calculateNext(int, double input, double) override {
        double result = a * currentOutput + b * (input - previousInput);
        previousInput = input;
        return result;
    }

    void resetInternal() override {
        previousInput = 0.0;
    }

public:
    Model14(double aValue, double bValue) : a(aValue), b(bValue) {}
    std::string name() const override {
        return "Model 1.4 — дискретный интегратор с потерями";
    }
    double coefficientA() const { return a; }
};

// Model 2.6: y(t+1) = a1*y(t)^3 - a2*y(t-1) + b*u(t)^2
class Model26 : public Model {
private:
    double a1;
    double a2;
    double b;

protected:
    double calculateNext(int, double input, double) override {
        return a1 * currentOutput * currentOutput * currentOutput
             - a2 * previousOutput
             + b * input * input;
    }

public:
    Model26(double a1Value, double a2Value, double bValue)
        : a1(a1Value), a2(a2Value), b(bValue) {}

    std::string name() const override {
        return "Model 2.6 — асимметричная полиномиальная модель";
    }
};

// Model 3.8: dy/dt = -a1*y - a2*y^2 + b*u; explicit Euler
class Model38 : public Model {
private:
    double a1;
    double a2;
    double b;

protected:
    double calculateNext(int, double input, double dt) override {
        double derivative = -a1 * currentOutput
                          - a2 * currentOutput * currentOutput
                          + b * input;
        return currentOutput + dt * derivative;
    }

public:
    Model38(double a1Value, double a2Value, double bValue)
        : a1(a1Value), a2(a2Value), b(bValue) {}

    std::string name() const override {
        return "Model 3.8 — линейно-квадратичное затухание";
    }
};

struct Row {
    int tau;
    double input;
    double output;
};

std::vector<Row> simulate(
    Model& model,
    const InputSignal& signal,
    int n,
    double dt,
    double yMinusOne,
    double yZero
);