#include "Model3_1.h"
#include <cmath>
#include <sstream>

Model3_1::Model3_1(double coeffA, double timeStep, double initialY)
    : a(coeffA), dt(timeStep), y0(initialY) {
    setY(y0);
}

double Model3_1::calculateNext(double /*input*/) {
    const double yNow = getY();

    // Метод Эйлера: y(t+1) = y(t) - dt * a * y(t)
    const double yNext = yNow - dt * a * yNow;

    setY(yNext);
    return yNext;
}

void Model3_1::reset() {
    setY(y0);
}

bool Model3_1::isStable(std::string& message) const {
    const double z = 1.0 - a * dt;
    std::ostringstream out;
    out.precision(4);
    out << std::fixed << "Euler scheme root z = 1 - a*dt = " << z
        << ", |z| = " << std::fabs(z) << " (must be < 1)";
    message = out.str();
    return std::fabs(z) < 1.0;
}
