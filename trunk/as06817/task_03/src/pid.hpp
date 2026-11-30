#ifndef TASK03_AS06817_PID_HPP
#define TASK03_AS06817_PID_HPP

/// @file pid.hpp
/// Дискретный ПИД-регулятор с ограничением управляющего сигнала.

/// Инкрементный (скоростной) ПИД-регулятор:
///   du[t] = Kp*(e[t] - e[t-1]) + Ki*e[t]*dt + Kd/dt*(e[t] - 2*e[t-1] + e[t-2])
///   u[t]  = u[t-1] + du[t]
///
/// Управляющее воздействие ограничено пределами исполнительного устройства
/// [u_min, u_max] (anti-windup). Так как в инкрементной форме в памяти
/// хранится уже ограниченное значение u[t-1], интегральная «раскрутка» во
/// время насыщения не накапливается: после снятия насыщения регулятор сразу
/// отслеживает ошибку. Начальные условия: e[-1] = e[-2] = 0, u[-1] = 0.
class PidController {
public:
    /// Задаёт коэффициенты Kp, Ki, Kd, шаг квантования dt и пределы
    /// насыщения актуатора [u_min, u_max].
    PidController(double kp, double ki, double kd, double dt,
                  double u_min = -100.0, double u_max = 100.0);

    /// Один такт регулятора: принимает текущую ошибку e[t],
    /// возвращает управляющее воздействие u[t].
    double compute(double e);

    /// Сбрасывает историю ошибки и управляющего сигнала.
    void reset();

    /// Текущее (последнее вычисленное) управляющее воздействие.
    double get_u() const;

    /// Пропорциональный коэффициент Kp.
    double get_kp() const;
    /// Интегральный коэффициент Ki.
    double get_ki() const;
    /// Дифференциальный коэффициент Kd.
    double get_kd() const;

private:
    /// Ограничивает u пределами [u_min, u_max].
    double clamp(double u) const;

    double kp;
    double ki;
    double kd;
    double dt;
    double u_min;
    double u_max;
    double e1 = 0.0;
    double e2 = 0.0;
    double u = 0.0;
};

#endif
