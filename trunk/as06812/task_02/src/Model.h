#pragma once

#include <string>
#include <vector>

class ISignalSource
{
public:
    virtual ~ISignalSource() = default;
    virtual double getValue(int t) const = 0;
};

class Model
{
public:
    virtual ~Model() = default;

    virtual double processStep(double u) = 0;
    virtual void resetState() = 0;
    virtual std::string getName() const = 0;
    virtual std::string getEquation() const = 0;
    virtual std::vector<double> characteristicCoefficients() const = 0;
    virtual void setInitialState(const std::vector<double>& init) = 0;
    virtual double getState() const = 0;
};