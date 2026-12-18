#include "ResultWriter.h"

#include <fstream>
#include <iomanip>
#include <ostream>
#include <string>

void ResultWriter::printTable(std::ostream& out, const SimulationResult& result) {
    out << std::left << std::setw(12) << "Шаг t+1"
        << std::setw(18) << "Вход u(t)"
        << std::setw(20) << "Выход y(t+1)" << '\n';
    out << std::string(50, '-') << '\n';

    const auto steps = static_cast<int>(result.input.size());
    out << std::fixed << std::setprecision(6);
    for (int tau = 0; tau < steps; ++tau) {
        out << std::left << std::setw(12) << tau + 1
            << std::setw(18) << result.input[static_cast<std::size_t>(tau)]
            << std::setw(20) << result.output[static_cast<std::size_t>(tau + 1)] << '\n';
    }
}

bool ResultWriter::writeCsv(const std::string& path,
                            const SimulationResult& result,
                            const std::string& modelName,
                            const std::string& signalName) {
    std::ofstream csv(path);
    if (!csv.is_open()) {
        return false;
    }

    csv << "step,input_u,output_y,model_name,signal_name\n" << std::setprecision(12);
    const auto steps = static_cast<int>(result.input.size());
    for (int tau = 0; tau < steps; ++tau) {
        csv << tau + 1 << ','
            << result.input[static_cast<std::size_t>(tau)] << ','
            << result.output[static_cast<std::size_t>(tau + 1)] << ','
            << modelName << ','
            << signalName << '\n';
    }
    return true;
}
