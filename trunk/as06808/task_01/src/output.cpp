#include "output.hpp"

#include <fstream>
#include <iomanip>
#include <ostream>

void printTable(std::ostream& out, const std::vector<Point>& table) {
    out << std::setw(6) << "tau" << std::setw(16) << "u" << std::setw(16) << "y" << '\n';
    out << std::string(38, '=') << '\n';

    out << std::fixed << std::setprecision(4);
    for (const Point& row : table) {
        out << std::setw(6) << row.step << std::setw(16) << row.input << std::setw(16)
            << row.output << '\n';
    }
}

bool saveCsv(const std::string& path, const std::vector<Point>& table) {
    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return false;
    }

    file << "tau;u;y\n";
    for (const Point& row : table) {
        file << row.step << ';' << row.input << ';' << row.output << '\n';
    }

    return file.good();
}
