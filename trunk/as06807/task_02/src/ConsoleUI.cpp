#include "ConsoleUI.h"

#include "LinearModel.h"
#include "PureLinearDecayModel.h"
#include "SquareRootModel.h"
#include "StabilityAnalyzer.h"
#include "results_csv.h"
#include "simulation.h"

#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>

namespace
{
void dropLine()
{
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}
} // namespace

ConsoleUI::ConsoleUI(bool enablePlot)
    : enablePlot(enablePlot)
{
}

int ConsoleUI::readChoice(int min, int max) const
{
    for (;;)
    {
        std::cout << "> ";
        int value = 0;
        if (std::cin >> value && value >= min && value <= max)
            return value;

        dropLine();
        std::cout << "Enter a number from " << min << " to " << max << '\n';
    }
}

double ConsoleUI::readDouble(const std::string& prompt) const
{
    for (;;)
    {
        std::cout << prompt;
        double value = 0.0;
        if (std::cin >> value)
            return value;

        dropLine();
        std::cout << "Please enter a valid number\n";
    }
}

int ConsoleUI::readSteps() const
{
    std::cout << "Number of steps (1..1000):\n";
    return readChoice(1, 1000);
}

InputType ConsoleUI::selectImpact() const
{
    std::cout << "Select input type:\n"
                 "  1 - Step\n"
                 "  2 - Impulse\n"
                 "  3 - Harmonic\n";

    const int choice = readChoice(1, 3);
    if (choice == 1)
        return InputType::Step;
    if (choice == 2)
        return InputType::Impulse;
    return InputType::Harmonic;
}

std::unique_ptr<Model> ConsoleUI::selectModel(std::string& name)
{
    std::cout << "Select a model:\n"
                 "  1 - Linear: y(j) = a*y(j-1) + b1*u(j) + b2*u(j-1) + b3*u(j-2)\n"
                 "  2 - Square root: y(j) = a*y(j-1) + b*sign(u)*sqrt(|u|)\n"
                 "  3 - Linear decay: y(j+1) = y(j) - h*a*y(j)\n";

    const int choice = readChoice(1, 3);

    if (choice == 1)
    {
        name = "LinearModel";
        const double coefficientA = readDouble("a  = ");
        const double coefficientB1 = readDouble("b1 = ");
        const double coefficientB2 = readDouble("b2 = ");
        const double coefficientB3 = readDouble("b3 = ");
        return std::make_unique<LinearModel>(coefficientA, coefficientB1,
                                             coefficientB2, coefficientB3);
    }

    if (choice == 2)
    {
        name = "SquareRootModel";
        const double coefficientA = readDouble("a = ");
        const double coefficientB = readDouble("b = ");
        return std::make_unique<SquareRootModel>(coefficientA, coefficientB);
    }

    name = "PureLinearDecayModel";
    const double decayRate = readDouble("a  = ");
    const double integrationStep = readDouble("h  = ");
    const double initialState = readDouble("y0 = ");
    return std::make_unique<PureLinearDecayModel>(decayRate,
                                                  integrationStep,
                                                  initialState);
}

void ConsoleUI::run()
{
    const int steps = readSteps();

    std::string modelName;
    auto model = selectModel(modelName);

    // Анализ устойчивости выполняется до начала симуляции.
    const auto roots = model->characteristicRoots();
    if (!roots.empty())
    {
        const std::string warning = stabilityWarning(analyzeRoots(roots));
        if (!warning.empty())
            std::cout << '\n' << warning << "\n\n";
    }

    const InputType signalType = selectImpact();
    Simulation simulation(steps, signalType, modelName, std::move(model));
    const SimulationResult result = simulation.run();

    saveResultToCsv(result, "results.csv");
    std::cout << "Results saved to results.csv\n";

    if (enablePlot && std::system("python plot.py results.csv") != 0)
        std::cout << "Failed to run plot.py\n";
}
