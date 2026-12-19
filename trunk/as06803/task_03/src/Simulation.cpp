#include "Simulation.h"
#include <cmath>
#include <iterator>
#include <stdexcept>
#include <fstream>
#include <iomanip>
#include <locale>

SetpointSchedule::SetpointSchedule(double initial) {
    if (!std::isfinite(initial)) {
        throw std::invalid_argument("Invalid initial target");
    }
    targets.emplace(0, initial);
}

void SetpointSchedule::addChange(int step, double target) {
    if (step <= 0 || !std::isfinite(target)) {
        throw std::invalid_argument("Invalid target or step");
    }
    if (!targets.emplace(step, target).second) {
        throw std::invalid_argument("Duplicate step");
    }
}

double SetpointSchedule::at(int step) const {
    if (step < 0 || targets.empty()) {
        throw std::invalid_argument("No target for this step");
    }
    return std::prev(targets.upper_bound(step))->second;
}

int SetpointSchedule::lastChange() const {
    return targets.empty() ? 0 : targets.rbegin()->first;
}

ToleranceMonitor::ToleranceMonitor(double tolerance, int requiredSteps)
    : limit(tolerance), required(requiredSteps) {
    if (!std::isfinite(limit) || limit <= 0.0 || required <= 0) {
        throw std::invalid_argument("Invalid tolerance monitor settings");
    }
}

bool ToleranceMonitor::observe(double error) {
    if (!std::isfinite(error) || std::abs(error) > limit) {
        count = 0;
    } else if (count < required) {
        ++count;
    }
    return count == required;
}

std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config) {
    return runPIDSimulation(model, controller, config, SetpointSchedule(config.setpoint));
}

std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config,
    const SetpointSchedule& schedule) {
    if (config.deltaT <= 0.0 || config.steps <= 0 || config.maxSteps <= 0 ||
        config.tolerance <= 0.0 || config.stableSteps <= 0) {
        throw std::invalid_argument("Некорректные параметры моделирования.");
    }


    std::vector<SimulationPoint> points;
    const int limit = config.mode == SimulationMode::FixedSteps
        ? config.steps : config.maxSteps;
    const int finalChange = schedule.lastChange();
    if (finalChange > limit) {
        throw std::invalid_argument("Schedule exceeds simulation horizon");
    }
    ToleranceMonitor monitor(config.tolerance, config.stableSteps);
    controller.reset();
    points.reserve(static_cast<std::size_t>(limit) + 1);

    double yCurrent = config.initialValue;
    double yPrevious = config.initialValue;
    double uPrevious = 0.0;
    const double initialTarget = schedule.at(0);
    points.push_back({0, initialTarget, yCurrent,
                      initialTarget - yCurrent, 0.0});

    for (int tau = 0; tau < limit; ++tau) {
        const double target = schedule.at(tau + 1);
        const double control = controller.calculate(
            target, yCurrent, config.deltaT);
        const double yNext = model.nextStep(
            yCurrent, yPrevious, control, uPrevious, config.deltaT);

        yPrevious = yCurrent;
        yCurrent = yNext;
        uPrevious = control;
        const double error = target - yCurrent;
        points.push_back({tau + 1, target, yCurrent, error, control});

        if (config.mode == SimulationMode::UntilTolerance &&
            tau + 1 >= finalChange && monitor.observe(error)) {
            break;
        }
    }

    return points;
}

bool savePIDCsv(const std::vector<SimulationPoint>& points,
                const std::string& modelName, const std::string& fileName) {
    std::ofstream file(fileName.c_str(), std::ios::binary);
    if (!file) return false;

    file << "\xEF\xBB\xBF";
    file.imbue(std::locale::classic());
    file << "model,tau,setpoint,y_tau,error,u_tau\n" << std::setprecision(12);
    for (const auto& point : points) {
        file << '"' << modelName << "\"," << point.tau << ','
             << point.setpoint << ',' << point.output << ','
             << point.error << ',' << point.control << '\n';
    }
    return static_cast<bool>(file);
}
