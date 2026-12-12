/**
 * @file Simulation.cpp
 * @brief Реализация замкнутого контура управления.
 */

#include "Simulation.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "DiffEqModel.h"
#include "LinearModel.h"
#include "NonLinearModel.h"

PlantParams defaultParams(PlantType type) {
    PlantParams params;
    switch (type) {
    case PlantType::Linear14:
        params.a = 0.98;
        params.a1 = 0.0;
        params.a2 = 0.0;
        params.b = 0.1;
        break;
    case PlantType::NonLinear26:
        params.a = 0.0;
        params.a1 = 0.02;
        params.a2 = 0.1;
        params.b = 0.2;
        break;
    case PlantType::DiffEq38:
        params.a = 0.0;
        params.a1 = 1.0;
        params.a2 = 0.05;
        params.b = 1.0;
        break;
    }
    return params;
}

std::unique_ptr<Model> makePlant(PlantType type, const PlantParams& params,
                                 double y0, double dt) {
    switch (type) {
    case PlantType::Linear14:
        return std::make_unique<LinearModel>(params.a, params.b, y0, dt);
    case PlantType::NonLinear26:
        return std::make_unique<NonLinearModel>(params.a1, params.a2, params.b, y0, dt);
    case PlantType::DiffEq38:
        return std::make_unique<DiffEqModel>(params.a1, params.a2, params.b, y0, dt);
    }
    throw std::invalid_argument("unknown plant type");
}

Simulation::Simulation(PlantType type_, const PlantParams& params_, PID& pid_,
                       double w_, double y0_, double dt_)
    : type(type_), params(params_), pid(pid_), w(w_), y0(y0_), dt(dt_) {
    if (!std::isfinite(w) || !std::isfinite(y0) || !std::isfinite(dt) || dt <= 0.0) {
        throw std::invalid_argument("simulation settings must be finite and dt > 0");
    }
}

Record Simulation::makeRecord(int k, double y, double yOpen, double u) const {
    return {k, static_cast<double>(k) * dt, w, w - y, u, y, yOpen};
}

SimResult Simulation::runFixedSteps(int n) {
    if (n < 0) {
        throw std::invalid_argument("number of steps must be >= 0");
    }

    SimResult result;
    result.rows.reserve(static_cast<std::size_t>(n) + 1);

    const auto plant = makePlant(type, params, y0, dt);
    const auto openPlant = makePlant(type, params, y0, dt);
    pid.reset();

    double y = y0;
    double yOpen = y0;

    for (int k = 0; k <= n; ++k) {
        const double u = pid.compute(w, y);
        result.rows.push_back(makeRecord(k, y, yOpen, u));

        if (k == n) {
            break; // ровно n обновлений объекта
        }

        plant->step(u);
        y = plant->getY();
        openPlant->step(w);
        yOpen = openPlant->getY();
    }
    return result;
}

SimResult Simulation::runUntilSteady(double eps, int maxSteps, int hold) {
    if (!std::isfinite(eps) || eps <= 0.0) {
        throw std::invalid_argument("eps must be finite and > 0");
    }
    if (maxSteps < 0 || hold < 1) {
        throw std::invalid_argument("maxSteps must be >= 0 and hold must be >= 1");
    }

    SimResult result;

    const auto plant = makePlant(type, params, y0, dt);
    const auto openPlant = makePlant(type, params, y0, dt);
    pid.reset();

    double y = y0;
    double yOpen = y0;
    int inside = 0;

    for (int k = 0; k <= maxSteps; ++k) {
        const double e = w - y;
        const double u = pid.compute(w, y);
        result.rows.push_back(makeRecord(k, y, yOpen, u));

        inside = (std::fabs(e) < eps) ? inside + 1 : 0;
        if (inside >= hold) {
            result.steady = true;
            break;
        }

        plant->step(u);
        y = plant->getY();
        openPlant->step(w);
        yOpen = openPlant->getY();
    }
    return result;
}

void printTable(const std::vector<Record>& rows, std::ostream& out) {
    out << std::setw(6) << "k"
        << std::setw(10) << "t"
        << std::setw(12) << "w"
        << std::setw(14) << "e"
        << std::setw(14) << "u"
        << std::setw(14) << "y"
        << std::setw(14) << "y_open" << '\n';
    out << std::string(84, '-') << '\n';

    out << std::fixed;
    for (const Record& r : rows) {
        out << std::setw(6) << r.k
            << std::setw(10) << std::setprecision(2) << r.t
            << std::setw(12) << std::setprecision(4) << r.w
            << std::setw(14) << std::setprecision(4) << r.e
            << std::setw(14) << std::setprecision(4) << r.u
            << std::setw(14) << std::setprecision(4) << r.y
            << std::setw(14) << std::setprecision(4) << r.yOpen << '\n';
    }
    out.unsetf(std::ios::fixed);
}

bool saveCsv(const std::vector<Record>& rows, const std::string& path) {
    std::ofstream file(path);
    if (!file) {
        return false;
    }

    file << "k,t,w,e,u,y,y_open\n";
    file << std::setprecision(10);
    for (const Record& r : rows) {
        file << r.k << ',' << r.t << ',' << r.w << ',' << r.e << ','
             << r.u << ',' << r.y << ',' << r.yOpen << '\n';
    }
    return static_cast<bool>(file);
}
