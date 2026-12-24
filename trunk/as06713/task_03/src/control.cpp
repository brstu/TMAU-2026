/** @file control.cpp @brief Уравнения объекта и дискретного регулятора. */
#include "control.hpp"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <ostream>
#include <stdexcept>

namespace thermal {
Gains preset(Object object) {
    switch (object) {
    case Object::delayed: return {0.5, 0.12, 0.02};
    case Object::logarithmic: return {0.4, 0.8, 0.02};
    case Object::decay: return {1.2, 0.7, 0.04};
    }
    throw std::invalid_argument("Unknown plant");
}
double interval(Object object) { return object == Object::decay ? 0.1 : 1.0; }

Controller::Controller(Gains gains, double dt) : gains_(gains), dt_(dt) {
    if (!std::isfinite(dt) || dt <= 0 || !std::isfinite(gains.kp) ||
        !std::isfinite(gains.ki) || !std::isfinite(gains.kd)) {
        throw std::invalid_argument("Invalid sampling period or gains");
    }
}
double Controller::update(double error) {
    const double change = gains_.kp * (error - previous_) + gains_.ki * dt_ * error
        + gains_.kd / dt_ * (error - 2 * previous_ + older_);
    if (!std::isfinite(change)) throw std::overflow_error("Non-finite PID increment");
    input_ = std::clamp(input_ + change, 0.0, 12.0);
    older_ = previous_;
    previous_ = error;
    return input_;
}
Plant::Plant(Object object, double deviation) : object_(object), y_(deviation) {}
double Plant::advance(double input) {
    switch (object_) {
    case Object::delayed:
        y_ = 0.8*y_ + 0.5*input + 0.2*delayed_;
        delayed_ = last_;
        last_ = input;
        break;
    case Object::logarithmic:
        y_ = 0.7*y_*std::cos(y_) + 0.8*std::log1p(std::abs(input));
        break;
    case Object::decay:
        y_ += interval(object_) * (input - y_*(0.5 + 0.05*y_));
        break;
    default: throw std::invalid_argument("Unknown plant");
    }
    if (!std::isfinite(y_)) throw std::overflow_error("Non-finite temperature");
    return y_;
}
Result run(const Experiment& s) {
    if (!std::isfinite(s.target) || !std::isfinite(s.epsilon) || s.epsilon <= 0 ||
        s.maxSteps < 0 || s.maxSteps > 100000) throw std::invalid_argument("Invalid experiment limits");
    const double dt = interval(s.object);
    Controller controller(s.gains, dt);
    Plant plant(s.object);
    Result result{{}, s.mode == Mode::fixed ? Stop::completed : Stop::limit};
    double temperature = 20.0;
    double applied = 0.0;
    for (int k = 0; k <= s.maxSteps; ++k) {
        const double error = s.target - temperature;
        result.samples.push_back({k, k*dt, temperature, error, applied});
        if (s.mode == Mode::tolerance && std::abs(error) <= s.epsilon) {
            result.stop = Stop::reached;
            break;
        }
        if (k < s.maxSteps) {
            applied = controller.update(error);
            temperature = 20.0 + plant.advance(applied);
        }
    }
    return result;
}
void writeCsv(std::ostream& out, const Experiment& s, const Result& result) {
    out << "k,time,target,temperature,error,input\n" << std::setprecision(15);
    for (const Point& p : result.samples) {
        out << p.k << ',' << p.time << ',' << s.target << ',' << p.temperature
            << ',' << p.error << ',' << p.input << '\n';
    }
    if (!out) throw std::ios_base::failure("CSV write failed");
}
}
