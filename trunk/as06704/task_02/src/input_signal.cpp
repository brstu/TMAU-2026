#include "input_signal.h"

#include <cmath>

namespace {

constexpr double kUnitAmplitude = 1.0;

}

double StepSignal::value(std::size_t) const {
    return kUnitAmplitude;
}

std::string StepSignal::name() const {
    return "Ступенчатый сигнал: u(tau) = 1";
}

double ImpulseSignal::value(std::size_t step) const {
    return step == 0 ? kUnitAmplitude : 0.0;
}

std::string ImpulseSignal::name() const {
    return "Импульсный сигнал: u(0) = 1, далее 0";
}

double HarmonicSignal::value(std::size_t step) const {
    const auto phase = static_cast<double>(step);
    return std::sin(phase);
}

std::string HarmonicSignal::name() const {
    return "Гармонический сигнал: u(tau) = sin(tau)";
}
