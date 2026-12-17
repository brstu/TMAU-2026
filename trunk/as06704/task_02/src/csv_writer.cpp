#include "csv_writer.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

namespace {

std::string csvText(const std::string& source) {
    std::string result;
    result.reserve(source.size() + 2);
    result.push_back('"');
    for (const char symbol : source) {
        result.push_back(symbol);
        if (symbol == '"') {
            result.push_back('"');
        }
    }
    result.push_back('"');
    return result;
}

}

bool CsvWriter::save(const std::string& filename,
                     const std::vector<Sample>& samples,
                     const std::string& modelName,
                     const std::string& signalName) {
    std::ofstream destination(filename, std::ios::out | std::ios::binary);
    if (!destination) {
        std::cerr << "Не удалось создать файл " << filename << ".\n";
        return false;
    }

    destination << "tau,u_tau,y_tau,model,signal\n";
    destination << std::setprecision(12);

    const std::string modelField = csvText(modelName);
    const std::string signalField = csvText(signalName);
    for (const auto& row : samples) {
        destination << row.tau << ','
                    << row.input << ','
                    << row.output << ','
                    << modelField << ','
                    << signalField << '\n';
    }

    if (!destination) {
        std::cerr << "Ошибка записи в файл " << filename << ".\n";
        return false;
    }
    return true;
}

void CsvWriter::printTable(const std::vector<Sample>& samples) {
    std::cout << "\nРезультаты моделирования\n"
              << std::fixed << std::setprecision(6)
              << "+--------+----------------+----------------+\n"
              << "| tau    | u_tau          | y_tau          |\n"
              << "+--------+----------------+----------------+\n";

    for (const auto& row : samples) {
        std::cout << "| " << std::setw(6) << row.tau
                  << " | " << std::setw(14) << row.input
                  << " | " << std::setw(14) << row.output << " |\n";
    }
    std::cout << "+--------+----------------+----------------+\n";
}
