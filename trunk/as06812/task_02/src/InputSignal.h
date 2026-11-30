#pragma once

#include "Model.h"
#include <string>
#include <functional>

class InputSignal : public ISignalSource
{
public:
    enum class Type
    {
        STEP,
        IMPULSE,
        HARMONIC
    };

    explicit InputSignal(Type type, double amplitude = 1.0);

    double getValue(int t) const override;
    std::string toString() const;
    Type getType() const;
    double getAmplitude() const;

private:
    Type type_;
    double amplitude_;
};

class FunctionSignal : public ISignalSource
{
public:
    using Callback = std::function<double(int)>;

    explicit FunctionSignal(const Callback& fn);
    double getValue(int t) const override;

private:
    Callback fn_;
};