#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>

class DynamicModel {
public:
    virtual ~DynamicModel() = default;
    virtual double calculateNext(int step, const std::vector<double>& y,
                                 const std::vector<double>& u) const = 0;
    virtual std::string name() const = 0;
    virtual std::string number() const = 0;
    virtual std::string formula() const = 0;

    // Новое — для анализа устойчивости
    virtual bool isStable() const;
    virtual std::string stabilityInfo() const;
};

class DelayModel : public DynamicModel {
private:
    double a;
    double b;
    int delay;
public:
    DelayModel(double a, double b, int delay);
    double calculateNext(int step, const std::vector<double>& y,
                         const std::vector<double>& u) const override;
    std::string name() const override;
    std::string number() const override;
    std::string formula() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
    double getA() const;
};

class RelayModel : public DynamicModel {
private:
    double a;
    double b;
    double epsilon;
    double relay(double input, double output) const;
public:
    RelayModel(double a, double b, double epsilon);
    double calculateNext(int step, const std::vector<double>& y,
                         const std::vector<double>& u) const override;
    std::string name() const override;
    std::string number() const override;
    std::string formula() const override;
    bool isStable() const override;
    std::string stabilityInfo() const override;
    double getA() const;
};

class DifferentialModel : public DynamicModel {
private:
    double b;
    double dt;
public:
    DifferentialModel(double b, double dt);
    double calculateNext(int step, const std::vector<double>& y,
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