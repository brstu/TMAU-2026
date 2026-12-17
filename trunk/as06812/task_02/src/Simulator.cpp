#include "Simulator.h"
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

Simulator::Simulator(int steps_val)
    : steps(steps_val)
{
}

SimulationResult Simulator::run(Model& model, const ISignalSource& signal) const
{
    model.resetState();

    SimulationResult result;
    result.steps = steps;
    result.inputs.reserve(static_cast<size_t>(steps));
    result.outputs.reserve(static_cast<size_t>(steps));

    for (int t = 0; t < steps; ++t)
    {
        double u = signal.getValue(t);
        double y = model.processStep(u);
        result.inputs.push_back(u);
        result.outputs.push_back(y);
    }

    return result;
}

void Simulator::printTable(const SimulationResult& result) const
{
    cout << "\n--- Данные симуляции ---\n";
    cout << setw(6)  << "Шаг"
         << setw(14) << "u(t)"
         << setw(16) << "y(t)" << "\n";

    for (int t = 0; t < result.steps; ++t)
    {
        cout << setw(6)  << t
             << setw(14) << fixed << setprecision(4) << result.inputs[t]
             << setw(16) << fixed << setprecision(4) << result.outputs[t]
             << "\n";
    }
}

void Simulator::exportCSV(const SimulationResult& result,
                          const string& filePath) const
{
    ofstream out(filePath);
    if (!out)
    {
        cerr << "[Ошибка] Не удалось открыть " << filePath << "\n";
        return;
    }

    out << "step,u,y\n";
    for (int t = 0; t < result.steps; ++t)
    {
        out << t << "," << result.inputs[t] << "," << result.outputs[t] << "\n";
    }
}

int Simulator::getSteps() const
{
    return steps;
}