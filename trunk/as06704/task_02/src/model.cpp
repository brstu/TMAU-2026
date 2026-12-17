#include "model.h"
#include "stability_analyzer.h"

#include <stdexcept>

namespace {

double historyValue(const std::vector<double>& history, std::size_t position) {
    return position < history.size() ? history[position] : 0.0;
}

}

std::string Model::stabilityInfo() const {
    return std::string{};
}

LinearModel12::LinearModel12(double coefficientA, double coefficientB,
                             std::size_t inputDelay)
    : coefficientA_(coefficientA),
      coefficientB_(coefficientB),
      inputDelay_(inputDelay) {
    if (inputDelay_ == 0) {
        throw std::invalid_argument("Задержка k должна быть не меньше 1.");
    }
}

std::string LinearModel12::name() const {
    return "Model 1.2 — система с запаздыванием управления";
}

double LinearModel12::nextStep(
    std::size_t tau,
    const std::vector<double>& outputHistory,
    const std::vector<double>& inputHistory,
    double
) const {
    const std::size_t delayedIndex = tau >= inputDelay_ ? tau - inputDelay_ : inputHistory.size();
    const double delayedControl = historyValue(inputHistory, delayedIndex);
    return coefficientA_ * historyValue(outputHistory, tau)
         + coefficientB_ * delayedControl;
}

std::string LinearModel12::stabilityInfo() const {
    return StabilityAnalyzer::analyzeModel12(coefficientA_, inputDelay_).message();
}

NonlinearModel26::NonlinearModel26(double cubicCoefficient,
                                   double feedbackCoefficient,
                                   double inputCoefficient)
    : cubicCoefficient_(cubicCoefficient),
      feedbackCoefficient_(feedbackCoefficient),
      inputCoefficient_(inputCoefficient) {}

std::string NonlinearModel26::name() const {
    return "Model 2.6 — асимметричная полиномиальная модель";
}

double NonlinearModel26::nextStep(
    std::size_t tau,
    const std::vector<double>& outputHistory,
    const std::vector<double>& inputHistory,
    double
) const {
    const double currentOutput = historyValue(outputHistory, tau);
    const double precedingOutput = tau == 0 ? 0.0 : historyValue(outputHistory, tau - 1);
    const double currentInput = historyValue(inputHistory, tau);
    const double cubicTerm = cubicCoefficient_ * currentOutput * currentOutput * currentOutput;
    const double feedbackTerm = feedbackCoefficient_ * precedingOutput;
    const double controlTerm = inputCoefficient_ * currentInput * currentInput;
    return cubicTerm - feedbackTerm + controlTerm;
}

DifferentialModel310::DifferentialModel310(double decayCoefficient,
                                           double offsetCoefficient)
    : decayCoefficient_(decayCoefficient),
      offsetCoefficient_(offsetCoefficient) {}

std::string DifferentialModel310::name() const {
    return "Model 3.10 — дифференциальная модель с постоянным смещением";
}

double DifferentialModel310::nextStep(
    std::size_t tau,
    const std::vector<double>& outputHistory,
    const std::vector<double>& inputHistory,
    double timeStep
) const {
    const double state = historyValue(outputHistory, tau);
    const double control = historyValue(inputHistory, tau);
    const double rate = -decayCoefficient_ * state + offsetCoefficient_ + control;
    return state + timeStep * rate;
}
