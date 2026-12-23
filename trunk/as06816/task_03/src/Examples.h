#ifndef EXAMPLES_H
#define EXAMPLES_H
#include "Application.h"
#include <filesystem>

/** @brief Ошибка сохранения отчётного эксперимента. */
class ExampleWriteError : public std::runtime_error {
public:
    explicit ExampleWriteError(const std::string& name)
        : std::runtime_error("Cannot write example: " + name) {}
};

/** @brief Воспроизводит отчётные эксперименты для моделей варианта 14. */
inline int generateExamples(const std::filesystem::path& dir, std::ostream& out) {
    std::filesystem::create_directories(dir);
    auto save = [&](const std::string& name, int modelId, double g,
                    const PIDParameters& params, std::size_t steps = 100) {
        auto model = makeModel(modelId);
        PIDController pid(params);
        SimulationConfig cfg;
        cfg.setpoint = g;
        cfg.maxSteps = steps;
        auto result = runSimulation(*model, pid, cfg);
        if (!writeSimulationCsv(dir / (name + ".csv"), result))
            throw ExampleWriteError(name);
        out << name << ": " << result.points.size() - 1 << " steps, "
            << "y=" << result.points.back().y << ", e=" << result.points.back().e << '\n';
    };
    save("p", 2, 0.5, {1., 0., 0., -10., 10.});
    save("pi_slow", 2, 0.5, {1., 0.2, 0., -10., 10.});
    save("pi", 2, 0.5, {1., 0.5, 0., -10., 10.});
    save("pid_g0_5", 2, 0.5, defaultPID("2.8"));
    save("pid_g0_35", 2, 0.35, defaultPID("2.8"));
    save("pid_g0_45", 2, 0.45, defaultPID("2.8"));
    save("linear_g0_5", 1, 0.5, defaultPID("1.4"), 150);
    save("diff_g1", 3, 1., defaultPID("3.2"), 100);
    save("diff_g3", 3, 3., defaultPID("3.2"), 100);
    save("diff_g5", 3, 5., defaultPID("3.2"), 100);
    return 0;
}
#endif
