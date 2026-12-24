#pragma once
#include "models.hpp"
#include <functional>
#include <iosfwd>

namespace lab {
enum class Mode { step = 1, impulse, harmonic };
using Signal = std::function<double(int)>;
Signal makeSignal(Mode mode, double level);

struct Sample {
    int k;
    double time, input, output;
};
using Recorder = std::function<void(Sample)>;
bool simulate(const Model& model, int steps, double initial, const Signal& signal,
              const Recorder& record, std::ostream& messages);
int console(std::istream& in, std::ostream& screen, std::ostream& csv);
}
