#include "app.hpp"

#include "console.hpp"
#include "pid.hpp"
#include "results.hpp"
#include "simulator.hpp"


int runApp(std::istream& in, std::ostream& out, const std::filesystem::path& docDir,
           const std::filesystem::path& plotScript) {
    Console console(in, out);

    const int modelChoice = console.readChoice("Объект: 1 - Model 1.6, 2 - Model 2.10, 3 - Model 3.4. Выбор: ", MODEL_COUNT);
    const auto model = console.createModel(modelChoice);
    const double setpoint = console.readDouble("Заданное значение g", DEFAULT_SETPOINT);
    const PidGains gains = console.readGains(modelChoice);
    const auto [uMin, uMax] = console.readLimits();
    const SimConfig config = console.readConfig();

    PidController pid(gains, model->sampleTime(), uMin, uMax);
    const SimResult result = simulate(*model, pid, setpoint, config);
    printTable(out, model->name(), result.samples);

    if (config.mode == Mode::Tolerance) {
        if (result.converged) {
            out << "\nДостигнуто |e| <= " << config.epsilon << " на шаге " << result.samples.back().tau << ".\n";
        } else {
            out << "\nТребуемая точность не достигнута за " << MAX_STEPS << " шагов.\n";
        }
    }

    const auto csv = docDir / "results.csv";
    if (!saveCsv(csv, model->name(), result.samples)) {
        out << "Не удалось сохранить файл " << csv << "\n";

        return 1;
    }
    if (!plotScript.empty() && !plotResults(plotScript, csv)) {
        out << "Не удалось построить график. Установите: pip install matplotlib\n";
    }

    return 0;
}
