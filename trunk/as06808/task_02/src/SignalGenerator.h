#pragma once

#include <cstddef>
#include <string>

/// Тип тестового входного сигнала.
enum class SignalType {
    Step = 1,      ///< Ступенчатый: u(tau) = 1
    Impulse = 2,   ///< Импульсный: u(0) = 1, u(tau > 0) = 0
    Harmonic = 3   ///< Гармонический: u(tau) = sin(tau)
};

/// Генератор детерминированных тестовых воздействий.
class SignalGenerator {
public:
    /// Значение сигнала в момент tau.
    static double value(SignalType type, std::size_t tau);

    /// Человекочитаемое название сигнала.
    static std::string title(SignalType type);
};
