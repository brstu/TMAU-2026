#pragma once

#include "Model.h"
#include <string>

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
    using Function = double (*)(int);

    explicit FunctionSignal(Function fn);
    double getValue(int t) const override;

private:
    Function fn_;
};