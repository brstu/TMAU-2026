#include "CsvLogger.h"

#include <fstream>
#include <iomanip>
#include <locale>

bool CsvLogger::write(const std::string& path, const std::vector<SimulationRow>& rows) {
    std::ofstream file(path);
    if (!file.is_open()) {
        return false;
    }

    file.imbue(std::locale::classic());
    file << "step,time,target,output,error,command\n";
    file << std::setprecision(12);

    for (const SimulationRow& row : rows) {
        file << row.step << ','
             << row.time << ','
             << row.target << ','
             << row.output << ','
             << row.error << ','
             << row.command << '\n';
    }

    return true;
}
