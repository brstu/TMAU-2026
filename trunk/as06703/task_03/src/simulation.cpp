#include "simulation.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>

std::vector<SimulationRecord> runClosedLoop(
    const Model& model,
    PIDController& pid,
    const SimulationRequest& request
) {
    pid.reset();

    std::vector<SimulationRecord> rows;

    double yCurrent = request.initialY;
    double yPrevious = request.initialY;
    double uPrevious = 0.0;

    const int limit = (request.mode == SimulationMode::FixedSteps)
        ? request.fixedSteps
        : request.maxSteps;

    bool finished = false;

    for (int k = 0; k <= limit && !finished; ++k) {
        const double error = request.setpoint - yCurrent;

        rows.push_back({
            k,
            k * request.dt,
            request.setpoint,
            error,
            0.0,
            yCurrent
        });

        if (request.mode == SimulationMode::UntilError &&
            std::fabs(error) <= request.epsilon && k > 0) {
            rows.back().control = uPrevious;
            finished = true;
        }
        else if (k == limit) {
            rows.back().control = uPrevious;
        }
        else {
            const double uCurrent = pid.compute(
                request.setpoint,
                yCurrent
            );

            rows.back().control = uCurrent;

            const double yNext = model.nextStep(
                yCurrent,
                yPrevious,
                uCurrent,
                uPrevious,
                request.dt
            );

            if (!std::isfinite(yNext)) {
                finished = true;
            }
            else {
                yPrevious = yCurrent;
                yCurrent = yNext;
                uPrevious = uCurrent;
            }
        }
    }

    return rows;
}

void printTable(const std::vector<SimulationRecord>& rows) {
    std::cout << "\n+-------+----------+------------+------------+------------+------------+\n";
    std::cout << "| step  |   time   |  setpoint  |   error    |  control   |   output   |\n";
    std::cout << "+-------+----------+------------+------------+------------+------------+\n";
    std::cout << std::fixed << std::setprecision(4);

    for (const auto& r : rows) {
        std::cout << "| " << std::setw(5) << r.step
            << " | " << std::setw(8) << r.time
            << " | " << std::setw(10) << r.setpoint
            << " | " << std::setw(10) << r.error
            << " | " << std::setw(10) << r.control
            << " | " << std::setw(10) << r.output << " |\n";
    }

    std::cout << "+-------+----------+------------+------------+------------+------------+\n";
    std::cout << "Всего строк: " << rows.size() << '\n';
}

bool saveCsv(
    const std::vector<SimulationRecord>& rows,
    const std::string& fileName
) {
    std::ofstream file(fileName, std::ios::binary);

    if (!file) {
        return false;
    }

    file << "\xEF\xBB\xBF";
    file.imbue(std::locale::classic());
    file << "step,time,setpoint,error,control,output\n";
    file << std::setprecision(12);

    for (const auto& r : rows) {
        file << r.step << ','
            << r.time << ','
            << r.setpoint << ','
            << r.error << ','
            << r.control << ','
            << r.output << '\n';
    }

    return static_cast<bool>(file);
}