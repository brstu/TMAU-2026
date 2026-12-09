#include "Simulator.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

namespace {

std::string sanitizeCsvCell(const std::string& value) {
    std::string clean;
    clean.reserve(value.size());
    for (const unsigned char ch : value) {
        if (ch >= 0x20U && ch != 0x7FU && ch != ',') {
            clean.push_back(static_cast<char>(ch));
        }
    }
    return clean;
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
    const std::string safeModel = sanitizeCsvCell(modelCsvName);
    const std::string safeSignal = sanitizeCsvCell(signalCsvName);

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
