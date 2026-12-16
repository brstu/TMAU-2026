#include "csv_writer.h"
#include <fstream>
#include <iomanip>
#include <iostream>

bool CsvWriter::save(const std::string& filename, const std::vector<Sample>& samples) {
    std::ofstream file(filename);
    if (!file) return false;
    file << "step,setpoint,error,control,output\n" << std::setprecision(12);
    for (const auto& s : samples)
        file << s.tau << ',' << s.setpoint << ',' << s.error << ','
             << s.control << ',' << s.output << '\n';
    return file.good();
}
void CsvWriter::print(const std::vector<Sample>& samples) {
    std::cout << "\nРезультаты моделирования\n";
    std::cout << "+------+------------+------------+------------+------------+\n";
    std::cout << "| шаг  | заданное   | ошибка     | управление | выход      |\n";
    std::cout << "+------+------------+------------+------------+------------+\n";
    std::cout << std::fixed << std::setprecision(4);
    for (const auto& s : samples)
        std::cout << "| " << std::setw(4) << s.tau << " | "
                  << std::setw(10) << s.setpoint << " | "
                  << std::setw(10) << s.error << " | "
                  << std::setw(10) << s.control << " | "
                  << std::setw(10) << s.output << " |\n";
    std::cout << "+------+------------+------------+------------+------------+\n";
}
