#pragma once
#include <string>
#include <vector>
#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"

namespace var8_sau {

enum class TerminationRule {
    FixedIterations,
    ErrorTolerance
};

struct EngineOptions {
    double setpoint = 1.0;
    double initialOutput = 0.0;
    double timeStep = 0.01;
    int maxIterations = 1000;
    TerminationRule rule = TerminationRule::FixedIterations;
    double epsilon = 1e-3;
    int confirmTicks = 5;
};

struct Telemetry {
    int step;
    double t;
    double w;
    double y;
    double e;
    double u;
};

class FeedbackLoopEngine {
public:
    FeedbackLoopEngine(IDynamicPlant& plant, DiscretePidController& pid);
    std::vector<Telemetry> runLoop(const EngineOptions& options);
    static void saveCsv(const std::string& path, const std::vector<Telemetry>& data);

private:
    IDynamicPlant& plant_;
    DiscretePidController& pid_;
};

} // namespace var8_sau
