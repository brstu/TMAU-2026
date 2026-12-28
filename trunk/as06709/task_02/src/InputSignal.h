#pragma once

enum class InputSignal {
    Step = 1,
    Impulse = 2,
    Harmonic = 3
};

double generateInput(InputSignal signal, int tau, double stepValue = 1.0);
