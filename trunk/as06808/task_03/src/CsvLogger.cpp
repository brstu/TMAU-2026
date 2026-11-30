#include "CsvLogger.h"

#include <fstream>
#include <sstream>

std::string CsvLogger::toCsv(const std::vector<ControlSample>& samples) {
    std::ostringstream out;
    out << "tau;setpoint;y;u;error\n";
    for (const ControlSample& sample : samples) {
        out << sample.tau << ';' << sample.setpoint << ';' << sample.y << ';' << sample.u << ';'
            << sample.error << '\n';
    }
    return out.str();
}

bool CsvLogger::save(const std::string& path, const std::vector<ControlSample>& samples) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    file << "\xEF\xBB\xBF" << toCsv(samples);
    return file.good();
}
