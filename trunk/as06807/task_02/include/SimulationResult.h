#ifndef TASK02_SIMULATION_RESULT_HPP
#define TASK02_SIMULATION_RESULT_HPP

#include <string>
#include <vector>

#include "InputType.h"

// Результат одного прогона модели: подпись модели, вид воздействия
// и две синхронные последовательности — вход и выход.
struct SimulationResult
{
    std::string modelName{};
    InputType type = InputType::Step;
    std::vector<double> u{};
    std::vector<double> y{};
};

#endif // TASK02_SIMULATION_RESULT_HPP
