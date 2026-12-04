#pragma once

#include <complex>
#include <string>
#include <vector>

// Абстрактный базовый класс математической модели объекта управления.
class Model {
public:
    virtual ~Model() = default;

    // Вычисляет следующее значение выхода y(tau + 1) при входном сигнале u(tau).
    virtual double step(double u) = 0;

    // Сбрасывает внутреннее состояние модели к начальным значениям.
    virtual void reset() = 0;

    // Отображаемое имя модели.
    virtual std::string name() const = 0;

    // Короткое имя для CSV-экспорта и графиков.
    virtual std::string csvName() const = 0;

    // Математическая запись разностного / численного уравнения.
    virtual std::string equation() const = 0;

    // Признак линейной дискретной модели (для анализа устойчивости на Z-плоскости).
    virtual bool isLinear() const {
        return false;
    }

    // Полюса характеристического уравнения модели на Z-плоскости.
    virtual std::vector<std::complex<double>> poles() const {
        return {};
    }
};
