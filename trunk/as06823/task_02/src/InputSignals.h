#pragma once

#include <cmath>
#include <stdexcept>
#include <string_view>

enum class InputSignal {
    Step,
    Impulse,
    Harmonic
};

inline double inputValue(InputSignal signal, int tau) {
    if (tau < 0) {
        throw std::invalid_argument(
            "Индекс tau не может быть отрицательным."
        );
    }

    switch (signal) {
    case InputSignal::Step:
        return 1.0;

    case InputSignal::Impulse:
        return tau == 0 ? 1.0 : 0.0;

    case InputSignal::Harmonic:
        return std::sin(static_cast<double>(tau));
    }

    throw std::invalid_argument(
        "Неизвестный тип входного воздействия."
    );
}

inline std::string_view signalId(InputSignal signal) {
    switch (signal) {
    case InputSignal::Step: return "step";
    case InputSignal::Impulse: return "impulse";
    case InputSignal::Harmonic: return "harmonic";
    }

    throw std::invalid_argument("Неизвестный сигнал.");
}

inline std::string_view signalName(InputSignal signal) {
    switch (signal) {
    case InputSignal::Step: return "Ступенчатое";
    case InputSignal::Impulse: return "Импульсное";
    case InputSignal::Harmonic: return "Гармоническое";
    }

    throw std::invalid_argument("Неизвестный сигнал.");
}