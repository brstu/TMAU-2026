#pragma once

#include <complex>
#include <string>
#include <vector>

// Источник входного сигнала для симулятора и Google Mock-подмен.
class InputSource {
public:
    virtual ~InputSource() = default;
    virtual double evaluate(int stepIndex) const = 0;
};

// Абстрактная модель динамического объекта (вариант 10).
class ControlModel {
public:
    virtual ~ControlModel() = default;

    // Вычисляет y(tau + 1) по текущему входу u(tau) и обновляет внутреннюю память.
    virtual double nextValue(double u) = 0;

    // Возвращает модель в исходное состояние.
    virtual void reset() = 0;

    virtual std::string title() const = 0;
    virtual std::string csvName() const = 0;
    virtual std::string formula() const = 0;

    // Линейные дискретные модели поддерживают проверку полюсов на Z-плоскости.
    virtual bool supportsStabilityCheck() const { return false; }
    virtual std::vector<std::complex<double>> characteristicRoots() const { return {}; }
};
