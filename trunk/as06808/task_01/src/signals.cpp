#include "signals.hpp"

#include <cmath>

double signalAt(Signal signal, int step) {
    switch (signal) {
    case Signal::Constant:
        return 1.0;
    case Signal::Pulse:
        return step == 0 ? 1.0 : 0.0;
    case Signal::Sine:
        return std::sin(static_cast<double>(step));
    }
    return 0.0;
}

std::string signalLabel(Signal signal) {
    switch (signal) {
    case Signal::Constant:
        return "Постоянный";
    case Signal::Pulse:
        return "Импульсный";
    case Signal::Sine:
        return "Гармонический";
    }
    return "Неизвестный";
}
