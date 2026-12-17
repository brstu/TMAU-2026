#include "SignalGenerator.h"

#include <cmath>
#include <stdexcept>

SignalGenerator::SignalGenerator(SignalType type, double amplitude)
    : type_(type),
      amplitude_(amplitude) {
    if (!std::isfinite(amplitude_)) {
        throw std::invalid_argument("Амплитуда сигнала должна быть конечным числом.");
    }
}

double SignalGenerator::sample(int tau) const {
    if (tau < 0) {
        throw std::invalid_argument("Номер такта tau не может быть отрицательным.");
    }

    switch (type_) {
    case SignalType::Step:
        return amplitude_;
    case SignalType::Impulse:
        return (tau == 0) ? amplitude_ : 0.0;
    case SignalType::Harmonic:
        return amplitude_ * std::sin(static_cast<double>(tau));
    }

    return 0.0;
}

std::string SignalGenerator::csvName() const {
    switch (type_) {
    case SignalType::Step:
        return "Step";
    case SignalType::Impulse:
        return "Impulse";
    case SignalType::Harmonic:
        return "Harmonic";
    }
    return "Unknown";
}

std::string SignalGenerator::displayName() const {
    switch (type_) {
    case SignalType::Step:
        return "Ступенчатое";
    case SignalType::Impulse:
        return "Импульсное";
    case SignalType::Harmonic:
        return "Гармоническое";
    }
    return "Неизвестное";
}
