#include "Model2_3.h"

Model2_3::Model2_3(double coeffA1, double coeffB1, double coeffC1)
    : a1(coeffA1), b1(coeffB1), c1(coeffC1) {}

double Model2_3::calculateNext(double input) {
    const double y_curr = getY();

    // y[k+1] = a1*y[k] - b1*(y[k-1])^2 + c1*u[k]
    const double y_next = a1 * y_curr - b1 * (y_prev1 * y_prev1) + c1 * input;

    y_prev1 = y_curr;
    setY(y_next);

    return y_next;
}

void Model2_3::reset() {
    setY(0.0);
    y_prev1 = 0.0;
}
