#include "simulator.h"

#include <cmath>
#include <iostream>

std::vector<Sample> Simulator::run(
    const Model& model,
    const InputSignal& signal,
    std::size_t steps,
    double initialY,
    double dt
) const {
    const std::size_t sampleCount = steps + 1;
    auto inputHistory = std::vector<double>(sampleCount);
    auto outputHistory = std::vector<double>(sampleCount, 0.0);
    std::vector<Sample> result;
    result.reserve(sampleCount);

    for (std::size_t index = 0; index < sampleCount; ++index) {
        inputHistory[index] = signal.value(index);
    }

    outputHistory.front() = initialY;
    result.push_back(Sample{0, inputHistory.front(), initialY});

    for (std::size_t index = 0; index < steps; ++index) {
        const double calculated = model.nextStep(
            index, outputHistory, inputHistory, dt
        );

        if (!std::isfinite(calculated)) {
            std::cout << "\nПРЕДУПРЕЖДЕНИЕ: расчет остановлен на шаге "
                      << index + 1
                      << ", так как значение y стало бесконечным "
                      << "или неопределенным.\n";
            break;
        }

        outputHistory[index + 1] = calculated;
        result.push_back(Sample{
            index + 1,
            inputHistory[index + 1],
            outputHistory[index + 1]
        });
    }

    return result;
}
