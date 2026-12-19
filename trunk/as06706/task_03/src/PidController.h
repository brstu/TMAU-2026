#pragma once

/**
 * @brief Дискретный ПИД-регулятор с ограничением выхода и anti-windup.
 *
 * Используется позиционная форма:
 * @f[ u_{\tau} = K_p e_{\tau} + K_i \Delta t \sum_{j \le \tau} e_j
 *     + \frac{K_d}{\Delta t}(e_{\tau} - e_{\tau-1}). @f]
 */
class PidController {
public:
    /**
     * @param kp пропорциональный коэффициент
     * @param ki интегральный коэффициент
     * @param kd дифференциальный коэффициент
     * @param dt шаг дискретизации
     * @param uMin нижняя граница управляющего сигнала
     * @param uMax верхняя граница управляющего сигнала
     * @param antiWindup запрещать накопление интеграла при насыщении
     */
    PidController(double kp,
                  double ki,
                  double kd,
                  double dt,
                  double uMin,
                  double uMax,
                  bool antiWindup = true);

    /**
     * @brief Один такт регулятора.
     * @param setpoint заданное значение
     * @param measured текущее значение объекта
     * @return ограниченное управляющее воздействие
     */
    double update(double setpoint, double measured);

    /// Сброс состояния регулятора перед новым экспериментом.
    void reset();

    double kp() const { return kp_; }
    double ki() const { return ki_; }
    double kd() const { return kd_; }
    double dt() const { return dt_; }
    double uMin() const { return uMin_; }
    double uMax() const { return uMax_; }
    double integral() const { return integral_; }

private:
    double clamp(double value) const;

    double kp_;
    double ki_;
    double kd_;
    double dt_;
    double uMin_;
    double uMax_;
    bool antiWindup_;

    double integral_ = 0.0;
    double previousError_ = 0.0;
    bool firstStep_ = true;
};
