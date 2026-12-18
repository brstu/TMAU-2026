/**
 * @file Simulation.cpp
 * @brief Организация обратной связи, условия завершения и экспорт результатов.
 */

#include "Simulation.h"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>
#include <stdexcept>

std::vector<SimulationPoint> runPIDSimulation(
    const Model& model, PIDController& controller, const SimulationConfig& config) {
    if (config.deltaT <= 0.0 || config.steps <= 0 || config.maxSteps <= 0 ||
        config.tolerance <= 0.0 || config.stableSteps <= 0) {
        throw std::invalid_argument("Некорректные параметры моделирования.");
    }

    // При повторной симуляции история ошибок регулятора очищается.
    controller.reset();
    std::vector<SimulationPoint> points;
    const int limit = config.mode == SimulationMode::FixedSteps
        ? config.steps : config.maxSteps;
    // Начальная точка плюс не более limit переходов; память резервируется заранее.
    points.reserve(static_cast<std::size_t>(limit) + 1);

    // Для модели второго порядка начальное прошлое состояние совпадает с текущим.
    double yCurrent = config.initialValue;
    double yPrevious = config.initialValue;
    double uPrevious = 0.0;
    int stableCounter = 0;
    points.push_back({0, config.setpoint, yCurrent,
                      config.setpoint - yCurrent, 0.0});

    // Последовательность одного такта: вычисление управления, переход модели, затем запись.
    for (int tau = 0; tau < limit; ++tau) {
        const double control = controller.calculate(
            config.setpoint, yCurrent, config.deltaT);
        const double yNext = model.nextStep(
            yCurrent, yPrevious, control, uPrevious, config.deltaT);

    // Обновление истории выполняется после вычисления yNext, чтобы не потерять старый отсчёт.
        yPrevious = yCurrent;
        yCurrent = yNext;
        uPrevious = control;
        const double error = config.setpoint - yCurrent;
        points.push_back({tau + 1, config.setpoint, yCurrent, error, control});

        // Единичное попадание в допуск ещё не означает установившийся процесс.
        // Счётчик обнуляется при выходе за пределы, поэтому учитываются
        // только последовательные удовлетворяющие условию шаги.
        if (config.mode == SimulationMode::UntilTolerance) {
            if (std::abs(error) <= config.tolerance) {
                ++stableCounter;
            } else {
                stableCounter = 0;
            }
            if (stableCounter >= config.stableSteps) {
                break;
            }
        }
    }

    return points;
}

bool savePIDCsv(const std::vector<SimulationPoint>& points,
                const std::string& modelName, const std::string& fileName) {
    std::ofstream file(fileName.c_str(), std::ios::binary);
    if (!file) return false;

    // BOM облегчает корректное отображение русскоязычных названий моделей в редакторах.
    file << "\xEF\xBB\xBF";
    // Независимо от локали ОС числовые поля CSV содержат десятичную точку.
    file.imbue(std::locale::classic());
    file << "model,tau,setpoint,y_tau,error,u_tau\n" << std::setprecision(12);
    for (const auto& point : points) {
        file << '"' << modelName << "\"," << point.tau << ','
             << point.setpoint << ',' << point.output << ','
             << point.error << ',' << point.control << '\n';
    }
    return static_cast<bool>(file);
}
