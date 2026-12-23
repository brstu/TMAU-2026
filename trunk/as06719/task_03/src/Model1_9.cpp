#include "Model1_9.h"

#include <algorithm>
#include <numeric>

Model1_9::Model1_9(double coeffA1, double coeffA2, double coeffA3, double coeffB1)
    : feedback{coeffA1, coeffA2, coeffA3}, inputGain(coeffB1) {}

double Model1_9::calculateNext(double input) {
    // Состояние ARX: текущий выход и две предыдущие величины.
    // Синхронизация учитывает также вызов унаследованного setY().
    history.front() = getY();
    const double response = std::inner_product(
        feedback.begin(), feedback.end(), history.begin(), 0.0);
    const double next = response + inputGain * input;

    // Освободить место для нового отсчёта, сохранив порядок задержек.
    std::copy_backward(history.begin(), history.end() - 1, history.end());
    history.front() = next;
    setY(next);
    return next;
}

void Model1_9::reset() {
    history.fill(0.0);
    setY(0.0);
}
