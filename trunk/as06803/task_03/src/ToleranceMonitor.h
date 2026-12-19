#pragma once

/** @brief Проверяет последовательное попадание ошибки в абсолютный допуск. */
class ToleranceMonitor {
public:
    /** @param tolerance Положительный допуск.
     *  @param requiredSteps Число последовательных отсчётов в допуске. */
    ToleranceMonitor(double tolerance, int requiredSteps);
    /** @return true после требуемого числа попаданий подряд. Промах сбрасывает серию. */
    bool observe(double error);
private:
    double limit;
    int required;
    int count = 0;
};
