#pragma once
#include <stdexcept>

namespace var8_sau {

class PidParameterException : public std::runtime_error {
public:
    explicit PidParameterException(const std::string& msg)
        : std::runtime_error(msg) {}
};

struct RegulatorCoeffs {
    double kp = 1.0;
    double ki = 0.0;
    double kd = 0.0;
    double minOut = -10.0;
    double maxOut = 10.0;
};

class DiscretePidController {
public:
    explicit DiscretePidController(const RegulatorCoeffs& coeffs);
    double evaluate(double setpoint, double measurement, double dt);
    void resetMemory() noexcept;
    double lastSignal() const noexcept;

private:
    RegulatorCoeffs coeffs_;
    double storedU_ = 0.0;
    double prevErr1_ = 0.0;
    double prevErr2_ = 0.0;
    bool started_ = false;
};

} // namespace var8_sau
