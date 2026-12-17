#include "Simulator.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>
#include <string_view>

namespace {

const char* resolveModelCsvLabel(std::string_view modelCsvName) {
    if (modelCsvName == "Model 1.9") {
        return "Model 1.9";
    }
    if (modelCsvName == "Model 2.1") {
        return "Model 2.1";
    }
    if (modelCsvName == "Model 3.3") {
        return "Model 3.3";
    }
    if (modelCsvName == "Model 1.1") {
        return "Model 1.1";
    }
    if (modelCsvName == "Model 2.2") {
        return "Model 2.2";
    }
    if (modelCsvName == "Model 2.3") {
        return "Model 2.3";
    }
    return "CustomModel";
}

const char* resolveSignalCsvLabel(std::string_view signalCsvName) {
    if (signalCsvName == "Step") {
        return "Step";
    }
    if (signalCsvName == "Impulse") {
        return "Impulse";
    }
    if (signalCsvName == "Harmonic") {
        return "Harmonic";
    }
    if (signalCsvName == "Unknown") {
        return "Unknown";
    }
    return "CustomSignal";
}

}  // namespace

std::vector<SimulationPoint> Simulator::run(Model& model, const ISignalSource& source, int steps) {
    if (steps <= 0) {
        throw std::invalid_argument("Количество шагов моделирования должно быть положительным.");
    }

    std::vector<SimulationPoint> points;
    points.reserve(static_cast<std::size_t>(steps));

    for (int tau = 0; tau < steps; ++tau) {
        const double u = source.sample(tau);
        const double y = model.step(u);

        if (!std::isfinite(y) || std::fabs(y) > kDivergenceLimit) {
            throw SimulationDivergenceError(
                "Расчёт расходится на шаге " + std::to_string(tau + 1) + "."
            );
        }

        points.push_back({tau + 1, u, y});
    }

    return points;
}

void Simulator::writeCsv(
    std::ostream& out,
    const std::vector<SimulationPoint>& points,
    const std::string& modelCsvName,
    const std::string& signalCsvName
) {
    const char* safeModel = resolveModelCsvLabel(modelCsvName);
    const char* safeSignal = resolveSignalCsvLabel(signalCsvName);

    out.imbue(std::locale::classic());
    out << std::setprecision(15);
    out << "step,u_tau,y_next,model,signal\n";

    for (const auto& point : points) {
        out << point.step << ','
            << point.u << ','
            << point.y << ','
            << safeModel << ','
            << safeSignal << '\n';
    }
}
