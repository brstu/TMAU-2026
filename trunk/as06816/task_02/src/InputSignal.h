#pragma once
#include <cmath>
// Входное воздействие на шаге tau
inline double inputSignal(int type, int tau) {
    switch (type) {
    case 1:  return 1.0;                                // ступенчатое
    case 2:  return tau == 0 ? 1.0 : 0.0;               // импульсное
    case 3:  return std::sin(static_cast<double>(tau)); // гармоническое
    default: return 0.0;
    }
}

