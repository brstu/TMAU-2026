/**
 * @file simulation.hpp
 * @brief Closed-loop simulation engine with two user-selectable stopping modes.
 *
 * The engine connects a plant @c IModel with a @ref tmau::PidController and
 * stores a complete sample of every simulation step.  Two modes are
 * supported:
 *
 * - **Mode A (fixed steps):** exactly @c SimulationConfig::steps samples are
 *   calculated.
 * - **Mode B (until steady state):** the simulation stops after the absolute
 *   regulation error has stayed below @c SimulationConfig::epsilon for
 *   @c SimulationConfig::steadyWindow consecutive samples, or after
 *   @c SimulationConfig::maxSteps samples (safety limit).
 */
#pragma once

#include <cstddef>
#include <vector>

#include "model.hpp"
#include "pid_controller.hpp"

namespace tmau {

/**
 * @brief Simulation stopping mode.
 */
enum class SimulationMode {
    FixedSteps = 1, ///< Mode A: fixed number of samples.
    UntilSteady = 2 ///< Mode B: stop when |e| <= epsilon.
};

/**
 * @brief Simulation parameters.
 */
struct SimulationConfig {
    SimulationMode mode = SimulationMode::FixedSteps; ///< Selected mode.
    std::size_t steps = 200;          ///< Number of samples for Mode A.
    double epsilon = 0.01;            ///< Allowed absolute error for Mode B.
    std::size_t maxSteps = 5000;      ///< Safety limit for Mode B.
    std::size_t steadyWindow = 5;     ///< Consecutive samples inside epsilon.
    double setpoint = 1.0;            ///< Desired output temperature @f$w@f$.
    double dt = 0.1;                  ///< Sampling period @f$T_0@f$, s.
    double initialY = 0.0;            ///< Initial plant output @f$y_0@f$.
    double initialU = 0.0;            ///< Initial control signal @f$u_{-1}@f$.
    bool usePlantInputLimits = false; ///< Enable downstream plant input saturation.
    double plantInputMin = 0.0;       ///< Lower plant input limit (for anti-windup).
    double plantInputMax = 0.0;       ///< Upper plant input limit (for anti-windup).
};

/**
 * @brief One row of the simulation log.
 */
struct SimulationSample {
    std::size_t step = 0;   ///< Discrete step index @f$k@f$.
    double time = 0.0;      ///< Continuous time @f$k \Delta t@f$, s.
    double setpoint = 0.0;  ///< Setpoint @f$w_k@f$.
    double y = 0.0;         ///< Plant output @f$y_k@f$.
    double error = 0.0;     ///< Regulation error @f$e_k = w_k - y_k@f$.
    double u = 0.0;         ///< Limited control signal @f$u_k@f$.
    double p = 0.0;         ///< Proportional term.
    double i = 0.0;         ///< Integral term.
    double d = 0.0;         ///< Derivative term.
    bool saturated = false; ///< True if the controller or plant input limit was reached.
};

/**
 * @brief Complete result of a simulation run.
 */
struct SimulationResult {
    std::vector<SimulationSample> samples; ///< Simulation log.
    SimulationMode mode = SimulationMode::FixedSteps; ///< Used mode.
    bool steadyReached = false; ///< True if Mode B reached the steady state.
    bool diverged = false; ///< True if a non-finite plant output stopped the run.
    std::size_t stepsExecuted = 0; ///< Number of produced samples.
    double finalError = 0.0; ///< Error at the last produced sample.
};

/**
 * @brief Integral quality metrics calculated from a simulation result.
 */
struct SimulationMetrics {
    double maxAbsError = 0.0;      ///< Maximum |e|.
    double overshootPercent = 0.0; ///< Overshoot relative to the setpoint, %.
    double settlingTime = 0.0;     ///< Settling time (2% band), s; -1 if never.
    double steadyStateError = 0.0; ///< Mean absolute error of the last 10 %.
    double iae = 0.0;              ///< Integral absolute error, K*s.
    double ise = 0.0;              ///< Integral squared error, K^2*s.
};

/**
 * @brief Run a closed-loop simulation.
 *
 * The controller is reset at the beginning of every run.  The plant is
 * represented by the interface from laboratory work No. 1 and is not modified.
 *
 * If the plant produces a non-finite output, the loop is interrupted
 * gracefully: the already collected samples are returned and
 * @c SimulationResult::diverged is set to @c true.
 *
 * @param plant Plant model (not null).
 * @param controller PID controller; its state is reset before the run.
 * @param config Simulation parameters.
 * @return Simulation log and stopping information.
 * @throws std::invalid_argument if the configuration is invalid.
 */
SimulationResult runSimulation(IModel& plant, PidController& controller,
                               const SimulationConfig& config);

/**
 * @brief Calculate quality metrics for a simulation result.
 * @param result Simulation log.
 * @param dt Sampling period, s.
 * @param tolerance Relative settling tolerance (0.02 means 2 %).
 * @return Calculated metrics.  For an empty log all metrics are zero and
 *         @c settlingTime is -1.
 */
SimulationMetrics computeMetrics(const SimulationResult& result, double dt,
                                 double tolerance = 0.02);

/**
 * @brief Get the human-readable Russian name of a simulation mode.
 * @param mode Simulation mode.
 * @return Mode name for console output.
 */
const char* simulationModeName(SimulationMode mode) noexcept;

} // namespace tmau
