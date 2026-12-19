#include "Model.h"
#include "PIDController.h"
#include "Simulation.h"
#include "ResponseMetrics.h"
#include "PIDTuner.h"

#include <array>
#include <iomanip>
#include <iostream>
#include <vector>

/** @brief Parameters of a fixed reproducible PID tuning experiment. */
struct ExperimentCase {
    const char* label;
    const char* csvFile;
    double setpoint;
    double kp;
    double ki;
    double kd;
};

/** @brief Searches the same gain grid for all three controlled plants. */
void printTuningResults() {
    const LinearModel18 linear(0.5, 0.2, 0.3, 0.1);
    const NonlinearModel210 nonlinear(0.8, 0.2);
    const DifferentialModel32 differential(0.5);

    const std::array<const Model*, 3> plants{{&linear, &nonlinear, &differential}};
    std::vector<PIDGains> candidates;
    for (double kp : {0.5, 1.0, 2.0}) {
        for (double ki : {0.0, 0.1, 0.5}) {
            for (double kd : {0.0, 0.01}) {
                candidates.push_back({kp, ki, kd});
            }
        }
    }

    SimulationConfig config;
    config.steps = 400;
    const TuningOptions options;

    std::cout << "\nAutomatic gain search: " << candidates.size()
              << " combinations per plant\n";
    for (const Model* plant : plants) {
        const auto result = tunePID(*plant, config, candidates, options);
        std::cout << plant->name() << '\n'
                  << "Kp = " << result.gains.kp
                  << "; Ki = " << result.gains.ki
                  << "; Kd = " << result.gains.kd
                  << "; MAE = " << result.metrics.meanAbsoluteError
                  << "; final error = " << result.metrics.finalAbsoluteError
                  << "; evaluated = " << result.evaluatedCandidates
                  << "; rejected = " << result.rejectedCandidates << '\n';
    }
}

/** @brief Runs a series of experiments for sequential PID tuning and setpoint changes. */
int main() {
    const LinearModel18 model(0.5, 0.2, 0.3, 0.1);
    constexpr std::array<ExperimentCase, 5> cases{{
        {"P", "experiment_p.csv", 1.0, 1.0, 0.0, 0.0},
        {"PI", "experiment_pi.csv", 1.0, 1.0, 0.1, 0.0},
        {"PID", "experiment_pid.csv", 1.0, 1.0, 0.1, 0.01},
        {"PID-low", "experiment_low.csv", 0.5, 1.0, 0.1, 0.01},
        {"PID-high", "experiment_high.csv", 1.5, 1.0, 0.1, 0.01}
    }};

    std::cout << std::fixed << std::setprecision(5)
              << "Mode        Setpoint    Final output  Final error   MAE       RMSE      IAE       Settling step\n";

    for (const auto& experiment : cases) {
        SimulationConfig config;
        config.mode = SimulationMode::FixedSteps;
        config.steps = 400;
        config.deltaT = 0.1;
        config.setpoint = experiment.setpoint;

        PIDController controller(experiment.kp, experiment.ki, experiment.kd, -5.0, 5.0);
        const auto points = runPIDSimulation(model, controller, config);

        const auto metrics = evaluateResponse(points, config.deltaT, 0.05);

        std::cout << std::left << std::setw(12) << experiment.label
                  << std::setw(12) << experiment.setpoint
                  << std::setw(14) << points.back().output
                  << std::setw(14) << metrics.finalAbsoluteError
                  << std::setw(10) << metrics.meanAbsoluteError
                  << std::setw(10) << metrics.rootMeanSquareError
                  << std::setw(10) << metrics.integralAbsoluteError;
        if (metrics.settlingStep.has_value()) {
            std::cout << metrics.settlingStep.value();
        } else {
            std::cout << "not reached";
        }
        std::cout << '\n';

        if (!savePIDCsv(points, model.name(), experiment.csvFile)) {
            std::cerr << "Cannot save experiment data.\n";
            return 1;
        }
    }

    SetpointSchedule schedule(0.5);
    schedule.addChange(101, 1.5);
    schedule.addChange(251, 1.0);
    SimulationConfig config;
    config.steps = 400;
    PIDController controller(2.0, 0.5, 0.0);
    const auto trace = runPIDSimulation(model, controller, config, schedule);
    if (!savePIDCsv(trace, model.name(), "experiment_schedule.csv")) {
        std::cerr << "Cannot save scheduled response.\n";
        return 1;
    }
    std::cout << "Scheduled response: experiment_schedule.csv\n";
    printTuningResults();
    return 0;
}
