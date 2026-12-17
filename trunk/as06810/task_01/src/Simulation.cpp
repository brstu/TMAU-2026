#include "Simulation.h"

#include <cmath>
#include <stdexcept>

namespace lab01 {

RunResult simulate(ProcessModel& model, const std::string& modelTag,
                   const std::string& modelTitle, SignalKind signal,
                   std::size_t steps) {
    if (steps == 0 || steps > kMaxSteps) {
        throw std::invalid_argument("Number of steps must be between 1 and 1000.");
    }

    model.reset();
    RunResult result;
    result.modelTag = modelTag;
    result.modelTitle = modelTitle;
    result.signalTag = signalTag(signal);
    result.signalTitle = signalTitle(signal);
    result.samples.reserve(steps);

    for (std::size_t step = 0; step < steps; ++step) {
        const double input = signalValue(signal, step);
        const double output = model.advance(input);
        if (!std::isfinite(output)) {
            throw std::overflow_error("Model output is not finite.");
        }
        result.samples.push_back({step, input, output});
    }

    return result;
}

Statistics summarize(const RunResult& result) {
    if (result.samples.empty()) {
        throw std::invalid_argument("Cannot summarize an empty trajectory.");
    }

    Statistics summary;
    summary.samples = result.samples.size();
    summary.minOutput = result.samples.front().output;
    summary.maxOutput = result.samples.front().output;
    for (const auto& sample : result.samples) {
        if (sample.output < summary.minOutput) summary.minOutput = sample.output;
        if (sample.output > summary.maxOutput) summary.maxOutput = sample.output;
    }
    summary.finalOutput = result.samples.back().output;
    return summary;
}

} // namespace lab01
