#include "ConsoleTable.h"

#include <iomanip>
#include <ostream>

namespace tmau::control {

void printSimulationTable(std::ostream& out,
                          const SimulationResult& result,
                          std::size_t maxRows) {
    out << " step |     time_s |   setpoint |     output |    control |      error | sat\n";
    out << "------+------------+------------+------------+------------+------------+-----\n";

    const std::size_t total = result.samples.size();
    const bool truncated = maxRows > 0 && total > maxRows;
    const std::size_t head = truncated ? maxRows / 2 : total;
    const std::size_t tail = truncated ? maxRows - head : 0;

    auto printRow = [&out](const Sample& sample) {
        out << std::setw(5) << sample.index << " | "
            << std::setw(10) << std::fixed << std::setprecision(4) << sample.time << " | "
            << std::setw(10) << sample.setpoint << " | "
            << std::setw(10) << sample.output << " | "
            << std::setw(10) << sample.control << " | "
            << std::setw(10) << sample.error << " | "
            << std::setw(3) << (sample.saturated ? "yes" : "no") << '\n';
    };

    for (std::size_t i = 0; i < head && i < total; ++i) {
        printRow(result.samples[i]);
    }
    if (truncated && total > head + tail) {
        out << " ...  |        ... |        ... |        ... |        ... |        ... | ...\n";
    }
    if (tail > 0) {
        for (std::size_t i = total - tail; i < total; ++i) {
            printRow(result.samples[i]);
        }
    }
}

void printMetrics(std::ostream& out, const QualityMetrics& metrics) {
    out << "\n--- Показатели качества ---\n";
    out << std::fixed << std::setprecision(4);
    out << "Перерегулирование:          " << std::setprecision(2)
        << metrics.overshootPercent << " %\n";
    out << "Время установления (2 %):   " << std::setprecision(3)
        << metrics.settlingTime << " с"
        << (metrics.settled ? "" : " (не достигнуто)") << "\n";
    out << "Установившаяся ошибка:      " << std::setprecision(6)
        << metrics.steadyStateError << "\n";
    out << "IAE:                        " << std::setprecision(6)
        << metrics.iae << "\n";
    out << "ISE:                        " << std::setprecision(6)
        << metrics.ise << "\n";
    out << "max |u|:                    " << std::setprecision(4)
        << metrics.maxAbsControl << "\n";
    out << "Шагов с насыщением:         " << metrics.saturatedSteps << "\n";
    out << "Последний выход y:          " << std::setprecision(6)
        << metrics.finalOutput << "\n";
}

}  // namespace tmau::control
