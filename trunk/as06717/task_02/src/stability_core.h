#pragma once
#include <complex>
#include <ostream>
#include <string>

enum class Stability
{
    Stable,
    Boundary,
    Unstable
};

// Корни z^2 - a1*z - a2 = 0 для ArModel
struct Roots
{
    std::complex<double> z1;
    std::complex<double> z2;
};

Roots findRoots(double a1, double a2);

// Устойчиво, если оба корня строго внутри единичного круга
Stability checkStability(double a1, double a2);

bool isStable(double a1, double a2);

// Возвращает true, если было выведено предупреждение
bool warnIfUnstable(double a1, double a2, std::ostream& out);

// Утилита санитизации для защиты от logging injection
std::string sanitizeLog(const std::string& input);
