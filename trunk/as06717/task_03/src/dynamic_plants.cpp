#include "feedback_loop.hpp"
#include <fstream>
#include <iomanip>
#include <cmath>

namespace var8_sau {

FeedbackLoopEngine::FeedbackLoopEngine(IDynamicPlant& plant, DiscretePidController& pid) 
    : plant_(plant), pid_(pid) {}

std::vector<Telemetry> FeedbackLoopEngine::runLoop(const EngineOptions& options) {
    plant_.resetState(options.initialOutput);
    pid_.resetMemory();
    std::vector<Telemetry> series;
    int streakCount = 0;

    for (int step = 0; step <= options.maxIterations; ++step) {
        double y = plant_.output();
        double e = options.setpoint - y;
        double u = pid_.evaluate(options.setpoint, y, options.timeStep);
        series.push_back({step, step * options.timeStep, options.setpoint, y, e, u});

        bool shouldStop = false;

        if (options.rule == TerminationRule::FixedIterations && step == options.maxIterations) {
            shouldStop = true;
        } else if (options.rule == TerminationRule::ErrorTolerance) {
            if (std::abs(e) <= options.epsilon) {
                streakCount++;
                shouldStop = (streakCount >= options.confirmTicks);
            } else {
                streakCount = 0;
            }
        }

        if (shouldStop) {
            break;
        }

        plant_.stepForward(u, options.timeStep);
    }
    return series;
}

void FeedbackLoopEngine::saveCsv(const std::string& path, const std::vector<Telemetry>& data) {
    std::ofstream out(path);
    if (!out) throw ModelDomainException("Cannot open file: " + path);
    out << "step,t,w,y,e,u\n" << std::fixed << std::setprecision(6);
    for (const auto& row : data) {
        out << row.step << "," << row.t << "," << row.w << ","
            << row.y << "," << row.e << "," << row.u << "\n";
    }
}

} // namespace var8_sau
