#ifndef TASK02_IMPACT_HPP
#define TASK02_IMPACT_HPP

#include <vector>

#include "InputType.h"

namespace input_signals
{
[[nodiscard]] std::vector<double> makeStep(int count);
[[nodiscard]] std::vector<double> makeImpulse(int count);
[[nodiscard]] std::vector<double> makeHarmonic(int count);
} // namespace input_signals

// Формирует входную последовательность выбранного вида.
// Для неположительного числа шагов выбрасывает std::invalid_argument.
std::vector<double> getInput(int steps, InputType type);

#endif // TASK02_IMPACT_HPP
