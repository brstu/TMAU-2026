#include "CsvWriter.h"

#include <fstream>
#include <sstream>

std::string CsvWriter::toCsv(const std::vector<Sample>& samples) {
    std::ostringstream out;
    out << "tau;u;y\n";
    for (const Sample& sample : samples) {
        out << sample.tau << ';' << sample.u << ';' << sample.y << '\n';
    }
    return out.str();
}

bool CsvWriter::write(const std::string& path, const std::vector<Sample>& samples) {
    std::ofstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    // BOM нужен, чтобы Excel корректно открыл файл с кириллицей.
    file << "\xEF\xBB\xBF";
    file << toCsv(samples);

    return file.good();
}
