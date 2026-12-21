/**
 * @file console.hpp
 * @brief Диалог с пользователем: ввод параметров объекта, регулятора и режима симуляции.
 */
#pragma once

#include <charconv>
#include <istream>
#include <memory>
#include <ostream>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>

#include "models.hpp"
#include "pid.hpp"
#include "simulator.hpp"


constexpr int DEFAULT_STEPS = 50;            ///< n по умолчанию (режим А)
constexpr double DEFAULT_EPSILON = 0.01;     ///< epsilon по умолчанию (режим Б)
constexpr double DEFAULT_SETPOINT = 10.0;    ///< заданное значение по умолчанию
constexpr double DEFAULT_U_MIN = 0.0;        ///< нижний предел актуатора по умолчанию
constexpr double DEFAULT_U_MAX = 250.0;      ///< верхний предел актуатора по умолчанию

/// @brief Разбирает число из строки целиком (без лишних символов).
template <typename T>
bool parseValue(std::string_view text, T& value) {
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);

    return ec == std::errc() && ptr == end;
}


/**
 * @brief Консольный ввод. Пустая строка означает значение по умолчанию.
 */
class Console {
public:
    Console(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    /// @brief Читает вещественное число; при пустом или неверном вводе возвращает defaultValue.
    double readDouble(const std::string& name, double defaultValue);

    /// @brief Как readDouble, но значение должно быть больше нуля.
    double readPositive(const std::string& name, double defaultValue);

    /// @brief Читает целое от 1 до maxValue, пока ввод не станет корректным.
    int readChoice(const std::string& prompt, int maxValue);

    /// @brief Читает число шагов n (режим А), 1..MAX_STEPS.
    int readSteps();

    /// @brief Запрашивает коэффициенты выбранной модели и создаёт её.
    std::unique_ptr<Model> createModel(int choice);

    /// @brief Запрашивает коэффициенты Kp, Ki, Kd (по умолчанию - подобранные для модели).
    PidGains readGains(int modelChoice);

    /// @brief Запрашивает пределы управляющего сигнала {uMin, uMax}.
    std::pair<double, double> readLimits();

    /// @brief Запрашивает режим симуляции (А или Б) и его параметр (n или epsilon).
    SimConfig readConfig();

private:
    std::istream& in_;
    std::ostream& out_;
};
