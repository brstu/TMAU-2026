#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>

/**
 * @brief Базовый интерфейс объекта управления.
 */
class DynamicModel {
public:
    virtual ~DynamicModel() = default;

    /**
     * @brief Вычислить y(τ+1).
     * @param step Номер шага.
     * @param y История выходов.
     * @param u История управлений.
     */
    virtual double calculateNext(int step,
                                 const std::vector<double>& y,
                                 const std::vector<double>& u) const = 0;

    virtual std::string name() const = 0;
    virtual std::string number() const = 0;
    virtual std::string formula() const = 0;

    virtual bool isStable() const;
    virtual std::string stabilityInfo() const;
};

/**
 * @brief Model 1.2 — линейная модель с задержкой управления.
 * y(τ+1) = a·y(τ) + b·u(τ−k)
 */
class DelayModel : public DynamicModel {
private:
    double a;
    double b;
    int delay;

public:
    DelayModel(double a, double b, int delay);
    double calculateNext(int step,
                         const std::vector<double>& y,
                         const std::vector<double>& u) const override;
    std::string name() const override;
    std::string number() const override;
    std::string formula() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
    double getA() const;
    double getB() const;
};

/**
 * @brief Model 2.7 — релейная модель с гистерезисом.
 * y(τ+1) = a·y(τ) + b·relay(u(τ), y(τ))
 */
class RelayModel : public DynamicModel {
private:
    double a;
    double b;
    double epsilon;
    double relay(double input, double output) const;

public:
    RelayModel(double a, double b, double epsilon);
    double calculateNext(int step,
                         const std::vector<double>& y,
                         const std::vector<double>& u) const override;
    std::string name() const override;
    std::string number() const override;
    std::string formula() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
    double getA() const;
    double getB() const;
};

/**
 * @brief Model 3.5 — гармоническая движущая сила, метод Эйлера.
 * dy/dτ = b·sin(u); y(τ+1) = y(τ) + Δt·b·sin(u(τ))
 */
class DifferentialModel : public DynamicModel {
private:
    double b;
    double dt;

public:
    DifferentialModel(double b, double dt);
    double calculateNext(int step,
                         const std::vector<double>& y,
                         const std::vector<double>& u) const override;
    std::string name() const override;
    std::string number() const override;
    std::string formula() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
    double getB() const;
    double getDt() const;
};

#endif