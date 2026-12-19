#ifndef INPUT_SIGNAL_H
#define INPUT_SIGNAL_H

#include <string>

class InputSignal {
public:
    virtual ~InputSignal() = default;
    virtual double value(int step) const = 0;
    virtual std::string title() const = 0;
};

class StepSignal : public InputSignal {
private:
    double level;
public:
    explicit StepSignal(double level);
    double value(int step) const override;
    std::string title() const override;
};

class ImpulseSignal : public InputSignal {
public:
    double value(int step) const override;
    std::string title() const override;
};

class HarmonicSignal : public InputSignal {
public:
    double value(int step) const override;
    std::string title() const override;
};

#endif
