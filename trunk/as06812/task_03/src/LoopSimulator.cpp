/**
 * @file LoopSimulator.cpp
 * @brief Реализация симуляции замкнутого контура (режимы А и Б) и экспорта в CSV.
 */

#include "LoopSimulator.h"
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>

using namespace std;

namespace {

// Проверка безопасности пути: только буквы, цифры, точка, подчёркивание, дефис, слэш
// и запрет на ".." для выхода за пределы директории
bool isSafePath(const string& path)
{
    for (char c : path)
    {
        if (!isalnum(static_cast<unsigned char>(c)) &&
            c != '.' && c != '_' && c != '-' && c != '/')
        {
            return false;
        }
    }
    return path.find("..") == string::npos;
}

} // namespace

LoopResult LoopSimulator::run(IPlant& plant, PidRegulator& regulator, double setpoint, const LoopConfig& config) const
{
    plant.resetState();
    regulator.reset();

    LoopResult result;
    int holdCount = 0;

    // Выбор предела числа шагов по режиму
    int limit = config.steps;
    if (config.mode == SimulationMode::UntilSettled)
    {
        limit = config.maxSteps;
    }

    for (int step = 0; step < limit; ++step)
    {
        double output = plant.getState();
        double error = setpoint - output;
        double control = regulator.compute(setpoint, output);

        StepRecord record;
        record.step = step;
        record.time = step * regulator.getSampleTime();
        record.setpoint = setpoint;
        record.output = output;
        record.error = error;
        record.control = control;
        result.records.push_back(record);

        plant.processStep(control);

        // Проверка установления для режима Б
        if (config.mode == SimulationMode::UntilSettled)
        {
            if (fabs(error) <= config.epsilon)
            {
                ++holdCount;
            }
            else
            {
                holdCount = 0;
            }
            if (holdCount >= config.settleHold)
            {
                result.settled = true;
                break;
            }
        }
    }

    result.stepsDone = static_cast<int>(result.records.size());
    return result;
}

// Прогон объекта без регулятора
LoopResult LoopSimulator::runOpenLoop(IPlant& plant, double input, int steps, double sampleTime) const
{
    plant.resetState();

    LoopResult result;
    for (int step = 0; step < steps; ++step)
    {
        StepRecord record;
        record.step = step;
        record.time = step * sampleTime;
        record.setpoint = input;
        record.output = plant.getState();
        record.error = 0.0;
        record.control = input;
        result.records.push_back(record);

        plant.processStep(input);
    }

    result.stepsDone = static_cast<int>(result.records.size());
    return result;
}

// Печать журнала шагов таблицей
void LoopSimulator::printTable(const LoopResult& result) const
{
    cout << "\n--- Результаты симуляции ---\n";
    cout << setw(6) << "Шаг"
         << setw(10) << "t"
         << setw(12) << "w"
         << setw(12) << "y"
         << setw(12) << "e"
         << setw(12) << "u" << "\n";

    for (const auto& record : result.records)
    {
        cout << setw(6) << record.step
             << setw(10) << fixed << setprecision(2) << record.time
             << setw(12) << fixed << setprecision(4) << record.setpoint
             << setw(12) << fixed << setprecision(4) << record.output
             << setw(12) << fixed << setprecision(4) << record.error
             << setw(12) << fixed << setprecision(4) << record.control
             << "\n";
    }
}

bool LoopSimulator::exportCsv(const LoopResult& result, const string& filePath) const
{
    if (!isSafePath(filePath))
    {
        return false;
    }

    // NOSONAR - путь валидирован функцией isSafePath выше
    ofstream out(filePath);
    if (!out)
    {
        return false;
    }

    out << "step,time,setpoint,output,error,control\n";
    out << fixed << setprecision(6);
    for (const auto& record : result.records)
    {
        out << record.step << ","
            << record.time << ","
            << record.setpoint << ","
            << record.output << ","
            << record.error << ","
            << record.control << "\n";
    }
    return true;
}