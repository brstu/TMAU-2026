#include "InputSignal.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>

namespace {

[[noreturn]] void throwUnknownKind() {
    throw std::invalid_argument("Неизвестный тип входного воздействия");
}

}  // namespace

double inputValue(InputKind kind, int tau, double amplitude) {
    switch (kind) {
        case InputKind::Step: return amplitude;
        case InputKind::Impulse: return tau == 0 ? 1.0 : 0.0;
        case InputKind::Harmonic: return std::sin(static_cast<double>(tau));
    }
    throwUnknownKind();
}

std::string inputLabel(InputKind kind) {
    switch (kind) {
        case InputKind::Step: return "Ступенчатое воздействие";
        case InputKind::Impulse: return "Импульсное воздействие";
        case InputKind::Harmonic: return "Гармоническое воздействие";
    }
    throwUnknownKind();
}

std::string inputTag(InputKind kind) {
    switch (kind) {
        case InputKind::Step: return "step";
        case InputKind::Impulse: return "impulse";
        case InputKind::Harmonic: return "harmonic";
    }
    throwUnknownKind();
}

std::vector<double> buildInput(InputKind kind, int steps, double amplitude) {
    if (steps < 0) throw std::invalid_argument("Число шагов симуляции не может быть отрицательным");
    std::vector<double> input(static_cast<std::size_t>(steps) + 1);
    for (int tau = 0; tau <= steps; ++tau) {
        input[static_cast<std::size_t>(tau)] = inputValue(kind, tau, amplitude);
    }
    return input;
}
