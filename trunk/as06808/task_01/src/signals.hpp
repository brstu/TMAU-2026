#pragma once

#include <string>

/// Тип тестового воздействия (пункт 10 задания).
enum class Signal {
    Constant,  ///< u(tau) = 1
    Pulse,     ///< u(0) = 1, дальше 0
    Sine       ///< u(tau) = sin(tau)
};

/// Значение сигнала на шаге tau.
double signalAt(Signal signal, int step);

/// Название сигнала для консоли.
std::string signalLabel(Signal signal);
