#include "SignalGenerator.h"

#include <cmath>

double SignalGenerator::value(SignalType type, std::size_t tau) {
    switch (type) {
    case SignalType::Step:
        return 1.0;
    case SignalType::Impulse:
        return (tau == 0) ? 1.0 : 0.0;
    case SignalType::Harmonic:
        return std::sin(static_cast<double>(tau));
    }
    return 0.0;
}

std::string SignalGenerator::title(SignalType type) {
    switch (type) {
    case SignalType::Step:
        return "Ступенчатый";
    case SignalType::Impulse:
        return "Импульсный";
    case SignalType::Harmonic:
        return "Гармонический";
    }
    return "Неизвестный";
}
