#include "SimulationEngine.h"
#include <stdexcept>
#include <cmath>

SimulationEngine::SimulationEngine(IPlant& plant, PIDController& pid, double dt)
    : plant_(plant), pid_(pid), dt_(dt), step_(0), y_(plant.get_output()) {
    if (dt_ <= 0.0) {
        throw std::invalid_argument("SimulationEngine: dt must be > 0");
    }
}

SimStep SimulationEngine::do_step(double setpoint, double disturbance) {
    // Ошибка до шага используется регулятором.
    const double u = pid_.compute(setpoint, y_);

    // Объект делает шаг с учётом возмущения.
    y_ = plant_.update(u, disturbance);

    // Ошибка после шага — для таблицы, CSV и остановки в Режиме Б.
    const double e_after = setpoint - y_;

    SimStep s{step_, static_cast<double>(step_) * dt_,
              setpoint, e_after, u, y_, disturbance};
    ++step_;
    return s;
}

void SimulationEngine::reset_engine() {
    plant_.reset();
    pid_.reset();
    step_ = 0;
    y_ = plant_.get_output();
}

std::vector<SimStep> SimulationEngine::run_mode_a(double w, int n,
                                                  double disturbance) {
    std::vector<SimStep> hist;
    hist.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        hist.push_back(do_step(w, disturbance));
    }
    return hist;
}

std::vector<SimStep> SimulationEngine::run_mode_b(double w, double eps,
                                                  int max_steps,
                                                  double disturbance,
                                                  int stable_samples) {
    std::vector<SimStep> hist;
    hist.reserve(static_cast<std::size_t>(max_steps));

    int stable = 0;
    for (int i = 0; i < max_steps; ++i) {
        const SimStep s = do_step(w, disturbance);
        hist.push_back(s);

        if (std::abs(s.e) < eps) {
            ++stable;
        } else {
            stable = 0;
        }

        if (stable >= stable_samples) {
            break;
        }
    }
    return hist;
}

std::vector<SimStep> SimulationEngine::run_open_loop(IPlant& plant,
                                                     double u_const,
                                                     int n,
                                                     double dt,
                                                     double disturbance) {
    plant.reset();
    std::vector<SimStep> hist;
    hist.reserve(static_cast<std::size_t>(n));

    for (int i = 0; i < n; ++i) {
        const double y = plant.update(u_const, disturbance);
        hist.push_back(SimStep{i, static_cast<double>(i) * dt,
                               u_const, 0.0, u_const, y, disturbance});
    }
    return hist;
}