#ifndef APPLICATION_H
#define APPLICATION_H

#include <array>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "DifferentialModel.h"
#include "Input.h"
#include "InputSignal.h"
#include "LinearModel.h"
#include "NonlinearModel.h"
#include "Simulation.h"
#include "StabilityAnalyzer.h"

using SimulationWriter = std::function<bool(const std::string&, const std::vector<SimulationPoint>&)>;
using PlotLauncher = std::function<int(const std::string&)>;

inline bool writeSimulationCsv(const std::string& filename,
                               const std::vector<SimulationPoint>& points) {
    std::ofstream out(filename);
    if (!out) return false;
    out << "k;t;u;y\n";
    for (const auto& point : points)
        out << point.k << ';' << point.t << ';' << point.u << ';' << point.y << '\n';
    return static_cast<bool>(out);
}

inline int runApplication(std::istream& input, std::ostream& output,
                          const SimulationWriter& writer,
                          const PlotLauncher& plotLauncher = {}) {
    std::vector<std::unique_ptr<Model>> models;
    models.push_back(std::make_unique<LinearModel>());
    models.push_back(std::make_unique<NonlinearModel>());
    models.push_back(std::make_unique<DifferentialModel>());

    StepSignal step;
    ImpulseSignal impulse;
    HarmonicSignal harmonic;
    const std::array<const InputSignal*, 3> signals{&step, &impulse, &harmonic};
    const std::array<std::string, 3> signalNames{"step", "impulse", "harmonic"};

    output << "Моделирование объектов управления — лабораторная работа №2\n";
    int again = 1;
    try {
        while (again == 1) {
            const int n = readInt("\nВведите количество шагов n (1-5000): ", 1, 5000, input, output);
            for (std::size_t i = 0; i < models.size(); ++i)
                output << '[' << i + 1 << "] " << models[i]->name() << '\n';
            const int modelNumber = readInt("Номер модели: ", 1, 3, input, output);
            Model& model = *models[static_cast<std::size_t>(modelNumber - 1)];
            model.readParameters(input, output);

            if (modelNumber == 1) {
                const auto* linear = dynamic_cast<const LinearModel*>(&model);
                const auto stability = StabilityAnalyzer::analyzeSecondOrder(linear->a1(), linear->a2());
                output << stability.message << '\n';
            }

            output << "\nВходное воздействие:\n[1] ступенчатое\n[2] импульсное\n[3] гармоническое\n";
            const int signalNumber = readInt("Номер воздействия: ", 1, 3, input, output);
            const auto points = runSimulation(model, *signals[static_cast<std::size_t>(signalNumber - 1)],
                                              static_cast<std::size_t>(n));
            const std::string filename = "result_" + model.code() + "_" +
                                          signalNames[static_cast<std::size_t>(signalNumber - 1)] + ".csv";
            if (!writer || !writer(filename, points)) {
                output << "Не удалось записать файл " << filename << '\n';
            } else {
                output << "Расчёт закончен, данные записаны в " << filename << '\n';
            }
            if (plotLauncher && plotLauncher(filename) != 0)
                output << "plot.py не запустился (нужны Python и matplotlib)\n";
            again = readInt("\nПовторить расчёт? 1 - да, 0 - нет: ", 0, 1, input, output);
        }
    } catch (const InputEnded&) {
        output << "\nВвод завершён.\n";
    }
    return 0;
}

#endif
