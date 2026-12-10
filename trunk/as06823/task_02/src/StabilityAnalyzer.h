#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <stdexcept>

// Специализированное исключение анализа устойчивости.
class StabilityAnalysisError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

enum class StabilityStatus {
    Stable,
    Marginal,
    Unstable
};

struct StabilityResult {
    std::array<std::complex<double>, 3> roots;
    StabilityStatus status;

    bool isAsymptoticallyStable() const noexcept {
        return status == StabilityStatus::Stable;
    }

    bool requiresWarning() const noexcept {
        return status != StabilityStatus::Stable;
    }
};

class StabilityAnalyzer final {
public:
    static std::array<std::complex<double>, 3>
    characteristicRoots(double a1, double a2, double a3) {

        validate(a1, a2, a3);

        // z^3 - a1*z^2 - a2*z - a3 = 0
        // Приведение к виду z^3 + A*z^2 + B*z + C = 0.

        const double A = -a1;
        const double B = -a2;
        const double C = -a3;

        const double p = B - (A * A) / 3.0;

        const double q =
            (2.0 * A * A * A) / 27.0
            - (A * B) / 3.0
            + C;

        const double halfQ = q / 2.0;
        const double thirdP = p / 3.0;

        const double discriminant =
            halfQ * halfQ
            + thirdP * thirdP * thirdP;

        const double scale = std::max({
            1.0,
            std::abs(halfQ * halfQ),
            std::abs(thirdP * thirdP * thirdP)
        });

        const double eps = 1e-14 * scale;

        std::array<std::complex<double>, 3> roots{};

        // Один действительный корень и пара комплексных.
        if (discriminant > eps) {
            const double sqrtD = std::sqrt(discriminant);

            const double u = std::cbrt(-halfQ + sqrtD);
            const double v = std::cbrt(-halfQ - sqrtD);

            const double realRoot = u + v - A / 3.0;

            const double pairReal =
                -(u + v) / 2.0 - A / 3.0;

            const double pairImag =
                (std::sqrt(3.0) / 2.0) * (u - v);

            roots = {
                std::complex<double>(realRoot, 0.0),
                std::complex<double>(pairReal, pairImag),
                std::complex<double>(pairReal, -pairImag)
            };
        }

        // Повторяющиеся действительные корни.
        else if (discriminant >= -eps) {
            const double u = std::cbrt(-halfQ);

            const double root1 = 2.0 * u - A / 3.0;
            const double root2 = -u - A / 3.0;

            roots = {
                std::complex<double>(root1, 0.0),
                std::complex<double>(root2, 0.0),
                std::complex<double>(root2, 0.0)
            };
        }

        // Три различных действительных корня.
        else {
            const double radius =
                2.0 * std::sqrt(-p / 3.0);

            const double denominator =
                2.0 * std::sqrt(-(p * p * p) / 27.0);

            const double argument = std::clamp(
                -q / denominator, -1.0, 1.0
            );

            const double angle = std::acos(argument) / 3.0;

            const double twoPiOverThree =
                2.0 * std::acos(-1.0) / 3.0;

            for (int k = 0; k < 3; ++k) {
                const double root =
                    radius * std::cos(
                        angle - k * twoPiOverThree
                    ) - A / 3.0;

                roots[static_cast<std::size_t>(k)] = {
                    root, 0.0
                };
            }
        }

        return roots;
    }

    static StabilityResult analyze(
        double a1,
        double a2,
        double a3,
        double tolerance = 1e-9
    ) {
        validate(a1, a2, a3);

        if (!std::isfinite(tolerance) ||
            tolerance <= 0.0 ||
            tolerance >= 0.1) {

            throw std::invalid_argument(
                "Недопустимый допуск устойчивости."
            );
        }

        const auto roots =
            characteristicRoots(a1, a2, a3);

        bool marginal = false;

        for (const auto& root : roots) {
            const double modulus = std::abs(root);

            if (!std::isfinite(modulus)) {
                throw StabilityAnalysisError(
                    "Ошибка вычисления: получены "
                    "неконечные характеристические корни."
                );
            }

            if (modulus > 1.0 + tolerance) {
                return {roots, StabilityStatus::Unstable};
            }

            if (modulus >= 1.0 - tolerance) {
                marginal = true;
            }
        }

        return {
            roots,
            marginal
                ? StabilityStatus::Marginal
                : StabilityStatus::Stable
        };
    }

private:
    static void validate(
        double a1,
        double a2,
        double a3
    ) {
        if (!std::isfinite(a1) ||
            !std::isfinite(a2) ||
            !std::isfinite(a3)) {

            throw std::invalid_argument(
                "Коэффициенты должны быть конечными числами."
            );
        }
    }
};