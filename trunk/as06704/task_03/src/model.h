
#ifndef MODEL_H
#define MODEL_H

#include <cstddef>
#include <string>
#include <vector>

/** @brief Базовый интерфейс объекта управления. */
class Model {
public:
    virtual ~Model() = default;

    virtual std::string name() const = 0;

    virtual double nextStep(
        std::size_t tau,
        const std::vector<double>& y,
        const std::vector<double>& u,
        double dt
    ) const = 0;
};

/** @brief Линейная модель с задержкой входного воздействия (вариант 12). */
class LinearModel12 final : public Model {
    double a_;
    double b_;
    std::size_t delay_;

public:
    LinearModel12(double a, double b, std::size_t delay);

    std::string name() const override;

    double nextStep(
        std::size_t tau,
        const std::vector<double>& y,
        const std::vector<double>& u,
        double dt
    ) const override;
};

/** @brief Нелинейная полиномиальная модель (вариант 12). */
class NonlinearModel26 final : public Model {
    double a1_;
    double a2_;
    double b_;

public:
    NonlinearModel26(double a1, double a2, double b);

    std::string name() const override;

    double nextStep(
        std::size_t tau,
        const std::vector<double>& y,
        const std::vector<double>& u,
        double dt
    ) const override;
};

/** @brief Модель, заданная дифференциальным уравнением (вариант 12). */
class DifferentialModel310 final : public Model {
    double a_;
    double b_;

public:
    DifferentialModel310(double a, double b);

    std::string name() const override;

    double nextStep(
        std::size_t tau,
        const std::vector<double>& y,
        const std::vector<double>& u,
        double dt
    ) const override;
};

#endif
