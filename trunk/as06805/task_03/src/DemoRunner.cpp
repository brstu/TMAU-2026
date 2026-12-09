#include "DemoRunner.h"

#include <iomanip>
#include <ostream>
#include <string_view>
#include <utility>

#include "Simulation.h"

namespace tmau::control {

namespace {

/**
 * @brief Необязательные параметры сценария режима Б.
 */
struct ScenarioOptions {
    SimulationMode mode = SimulationMode::FixedSteps;  ///< Режим моделирования.
    int steps = 150;                                   ///< Шаги режима А.
    double epsilon = 0.01;                             ///< Порог режима Б.
    int settleHold = 5;                                ///< Подтверждение установления.
    int maxSteps = 3000;                               ///< Лимит режима Б.
};

void addScenario(std::vector<DemoScenario>& scenarios,
                 std::string_view name,
                 PlantKind plant,
                 ControllerLaw law,
                 PidGains gains,
                 double setpoint,
                 const ScenarioOptions& options = {}) {
    const PlantDefaults& defaults = defaultsFor(plant);
    DemoScenario scenario;
    scenario.name = name;
    scenario.plant = plant;
    scenario.mode = options.mode;
    scenario.law = law;
    scenario.gains = gains;
    scenario.setpoint = setpoint;
    scenario.steps = options.steps;
    scenario.epsilon = options.epsilon;
    scenario.settleHold = options.settleHold;
    scenario.maxSteps = options.maxSteps;
    scenario.sampleTime = defaults.sampleTime;
    scenario.uMin = 0.0;
    scenario.uMax = 10.0;
    scenarios.push_back(std::move(scenario));
}

}  // namespace

std::vector<DemoScenario> buildDemoScenarios() {
    std::vector<DemoScenario> scenarios;

    const PidGains linear = defaultsFor(PlantKind::LinearSecondOrder).gains;
    const PidGains friction = defaultsFor(PlantKind::Friction).gains;
    const PidGains ode = defaultsFor(PlantKind::FirstOrderOde).gains;

    // 1. Переходные процессы при трёх заданиях.
    addScenario(scenarios, "linear_sp1", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, linear, 1.0);
    addScenario(scenarios, "linear_sp2", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, linear, 2.0);
    addScenario(scenarios, "linear_sp3", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, linear, 3.0);

    addScenario(scenarios, "friction_sp08", PlantKind::Friction,
                ControllerLaw::PID, friction, 0.8);
    addScenario(scenarios, "friction_sp15", PlantKind::Friction,
                ControllerLaw::PID, friction, 1.5);
    addScenario(scenarios, "friction_sp22", PlantKind::Friction,
                ControllerLaw::PID, friction, 2.2);

    addScenario(scenarios, "ode_sp1", PlantKind::FirstOrderOde,
                ControllerLaw::PID, ode, 1.0);
    addScenario(scenarios, "ode_sp2", PlantKind::FirstOrderOde,
                ControllerLaw::PID, ode, 2.0);
    addScenario(scenarios, "ode_sp3", PlantKind::FirstOrderOde,
                ControllerLaw::PID, ode, 3.0);

    // 2. Сравнение P / PI / PID при одинаковом Kp.
    addScenario(scenarios, "linear_p", PlantKind::LinearSecondOrder,
                ControllerLaw::P, {linear.kp, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "linear_pi", PlantKind::LinearSecondOrder,
                ControllerLaw::PI, {linear.kp, linear.ki, 0.0}, 2.0);
    addScenario(scenarios, "linear_pid", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, linear, 2.0);

    addScenario(scenarios, "friction_p", PlantKind::Friction,
                ControllerLaw::P, {friction.kp, 0.0, 0.0}, 1.5);
    addScenario(scenarios, "friction_pi", PlantKind::Friction,
                ControllerLaw::PI, {friction.kp, friction.ki, 0.0}, 1.5);
    addScenario(scenarios, "friction_pid", PlantKind::Friction,
                ControllerLaw::PID, friction, 1.5);

    addScenario(scenarios, "ode_p", PlantKind::FirstOrderOde,
                ControllerLaw::P, {ode.kp, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "ode_pi", PlantKind::FirstOrderOde,
                ControllerLaw::PI, {ode.kp, ode.ki, 0.0}, 2.0);
    addScenario(scenarios, "ode_pid", PlantKind::FirstOrderOde,
                ControllerLaw::PID, ode, 2.0);

    // 3. Режим Б: остановка по |e| <= epsilon.
    const ScenarioOptions modeB{SimulationMode::UntilSettled, 150, 0.01, 5, 3000};
    addScenario(scenarios, "linear_modeB", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, linear, 2.0, modeB);
    addScenario(scenarios, "friction_modeB", PlantKind::Friction,
                ControllerLaw::PID, friction, 1.5, modeB);
    addScenario(scenarios, "ode_modeB", PlantKind::FirstOrderOde,
                ControllerLaw::PID, ode, 2.0, modeB);

    // 4. Пошаговая настройка: P -> PI -> PID.
    // 4.1. Линейная модель: подбор Kp, затем Ki, затем Kd.
    addScenario(scenarios, "tune_linear_p_1", PlantKind::LinearSecondOrder,
                ControllerLaw::P, {0.2, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_p_2", PlantKind::LinearSecondOrder,
                ControllerLaw::P, {0.4, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_p_3", PlantKind::LinearSecondOrder,
                ControllerLaw::P, {0.5, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_p_4", PlantKind::LinearSecondOrder,
                ControllerLaw::P, {0.8, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_pi_1", PlantKind::LinearSecondOrder,
                ControllerLaw::PI, {0.5, 0.05, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_pi_2", PlantKind::LinearSecondOrder,
                ControllerLaw::PI, {0.5, 0.1, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_pi_3", PlantKind::LinearSecondOrder,
                ControllerLaw::PI, {0.5, 0.2, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_pi_4", PlantKind::LinearSecondOrder,
                ControllerLaw::PI, {0.5, 0.3, 0.0}, 2.0);
    addScenario(scenarios, "tune_linear_pid_1", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, {0.5, 0.2, 0.005}, 2.0);
    addScenario(scenarios, "tune_linear_pid_2", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, {0.5, 0.2, 0.02}, 2.0);
    addScenario(scenarios, "tune_linear_pid_3", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, {0.5, 0.2, 0.05}, 2.0);
    addScenario(scenarios, "tune_linear_pid_4", PlantKind::LinearSecondOrder,
                ControllerLaw::PID, {0.5, 0.2, 0.2}, 2.0);

    // 4.2. Нелинейная модель с трением.
    addScenario(scenarios, "tune_friction_p_1", PlantKind::Friction,
                ControllerLaw::P, {1.0, 0.0, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_p_2", PlantKind::Friction,
                ControllerLaw::P, {2.0, 0.0, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_p_3", PlantKind::Friction,
                ControllerLaw::P, {3.0, 0.0, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_p_4", PlantKind::Friction,
                ControllerLaw::P, {4.0, 0.0, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_pi_1", PlantKind::Friction,
                ControllerLaw::PI, {2.5, 0.05, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_pi_2", PlantKind::Friction,
                ControllerLaw::PI, {2.5, 0.1, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_pi_3", PlantKind::Friction,
                ControllerLaw::PI, {2.5, 0.2, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_pi_4", PlantKind::Friction,
                ControllerLaw::PI, {2.5, 0.3, 0.0}, 1.5);
    addScenario(scenarios, "tune_friction_pid_1", PlantKind::Friction,
                ControllerLaw::PID, {2.5, 0.3, 0.01}, 1.5);
    addScenario(scenarios, "tune_friction_pid_2", PlantKind::Friction,
                ControllerLaw::PID, {2.5, 0.3, 0.05}, 1.5);
    addScenario(scenarios, "tune_friction_pid_3", PlantKind::Friction,
                ControllerLaw::PID, {2.5, 0.3, 0.1}, 1.5);
    addScenario(scenarios, "tune_friction_pid_4", PlantKind::Friction,
                ControllerLaw::PID, {2.5, 0.3, 0.2}, 1.5);

    // 4.3. Модель дифференциального уравнения.
    addScenario(scenarios, "tune_ode_p_1", PlantKind::FirstOrderOde,
                ControllerLaw::P, {1.0, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_p_2", PlantKind::FirstOrderOde,
                ControllerLaw::P, {2.0, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_p_3", PlantKind::FirstOrderOde,
                ControllerLaw::P, {3.0, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_p_4", PlantKind::FirstOrderOde,
                ControllerLaw::P, {4.0, 0.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_pi_1", PlantKind::FirstOrderOde,
                ControllerLaw::PI, {2.0, 0.3, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_pi_2", PlantKind::FirstOrderOde,
                ControllerLaw::PI, {2.0, 0.6, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_pi_3", PlantKind::FirstOrderOde,
                ControllerLaw::PI, {2.0, 1.0, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_pi_4", PlantKind::FirstOrderOde,
                ControllerLaw::PI, {2.0, 1.5, 0.0}, 2.0);
    addScenario(scenarios, "tune_ode_pid_1", PlantKind::FirstOrderOde,
                ControllerLaw::PID, {2.0, 1.5, 0.01}, 2.0);
    addScenario(scenarios, "tune_ode_pid_2", PlantKind::FirstOrderOde,
                ControllerLaw::PID, {2.0, 1.5, 0.05}, 2.0);
    addScenario(scenarios, "tune_ode_pid_3", PlantKind::FirstOrderOde,
                ControllerLaw::PID, {2.0, 1.5, 0.1}, 2.0);
    addScenario(scenarios, "tune_ode_pid_4", PlantKind::FirstOrderOde,
                ControllerLaw::PID, {2.0, 1.5, 0.2}, 2.0);

    return scenarios;
}

DemoRunner::DemoRunner(std::filesystem::path outputDirectory)
    : outputDirectory_(std::move(outputDirectory)) {}

std::vector<SummaryRecord> DemoRunner::run(std::ostream& log) const {
    const auto scenarios = buildDemoScenarios();
    std::vector<SummaryRecord> records;
    records.reserve(scenarios.size());

    std::error_code error;
    std::filesystem::create_directories(outputDirectory_, error);
    if (error) {
        throw DemoError("DemoRunner: cannot create directory " +
                        outputDirectory_.string() + ": " + error.message());
    }

    log << "Демонстрационные сценарии: " << scenarios.size() << "\n";
    int index = 0;
    for (const DemoScenario& scenario : scenarios) {
        ++index;
        log << "[" << std::setw(2) << index << "/" << scenarios.size() << "] "
            << std::left << std::setw(22) << scenario.name << std::right;

        SimulationConfig config;
        config.plant = scenario.plant;
        config.mode = scenario.mode;
        config.controller.gains = scenario.gains;
        config.controller.sampleTime = scenario.sampleTime;
        config.controller.limits = {scenario.uMin, scenario.uMax};
        config.setpoint = scenario.setpoint;
        config.steps = scenario.steps;
        config.epsilon = scenario.epsilon;
        config.settleHold = scenario.settleHold;
        config.maxSteps = scenario.maxSteps;

        auto plant = createPlant(scenario.plant, scenario.sampleTime);
        ClosedLoopSimulator simulator(std::move(plant), config);
        const SimulationResult result = simulator.run();

        const std::filesystem::path file =
            outputDirectory_ / (scenario.name + ".csv");
        writeSimulationCsv(file, result);

        SummaryRecord record;
        record.scenario = scenario.name;
        record.plant = toString(scenario.plant);
        record.mode = toString(scenario.mode);
        record.law = toString(scenario.law);
        record.setpoint = scenario.setpoint;
        record.gains = scenario.gains;
        record.sampleCount = static_cast<int>(result.samples.size());
        record.duration = result.duration;
        record.metrics = result.metrics;
        record.stoppedByTolerance = result.stoppedByTolerance;
        record.termination = result.terminationReason;
        record.file = file.filename().string();
        records.push_back(record);

        log << "  y=" << std::fixed << std::setprecision(4)
            << result.metrics.finalOutput
            << "  e=" << std::setprecision(6)
            << result.metrics.steadyStateError
            << "  IAE=" << std::setprecision(4)
            << result.metrics.iae
            << "  n=" << result.samples.size() << "\n";
    }

    const std::filesystem::path summary = outputDirectory_ / "summary.csv";
    writeSummaryCsv(summary, records);
    log << "Сводная таблица: " << summary.string() << "\n";
    return records;
}

}  // namespace tmau::control
