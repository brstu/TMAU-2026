#pragma once
#include <string>

class IPlant {
public:
    virtual ~IPlant() = default;
    virtual void reset() = 0;
    virtual double step(double control, double disturbance = 0.0) = 0;
    virtual std::string name() const = 0;
};
