#ifndef TIMAY_TASK02_MODEL_H
#define TIMAY_TASK02_MODEL_H

#include <cstddef>
#include <string>
#include <vector>

class Model {
public:
    virtual ~Model() = default;
    virtual std::string name() const = 0;
    virtual double nextStep(std::size_t tau,
                            const std::vector<double>& outputHistory,
                            const std::vector<double>& inputHistory,
                            double timeStep) const = 0;
    virtual std::string stabilityInfo() const;
};

class LinearModel12 final : public Model {
public:
    LinearModel12(double coefficientA, double coefficientB, std::size_t inputDelay);
    std::string name() const override;
    double nextStep(std::size_t tau,
                    const std::vector<double>& outputHistory,
                    const std::vector<double>& inputHistory,
                    double timeStep) const override;
    std::string stabilityInfo() const override;

private:
    double coefficientA_;
    double coefficientB_;
    std::size_t inputDelay_;
};

class NonlinearModel26 final : public Model {
public:
    NonlinearModel26(double cubicCoefficient, double feedbackCoefficient,
                     double inputCoefficient);
    std::string name() const override;
    double nextStep(std::size_t tau,
                    const std::vector<double>& outputHistory,
                    const std::vector<double>& inputHistory,
                    double timeStep) const override;

private:
    double cubicCoefficient_;
    double feedbackCoefficient_;
    double inputCoefficient_;
};

class DifferentialModel310 final : public Model {
public:
    DifferentialModel310(double decayCoefficient, double offsetCoefficient);
    std::string name() const override;
    double nextStep(std::size_t tau,
                    const std::vector<double>& outputHistory,
                    const std::vector<double>& inputHistory,
                    double timeStep) const override;

private:
    double decayCoefficient_;
    double offsetCoefficient_;
};

#endif
