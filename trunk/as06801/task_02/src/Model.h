#pragma once
// Абстрактная модель объекта управления: один шаг симуляции y_{τ+1} = f(y_τ, u_τ).
#include <string>

class Model {
public:
    virtual ~Model() = default;

    // Значение выхода на следующем шаге по текущему выходу y и входу u.
    virtual double nextStep(double y, double u) const = 0;

    virtual std::string id() const = 0;
    virtual std::string title() const = 0;

    // Проверка устойчивости. Для моделей, к которым она не применима, процесс считается допустимым.
    virtual bool isStable() const;
    virtual std::string stabilityInfo() const;
};
