#ifndef INPUT_SIGNAL_H
#define INPUT_SIGNAL_H

#include <cmath>
#include <cstddef>

class InputSignal {
public:
    virtual ~InputSignal() = default;
    virtual double valueAt(std::size_t k) const = 0;
};

class StepSignal final : public InputSignal {
public:
    double valueAt(std::size_t) const override { return 1.0; }
};

class ImpulseSignal final : public InputSignal {
public:
    double valueAt(std::size_t k) const override { return k == 0 ? 1.0 : 0.0; }
};

class HarmonicSignal final : public InputSignal {
public:
    double valueAt(std::size_t k) const override { return std::sin(static_cast<double>(k)); }
};

#endif
