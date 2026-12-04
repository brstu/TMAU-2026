#pragma once

#include <string>

enum class SignalType {
    Step = 1,
    Impulse = 2,
    Harmonic = 3
};

// Интерфейс источника входного воздействия для поддержки подмены (Google Mock).
class ISignalSource {
public:
    virtual ~ISignalSource() = default;
    virtual double sample(int tau) const = 0;
};

// Генератор стандартных воздействий: ступенчатого, импульсного и гармонического.
class SignalGenerator final : public ISignalSource {
private:
    SignalType type_;
    double amplitude_;

public:
    explicit SignalGenerator(SignalType type, double amplitude = 1.0);

    double sample(int tau) const override;

    SignalType type() const { return type_; }
    double amplitude() const { return amplitude_; }
    std::string csvName() const;
    std::string displayName() const;
};
