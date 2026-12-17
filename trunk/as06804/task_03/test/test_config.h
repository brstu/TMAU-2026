#ifndef TASK03_TEST_CONFIG_H
#define TASK03_TEST_CONFIG_H

/**
 * @file test_config.h
 * @brief Общие вспомогательные функции для модульных тестов.
 */

#include <cmath>
#include <string>

/**
 * @brief Проверяет, что два числа с плавающей точкой близки.
 * @param actual фактическое значение.
 * @param expected ожидаемое значение.
 * @param tolerance допустимое отклонение.
 * @return true, если @f$|actual-expected| \le tolerance@f$.
 */
inline bool closeTo(double actual, double expected, double tolerance = 1e-9) {
    return std::fabs(actual - expected) <= tolerance;
}

/**
 * @brief Проверяет, что значение конечно (не NaN и не бесконечность).
 * @param value проверяемое значение.
 * @return true для конечного числа.
 */
inline bool finite(double value) {
    return std::isfinite(value);
}

#endif // TASK03_TEST_CONFIG_H
