#include "model.h"
#include "stability_analyzer.h"

#include <cmath>
#include <stdexcept>

bool DynamicModel::isStable() const {
    return true;
}

std::string DynamicModel::stabilityInfo() const {
    return "Для выбранной модели проверка устойчивости не предусмотрена.";
}

// ======================= Model 1.2 =======================
DelayModel::DelayModel(double aValue, double bValue, int delayValue)
    : a(aValue), b(bValue), delay(delayValue) {
    if (delay < 1)
        throw std::invalid_argument("Задержка k должна быть не меньше 1.");
}

double DelayModel::calculateNext(int step,
    const std::vector<double>& y,
    const std::vector<double>& u) const {
    const int delayedStep = step - delay;
    const double delayedInput =
        delayedStep >= 0 ? u[static_cast<std::size_t>(delayedStep)] : 0.0;
    return a * y[static_cast<std::size_t>(step)] + b * delayedInput;
}

std::string DelayModel::name() const {
    return "Линейная система с запаздыванием управления";
}
std::string DelayModel::number() const { return "Model 1.2"; }
std::string DelayModel::formula() const { return "y(τ+1) = a·y(τ) + b·u(τ-k)"; }

bool DelayModel::isStable() const {
    return StabilityAnalyzer::analyzeModel12(a).isStable();
}
std::string DelayModel::stabilityInfo() const {
    return StabilityAnalyzer::analyzeModel12(a).message();
}
double DelayModel::getA() const { return a; }
double DelayModel::getB() const { return b; }

// ======================= Model 2.7 =======================
RelayModel::RelayModel(double aValue, double bValue, double epsilonValue)
    : a(aValue), b(bValue), epsilon(epsilonValue) {
    if (epsilon < 0.0)
        throw std::invalid_argument("Порог гистерезиса не может быть отрицательным.");
}

double RelayModel::relay(double input, double output) const {
    if (input > epsilon || (input >= -epsilon && output > 0.0))
        return 1.0;
    return -1.0;
}

double RelayModel::calculateNext(int step,
    const std::vector<double>& y,
    const std::vector<double>& u) const {
    const auto i = static_cast<std::size_t>(step);
    return a * y[i] + b * relay(u[i], y[i]);
}

std::string RelayModel::name() const {
    return "Релейная модель с гистерезисом";
}
std::string RelayModel::number() const { return "Model 2.7"; }
std::string RelayModel::formula() const {
    return "y(τ+1) = a·y(τ) + b·relay(u(τ), y(τ))";
}

bool RelayModel::isStable() const {
    return StabilityAnalyzer::analyzeModel27(a).isStable();
}
std::string RelayModel::stabilityInfo() const {
    return StabilityAnalyzer::analyzeModel27(a).message();
}
double RelayModel::getA() const { return a; }
double RelayModel::getB() const { return b; }

// ======================= Model 3.5 =======================
DifferentialModel::DifferentialModel(double bValue, double dtValue)
    : b(bValue), dt(dtValue) {
    if (dt <= 0.0)
        throw std::invalid_argument("Шаг интегрирования Δt должен быть больше нуля.");
}

double DifferentialModel::calculateNext(int step,
    const std::vector<double>& y,
    const std::vector<double>& u) const {
    const auto i = static_cast<std::size_t>(step);
    return y[i] + dt * b * std::sin(u[i]);
}

std::string DifferentialModel::name() const { return "Гармоническая движущая сила"; }
std::string DifferentialModel::number() const { return "Model 3.5"; }
std::string DifferentialModel::formula() const {
    return "dy/dt = b·sin(u); метод Эйлера";
}

bool DifferentialModel::isStable() const {
    return StabilityAnalyzer::analyzeModel35(b, dt).isStable();
}
std::string DifferentialModel::stabilityInfo() const {
    return StabilityAnalyzer::analyzeModel35(b, dt).message();
}
double DifferentialModel::getB() const { return b; }
double DifferentialModel::getDt() const { return dt; }