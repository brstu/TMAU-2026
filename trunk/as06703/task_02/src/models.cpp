#include "models.h"

std::vector<Row> simulate(
    Model& model,
    const InputSignal& signal,
    int n,
    double dt,
    double yMinusOne,
    double yZero
) {
    model.initialize(yMinusOne, yZero);

    std::vector<Row> rows;
    rows.reserve(static_cast<std::size_t>(n) + 1);

    rows.push_back({ 0, signal.value(0), yZero });

    for (int tau = 0; tau < n; ++tau) {
        double input = signal.value(tau);
        double nextOutput = model.advance(tau, input, dt);

        rows.push_back({
            tau + 1,
            signal.value(tau + 1),
            nextOutput
        });
    }

    return rows;
}