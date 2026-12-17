#pragma once
// Блок 1. Линейные дискретные модели.
// y_{t+1} = sum_j yc[j]*y_{t-j} + sum_j uc[j]*u_{t-j}
#include <algorithm>
#include <string>
#include <vector>
#include "model.hpp"
#include "stability.hpp"

class LinearModel : public Model {
public:
    LinearModel(const std::string& id, const std::string& title) : Model(id, title) {}

    double nextStep(const Ctx& c) const override {
        double r = 0;
        for (size_t j = 0; j < yc.size(); ++j) r += yc[j] * c.Y(static_cast<int>(j));
        for (size_t j = 0; j < uc.size(); ++j) r += uc[j] * c.U(static_cast<int>(j));
        return r;
    }

    // Устойчивость определяется корнями характеристического уравнения (см. stability.hpp).
    bool isStable(std::string& info) const override {
        const StabilityReport report = StabilityAnalyzer::analyze(yc);
        info = report.description();
        return report.stable;
    }

protected:
    // Наследники задают коэффициенты: ycoef[j] при y_{t-j}, ucoef[j] при u_{t-j}.
    void setCoefficients(std::vector<double> ycoef, std::vector<double> ucoef) {
        yc = std::move(ycoef);
        uc = std::move(ucoef);
    }

private:
    std::vector<double> yc;
    std::vector<double> uc;
};

// Модель 1.1 (уравнение — в readme.md)
struct Model11 : LinearModel {
    explicit Model11(const Params& P) : LinearModel("1.1", "Инерционное звено 1-го порядка") {
        setCoefficients({param(P, "a", .8)}, {param(P, "b", .5)}); }
};
// Модель 1.2 (уравнение — в readme.md)
struct Model12 : LinearModel {
    explicit Model12(const Params& P) : LinearModel("1.2", "Чистое запаздывание по управлению") {
        const auto k = static_cast<size_t>(std::max(1, static_cast<int>(param(P, "k", 2))));
        std::vector u(k + 1, 0.0);
        u[k] = param(P, "b", .5);
        setCoefficients({param(P, "a", .8)}, u); }
};
// Модель 1.3 (уравнение — в readme.md)
struct Model13 : LinearModel {
    explicit Model13(const Params& P) : LinearModel("1.3", "Система 2-го порядка") {
        setCoefficients({param(P, "a1", .5), param(P, "a2", .2)}, {param(P, "b", .5)}); }
};
// Модель 1.4 (уравнение — в readme.md)
struct Model14 : LinearModel {
    explicit Model14(const Params& P) : LinearModel("1.4", "Интегратор с потерями") {
        double b = param(P, "b", .5);
        setCoefficients({param(P, "a", .8)}, {b, -b}); }
};
// Модель 1.5 (уравнение — в readme.md)
struct Model15 : LinearModel {
    explicit Model15(const Params& P) : LinearModel("1.5", "Запаздывание по состоянию") {
        const auto k = static_cast<size_t>(std::max(1, static_cast<int>(param(P, "k", 2))));
        std::vector y(k + 1, 0.0);
        y[0] = param(P, "a1", .5);
        y[k] += param(P, "a2", .2);
        setCoefficients(y, {param(P, "b", .5)}); }
};
// Модель 1.6 (уравнение — в readme.md)
struct Model16 : LinearModel {
    explicit Model16(const Params& P) : LinearModel("1.6", "Система 3-го порядка") {
        setCoefficients({param(P, "a1", .5), param(P, "a2", .2), param(P, "a3", .1)}, {param(P, "b", .5)}); }
};
// Модель 1.7 (уравнение — в readme.md)
struct Model17 : LinearModel {
    explicit Model17(const Params& P) : LinearModel("1.7", "История управления (3 шага)") {
        setCoefficients({param(P, "a", .8)}, {param(P, "b1", .5), param(P, "b2", .3), param(P, "b3", .2)}); }
};
// Модель 1.8 (уравнение — в readme.md)
struct Model18 : LinearModel {
    explicit Model18(const Params& P) : LinearModel("1.8", "Обобщённая авторегрессионная модель") {
        setCoefficients({param(P, "a1", .5), param(P, "a2", .2)}, {param(P, "b1", .5), param(P, "b2", .3)}); }
};
// Модель 1.9 (уравнение — в readme.md)
struct Model19 : LinearModel {
    explicit Model19(const Params& P) : LinearModel("1.9", "Трёхшаговая модель состояния") {
        setCoefficients({param(P, "a1", .5), param(P, "a2", .2), param(P, "a3", .1)}, {param(P, "b1", .5)}); }
};
// Модель 1.10 (уравнение — в readme.md)
struct Model110 : LinearModel {
    explicit Model110(const Params& P) : LinearModel("1.10", "Распределённое окно управления") {
        setCoefficients({param(P, "a1", .8)}, {param(P, "b1", .5), 0.0, param(P, "b2", .3)}); }
};