#include "InputSignal.h"
#include <cmath>

using namespace std;

InputSignal::InputSignal(Type type, double amplitude)
    : type_(type), amplitude_(amplitude)
{
}

double InputSignal::getValue(int t) const
{
    switch (type_)
    {
        case Type::STEP:
            return amplitude_;
        case Type::IMPULSE:
            if (t == 0)
            {
                return amplitude_;
            }
            else
            {
                return 0.0;
            }
        case Type::HARMONIC:
            return amplitude_ * sin(static_cast<double>(t));
        default:
            return 0.0;
    }
}

string InputSignal::toString() const
{
    switch (type_)
    {
        case Type::STEP:
            return "Step";
        case Type::IMPULSE:
            return "Impulse";
        case Type::HARMONIC:
            return "Harmonic";
        default:
            return "Unknown";
    }
}

InputSignal::Type InputSignal::getType() const
{
    return type_;
}

double InputSignal::getAmplitude() const
{
    return amplitude_;
}

FunctionSignal::FunctionSignal(const std::function<double(int)>& fn)
    : fn_(fn)
{
}

double FunctionSignal::getValue(int t) const
{
    return fn_(t);
}