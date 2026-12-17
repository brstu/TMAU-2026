#include "Excitation.h"

#include <cmath>

namespace lab01 {

double signalValue(SignalKind kind, std::size_t step) {
    switch (kind) {
        case SignalKind::Step:
            return 1.0;
        case SignalKind::Impulse:
            return step == 0 ? 1.0 : 0.0;
        case SignalKind::Harmonic:
            return std::sin(static_cast<double>(step));
        default:
            return 0.0;
    }
}

const char* signalTag(SignalKind kind) {
    switch (kind) {
        case SignalKind::Step: return "step";
        case SignalKind::Impulse: return "impulse";
        case SignalKind::Harmonic: return "harmonic";
        default: return "unknown";
    }
}

const char* signalTitle(SignalKind kind) {
    switch (kind) {
        case SignalKind::Step: return "Step";
        case SignalKind::Impulse: return "Impulse";
        case SignalKind::Harmonic: return "Harmonic";
        default: return "Unknown";
    }
}

} // namespace lab01
