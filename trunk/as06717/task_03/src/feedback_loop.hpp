#pragma once
#include "discrete_pid.hpp"
#include "dynamic_plants.hpp"
#include <vector>
#include <string>

namespace var8_sau {

struct Telemetry {
    int step;
    double t;
    double w;
    double y;
    double e;
    double u;
};

enum class TerminationRule { FixedIterations = 1, ErrorTolerance = 2 };

struct EngineOptions {
    // ИСПРАВЛЕНИЕ: добавлена область видимости TerminationRule::
    TerminationRule rule{TerminationRule::FixedIterations}; 
    double setpoint{50.0};
    double initialOutput{0.0};
    double timeStep{0.1};
    int maxIterations{100};
    double epsilon{0.05};
    int confirmTicks{3};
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