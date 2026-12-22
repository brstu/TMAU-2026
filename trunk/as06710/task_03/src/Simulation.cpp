/**
 * @file Simulation.cpp
 * @brief Реализация замкнутого контура управления.
 */

#include "Simulation.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "Model_1_1.h"
#include "Model_2_3.h"
#include "Model_3_5.h"
#include "Signal.h"

std::unique_ptr<Model> makePlant(PlantType type, const PlantParams& params)
{
    switch (type)
    {
    case PlantType::Linear_1_1:   return std::make_unique<Model1_1>(params.a, params.b);
    case PlantType::Deadzone_2_3: return std::make_unique<Model2_3>(params.a, params.b, params.delta);
    case PlantType::Diff_3_5:     return std::make_unique<Model3_5>(params.b);
    }
    throw std::invalid_argument("unknown plant type");
}

Simulation::Simulation(const Model& plant, PID& pid, double w, double y0, double dt)
    : plant(plant), pid(pid), w(w), y0(y0), dt(dt)
{
}

Record Simulation::makeRecord(int k, double y, double yOpen, double u) const
{
    return {k, k * dt, w, w - y, u, y, yOpen};
}

SimResult Simulation::runFixedSteps(int n)
{
    SimResult result;
    result.rows.reserve(static_cast<std::size_t>(n) + 1);
    pid.reset();

    double y = y0;
    double yOpen = y0;

    for (int k = 0; k <= n; ++k)
    {
        const double u = pid.compute(w, y);
        const double uOpen = getInput(SignalType::Step, k, w);
        result.rows.push_back(makeRecord(k, y, yOpen, u));

        y = plant.calculateNext(y, u, dt);
        yOpen = plant.calculateNext(yOpen, uOpen, dt);
    }
    return result;
}

SimResult Simulation::runUntilSteady(double eps, int maxSteps, int hold)
{
    SimResult result;
    pid.reset();

    double y = y0;
    double yOpen = y0;
    int inside = 0;

    for (int k = 0; k <= maxSteps; ++k)
    {
        const double e = w - y;
        const double u = pid.compute(w, y);
        const double uOpen = getInput(SignalType::Step, k, w);
        result.rows.push_back(makeRecord(k, y, yOpen, u));

        inside = (std::fabs(e) < eps) ? inside + 1 : 0;
        if (inside >= hold)
        {
            result.steady = true;
            break;
        }

        y = plant.calculateNext(y, u, dt);
        yOpen = plant.calculateNext(yOpen, uOpen, dt);
    }
    return result;
}

void printTable(const std::vector<Record>& rows, std::ostream& out)
{
    out << std::setw(6) << "k"
        << std::setw(10) << "t"
        << std::setw(12) << "w"
        << std::setw(14) << "e"
        << std::setw(14) << "u"
        << std::setw(14) << "y"
        << std::setw(14) << "y_open" << '\n';
    out << std::string(84, '-') << '\n';

    out << std::fixed;
    for (const Record& r : rows)
    {
        out << std::setw(6) << r.k
            << std::setw(10) << std::setprecision(2) << r.t
            << std::setw(12) << std::setprecision(4) << r.w
            << std::setw(14) << r.e
            << std::setw(14) << r.u
            << std::setw(14) << r.y
            << std::setw(14) << r.yOpen << '\n';
    }
    out.unsetf(std::ios::fixed);
}

bool saveCsv(const std::vector<Record>& rows, const std::string& path)
{
    std::ofstream file(path);
    if (!file)
        return false;

    file << "k,t,w,e,u,y,y_open\n";
    file << std::setprecision(10);
    for (const Record& r : rows)
        file << r.k << ',' << r.t << ',' << r.w << ',' << r.e << ','
             << r.u << ',' << r.y << ',' << r.yOpen << '\n';
    return static_cast<bool>(file);
}