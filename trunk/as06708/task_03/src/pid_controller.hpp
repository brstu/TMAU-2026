/**
 * @file pid_controller.hpp
 * @brief Discrete PID controller with actuator limits and anti-windup.
 *
 * The controller implements the positional discrete PID law
 * @f[
 *   u_k = K_p e_k + K_i \Delta t \sum_{i=0}^{k} e_i
 *         + \frac{K_d}{\Delta t}(e_k - e_{k-1}),
 * @f]
 * where @f$e_k = w_k - y_k@f$ is the regulation error, @f$\Delta t@f$ is the
 * sampling period and @f$w_k@f$ is the setpoint.  The integral is frozen when
 * the actuator is saturated and the error continues to push the output beyond
 * its physical limit (conditional integration anti-windup).
 */
#pragma once

#include <string>

namespace tmau {

/**
 * @brief Configuration of a discrete PID controller.
 *
 * All gains use the standard physical notation:
 * - @c kp has no units;
 * - @c ki is measured in 1/s;
 * - @c kd is measured in seconds.
 */
struct PidConfig {
    double kp = 1.0;          ///< Proportional gain @f$K_p@f$.
    double ki = 0.0;          ///< Integral gain @f$K_i@f$, 1/s.
    double kd = 0.0;          ///< Derivative gain @f$K_d@f$, s.
    double dt = 0.1;          ///< Sampling period @f$T_0@f$, s.
    double uMin = 0.0;        ///< Lower actuator limit @f$u_{\min}@f$.
    double uMax = 10.0;       ///< Upper actuator limit @f$u_{\max}@f$.
    bool antiWindup = true;   ///< Enable conditional integration anti-windup.
};

/**
 * @brief Terms of the PID law calculated during the last update.
 *
 * The fields are useful for logging and for plotting the contribution of
 * every channel to the total control signal.
 */
struct PidTerms {
    double proportional = 0.0; ///< Proportional term @f$K_p e_k@f$.
    double integral = 0.0;     ///< Accumulated integral term @f$K_i \Delta t \sum e_i@f$.
    double derivative = 0.0;   ///< Derivative term @f$\frac{K_d}{\Delta t}(e_k-e_{k-1})@f$.
    double output = 0.0;       ///< Limited control signal @f$u_k@f$.
    bool saturated = false;    ///< True when the controller output limit was reached.
    bool plantSaturated = false; ///< True when the downstream plant input limit was reached.
};

/**
 * @brief Discrete PID controller.
 *
 * The class stores only the integral accumulator and the previous error, so
 * the memory consumption does not depend on the simulation length.  A new
 * controller starts with zero integral and zero previous error; therefore the
 * first derivative term is deliberately set to zero to avoid a derivative
 * kick when the setpoint changes abruptly.
 *
 * Example:
 * @code
 * tmau::PidConfig cfg;
 * cfg.kp = 2.0;
 * cfg.ki = 0.3;
 * cfg.kd = 0.05;
 * cfg.dt = 0.1;
 * cfg.uMin = 0.0;
 * cfg.uMax = 10.0;
 * tmau::PidController pid(cfg);
 * double u = pid.update(1.0 - y);
 * @endcode
 */
class PidController {
public:
    /**
     * @brief Construct a controller with the given configuration.
     * @param config Controller gains and actuator limits.
     * @throws std::invalid_argument if the configuration is invalid.
     */
    explicit PidController(const PidConfig& config = PidConfig{});

    /**
     * @brief Calculate the next control signal.
     * @param error Current regulation error @f$e_k = w_k - y_k@f$.
     * @return Limited control signal @f$u_k \in [u_{\min}, u_{\max}]@f$.
     * @throws std::invalid_argument if @p error is not a finite number.
     */
    double update(double error);

    /**
     * @brief Calculate the next control signal with a downstream saturation.
     *
     * Some plant models (for example, the non-linear model with @c sat(u))
     * limit the control signal after the controller.  The extra limits are
     * used by the anti-windup logic, so the integral is frozen when the
     * plant input is saturated even if the controller output itself is still
     * inside @f$[u_{\min}, u_{\max}]@f$.
     *
     * The returned value is clamped only to the controller limits; the
     * downstream limits are reported through @c PidTerms::plantSaturated.
     *
     * @param error Current regulation error @f$e_k = w_k - y_k@f$.
     * @param actuatorMin Lower plant input limit.
     * @param actuatorMax Upper plant input limit.
     * @return Control signal limited by the controller output range.
     * @throws std::invalid_argument if @p error is not finite, the limits are
     *         NaN, the lower limit exceeds the upper one, or the controller
     *         and plant ranges do not overlap.
     */
    double update(double error, double actuatorMin, double actuatorMax);

    /**
     * @brief Reset the internal state (integral and previous error).
     *
     * The configuration is preserved.  Call this method before a new
     * independent simulation run.
     */
    void reset();

    /**
     * @brief Replace the controller configuration and reset the state.
     * @param config New gains and limits.
     * @throws std::invalid_argument if the configuration is invalid.
     */
    void setConfig(const PidConfig& config);

    /// @return Current immutable configuration.
    const PidConfig& config() const noexcept { return config_; }

    /// @return Terms calculated during the last call to update().
    const PidTerms& terms() const noexcept { return terms_; }

    /// @return Current integral accumulator (already multiplied by @c ki).
    double integral() const noexcept { return integral_; }

    /// @return Last calculated control signal.
    double output() const noexcept { return terms_.output; }

private:
    /**
     * @brief Check that gains, sampling period and limits are physically valid.
     * @throws std::invalid_argument on invalid values.
     */
    static void validate(const PidConfig& config);

    PidConfig config_;          ///< Active configuration.
    double integral_ = 0.0;     ///< Integral accumulator.
    double previousError_ = 0.0;///< Previous regulation error @f$e_{k-1}@f$.
    bool hasPreviousError_ = false; ///< Derivative history availability flag.
    PidTerms terms_{};          ///< Last calculated terms.
};

} // namespace tmau
