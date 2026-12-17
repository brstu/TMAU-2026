#pragma once

#include <complex>
#include <vector>

// Базовый интерфейс математической модели.
class Model
{
public:
    virtual ~Model() = default;

    // Вычисляет последовательность выходных значений по входному сигналу.
    virtual std::vector<double> calculate(const std::vector<double>& u) = 0;

    // Корни характеристического уравнения на Z-плоскости.
    // Пустой вектор означает, что модель не является линейной дискретной
    // и анализ устойчивости для неё не выполняется.
    virtual std::vector<std::complex<double>> characteristicRoots() const
    {
        return {};
    }
};
