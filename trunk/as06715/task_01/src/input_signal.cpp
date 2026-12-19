#include "input_signal.h"

#include <cmath>

StepSignal::StepSignal(double value) : level(value) {}
double StepSignal::value(int) const { return level; }
std::string StepSignal::title() const { return "Ступенчатое"; }

double ImpulseSignal::value(int step) const { return step == 0 ? 1.0 : 0.0; }
std::string ImpulseSignal::title() const { return "Импульсное"; }

double HarmonicSignal::value(int step) const { return std::sin(static_cast<double>(step)); }
std::string HarmonicSignal::title() const { return "Гармоническое"; }
