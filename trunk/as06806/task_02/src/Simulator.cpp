#include "Simulator.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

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
            throw std::runtime_error(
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
    out.imbue(std::locale::classic());
    out << std::setprecision(15);
    out << "step,u_tau,y_next,model,signal\n";

    for (const auto& point : points) {
        out << point.step << ','
            << point.u << ','
            << point.y << ','
            << modelCsvName << ','
            << signalCsvName << '\n';
    }
}
