#include "StabilityAnalyzer.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string_view>

namespace {

const char* resolveWarningTitle(std::string_view modelTitle) {
    if (modelTitle == "Модель 1.10") {
        return "Модель 1.10";
    }
    if (modelTitle == "Модель 2.2") {
        return "Модель 2.2";
    }
    if (modelTitle == "Модель 3.4") {
        return "Модель 3.4";
    }
    if (modelTitle == "Модель 1.1") {
        return "Модель 1.1";
    }
    if (modelTitle == "Модель 2.3") {
        return "Модель 2.3";
    }
    if (modelTitle == "TestModel") {
        return "TestModel";
    }
    return "Линейная модель";
}

}  // namespace

StabilityCheckResult StabilityAnalyzer::evaluate(const ControlModel& model) {
    StabilityCheckResult result;
    if (!model.supportsStabilityCheck()) {
        result.state = StabilityState::NotApplicable;
        result.explanation = "Z-анализ применим только к линейным дискретным моделям.";
        return result;
    }

    result.roots = model.characteristicRoots();
    if (result.roots.empty()) {
        result.state = StabilityState::NotApplicable;
        result.explanation = "Характеристические полюса не заданы.";
        return result;
    }

    double radius = 0.0;
    for (const auto& z : result.roots) {
        radius = std::max(radius, std::abs(z));
    }
    result.maxPoleRadius = radius;

    std::ostringstream os;
    os << std::fixed << std::setprecision(6);

    if (std::fabs(radius - 1.0) <= kUnitCircleEps) {
        result.state = StabilityState::OnBoundary;
        os << "Процесс находится на границе устойчивости (|z|max = " << radius << " = 1).";
    } else if (radius < 1.0 - kUnitCircleEps) {
        result.state = StabilityState::Stable;
        os << "Система устойчива: все полюса внутри единичного круга (|z|max = " << radius << " < 1).";
    } else {
        result.state = StabilityState::Unstable;
        os << "Система неустойчива: полюс выходит за пределы единичного круга (|z|max = " << radius << " > 1).";
    }

    result.explanation = os.str();
    return result;
}

bool StabilityAnalyzer::isStable(const ControlModel& model) {
    return evaluate(model).isStable();
}

std::string StabilityAnalyzer::buildWarning(const StabilityCheckResult& result, const std::string& modelTitle) {
    if (!result.shouldWarn()) {
        return {};
    }

    const char* safeTitle = resolveWarningTitle(modelTitle);
    std::ostringstream os;
    os << std::fixed << std::setprecision(6);
    if (result.state == StabilityState::OnBoundary) {
        os << "ВНИМАНИЕ: " << safeTitle << " находится на границе устойчивости (|z| = 1)!\n"
           << "  Спектральный радиус |z|max = " << result.maxPoleRadius << " (граница единичного круга).\n";
    } else {
        os << "ВНИМАНИЕ: " << safeTitle << " неустойчива — процесс будет расходиться!\n"
           << "  Спектральный радиус |z|max = " << result.maxPoleRadius << " (> 1).\n";
    }
    os << "  Условие устойчивости на Z-плоскости: все корни |z_i| < 1.\n";

    if (!result.roots.empty()) {
        os << "  Полюса: ";
        for (std::size_t i = 0; i < result.roots.size(); ++i) {
            if (i > 0) {
                os << ", ";
            }
            os << "z" << (i + 1) << " = " << result.roots[i].real();
            if (std::fabs(result.roots[i].imag()) > 1e-9) {
                os << (result.roots[i].imag() >= 0.0 ? "+" : "-")
                   << std::fabs(result.roots[i].imag()) << "j";
            }
            os << " (|z|=" << std::abs(result.roots[i]) << ")";
        }
        os << "\n";
    }
    return os.str();
}