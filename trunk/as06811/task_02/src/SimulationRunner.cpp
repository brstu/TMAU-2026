#include "SimulationRunner.h"

#include <cmath>
#include <iomanip>
#include <locale>
#include <ostream>
#include <stdexcept>

WaveformSource::WaveformSource(WaveformKind kind, double amplitude)
    : kind_(kind), amplitude_(amplitude) {
    if (!std::isfinite(amplitude)) {
        throw std::invalid_argument("Амплитуда входного сигнала должна быть конечным числом.");
    }
}

double WaveformSource::evaluate(int stepIndex) const {
    if (stepIndex < 0) {
        throw std::invalid_argument("Индекс шага tau не может быть отрицательным.");
    }
    switch (kind_) {
        case WaveformKind::Step:
            return amplitude_;
        case WaveformKind::Impulse:
            return (stepIndex == 0) ? amplitude_ : 0.0;
        case WaveformKind::Harmonic:
            return amplitude_ * std::sin(static_cast<double>(stepIndex));
    }
    return 0.0;
}

std::string WaveformSource::csvName() const {
    switch (kind_) {
        case WaveformKind::Step:
            return "Step";
        case WaveformKind::Impulse:
            return "Impulse";
        case WaveformKind::Harmonic:
            return "Harmonic";
    }
    return "Unknown";
}

std::string WaveformSource::title() const {
    switch (kind_) {
        case WaveformKind::Step:
            return "ступенчатое";
        case WaveformKind::Impulse:
            return "импульсное";
        case WaveformKind::Harmonic:
            return "гармоническое";
    }
    return "неизвестное";
}

std::vector<StepRecord> SimulationRunner::run(ControlModel& model, const InputSource& input, int steps) {
    if (steps <= 0) {
        throw std::invalid_argument("Количество шагов должно быть положительным.");
    }

    model.reset();
    std::vector<StepRecord> records;
    records.reserve(static_cast<std::size_t>(steps));

    for (int tau = 0; tau < steps; ++tau) {
        const double u = input.evaluate(tau);
        const double y = model.nextValue(u);
        if (!std::isfinite(y) || std::fabs(y) > kMaxFiniteOutput) {
            throw std::runtime_error("Процесс расходится (превышен допустимый порог вывода).");
        }
        records.push_back(StepRecord{tau + 1, u, y});
    }
    return records;
}

void SimulationRunner::writeCsv(
    std::ostream& out,
    const std::vector<StepRecord>& records,
    const std::string& modelCsvName,
    const std::string& signalCsvName
) {
    out.imbue(std::locale::classic());
    out << "step,u_tau,y_next,model,signal\n" << std::setprecision(15);
    for (const auto& rec : records) {
        out << rec.stepNumber << ',' << rec.input << ',' << rec.output << ','
            << modelCsvName << ',' << signalCsvName << '\n';
    }
}
