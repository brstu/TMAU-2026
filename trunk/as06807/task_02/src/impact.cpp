#include "impact.h"

#include <cmath>
#include <stdexcept>

namespace input_signals
{
std::vector<double> makeStep(int count)
{
    return std::vector<double>(static_cast<std::size_t>(count), 1.0);
}

std::vector<double> makeImpulse(int count)
{
    std::vector<double> samples(static_cast<std::size_t>(count), 0.0);
    if (!samples.empty())
        samples.front() = 1.0;
    return samples;
}

std::vector<double> makeHarmonic(int count)
{
    std::vector<double> samples(static_cast<std::size_t>(count));
    for (int index = 0; index < count; ++index)
        samples[static_cast<std::size_t>(index)] =
            std::sin(static_cast<double>(index));
    return samples;
}
} // namespace input_signals

std::vector<double> getInput(int steps, InputType type)
{
    if (steps <= 0)
        throw std::invalid_argument("Number of steps must be positive");

    switch (type)
    {
    case InputType::Step:
        return input_signals::makeStep(steps);
    case InputType::Impulse:
        return input_signals::makeImpulse(steps);
    case InputType::Harmonic:
        return input_signals::makeHarmonic(steps);
    }

    return std::vector<double>(static_cast<std::size_t>(steps), 0.0);
}
