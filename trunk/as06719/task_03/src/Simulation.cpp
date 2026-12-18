#include "Simulation.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>

SimMetrics computeMetrics(const std::vector<SimRow>& rows, double dt) {
    SimMetrics m;
    if (rows.empty()) return m;

    const double w = rows.front().w;
    const double absW = std::fabs(w);
    const double band = 0.02 * absW;

    // Перерегулирование: максимальный заход за w в сторону движения
    if (absW > 1e-12) {
        const double dir = (w > 0.0) ? 1.0 : -1.0;
        double peak = rows.front().y * dir;
        for (const SimRow& r : rows) peak = std::max(peak, r.y * dir);
        m.overshootPercent = std::max(0.0, (peak - absW) / absW * 100.0);
    }

    // Время переходного процесса: после последнего выхода из коридора
    int lastOutside = -1;
    for (const SimRow& r : rows) {
        if (std::fabs(r.e) > band) lastOutside = r.step;
    }
    if (lastOutside < rows.back().step) {
        m.settlingStep = lastOutside + 1;
        m.settlingTime = m.settlingStep * dt;
    }

    m.finalError = std::fabs(rows.back().e);
    return m;
}

SimResult runSimulation(Model& plant, PidController& pid, const SimConfig& config) {
    const double dt = plant.timeStep();
    if (std::fabs(pid.params().dt - dt) > 1e-12) {
        throw std::invalid_argument("runSimulation: PID dt differs from plant time step");
    }
    if (config.mode == SimMode::FixedSteps && config.steps < 1) {
        throw std::invalid_argument("runSimulation: steps must be >= 1");
    }
    if (config.mode == SimMode::UntilSettled &&
        (config.epsilon < 0.0 || config.holdSteps < 1 || config.maxSteps < 1)) {
        throw std::invalid_argument("runSimulation: invalid epsilon/hold/max settings");
    }

    plant.reset();
    pid.reset();

    SimResult result;
    double y = plant.getY();
    int inBand = 0;

    for (int k = 0;; ++k) {
        const double e = config.setpoint - y;
        const double u = pid.compute(e);
        result.rows.push_back({k, k * dt, config.setpoint, y, e, u});

        if (config.mode == SimMode::FixedSteps) {
            if (k + 1 >= config.steps) { result.finished = true; break; }
        } else {
            inBand = (std::fabs(e) <= config.epsilon) ? inBand + 1 : 0;
            if (inBand >= config.holdSteps) { result.finished = true; break; }
            if (k + 1 >= config.maxSteps) break;
        }

        y = plant.calculateNext(u);
    }

    result.metrics = computeMetrics(result.rows, dt);
    return result;
}

void printTable(std::ostream& out, const SimResult& result) {
    // Столбцы разделены символом табуляции (3 знака после запятой, чтобы
    // значения до 999.999 попадали в одну позицию табуляции и колонки не «плыли»)
    out << "Step\tt\tw\ty\te\tu\n";
    out << std::fixed << std::setprecision(3);
    for (const SimRow& r : result.rows) {
        out << r.step << '\t' << r.t << '\t' << r.w << '\t'
            << r.y << '\t' << r.e << '\t' << r.u << '\n';
    }
}

void printSummary(std::ostream& out, const SimResult& result) {
    const SimMetrics& m = result.metrics;
    out << std::fixed << std::setprecision(4);
    out << "Steps simulated   : " << result.rows.size() << '\n';
    out << "Stop condition met: " << (result.finished ? "yes" : "no") << '\n';
    out << "Overshoot, %      : " << std::setprecision(2) << m.overshootPercent << '\n';
    if (m.settlingStep >= 0) {
        out << "Settling step     : " << m.settlingStep << " (t = "
            << std::setprecision(2) << m.settlingTime << ")\n";
    } else {
        out << "Settling step     : not settled\n";
    }
    out << "Final |error|     : " << std::setprecision(4) << m.finalError << '\n';
}

bool writeCsv(const std::string& path, const SimResult& result) {
    std::ofstream file(path);
    if (!file.is_open()) return false;
    file << "step,t,w,y,e,u\n" << std::fixed << std::setprecision(6);
    for (const SimRow& r : result.rows) {
        file << r.step << ',' << r.t << ',' << r.w << ','
             << r.y << ',' << r.e << ',' << r.u << '\n';
    }
    return true;
}
