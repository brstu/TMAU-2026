#pragma once
#include <cmath>
#include <istream>
#include <ostream>
#include <sstream>
#include <string>

// Проверяемый ввод: потоки передаются извне, поэтому функции можно тестировать без консоли.
inline bool readIntValue(std::istream& in, std::ostream& out,
                         const std::string& prompt, int minValue,
                         int maxValue, int& result) {
    out << prompt;
    std::string line;
    if (!std::getline(in, line)) return false;
    std::istringstream parser(line);
    int value{};
    std::string extra;
    if (parser >> value && !(parser >> extra) && value >= minValue && value <= maxValue) {
        result = value;
        return true;
    }
    out << "Введите целое число от " << minValue << " до " << maxValue << ".\n";
    return false;
}

inline bool readDoubleValue(std::istream& in, std::ostream& out,
                            const std::string& prompt, double defaultValue,
                            bool positive, double& result) {
    out << prompt;
    std::string line;
    if (!std::getline(in, line)) return false;
    if (line.empty()) { result = defaultValue; return true; }
    std::istringstream parser(line);
    double value{};
    std::string extra;
    if (parser >> value && !(parser >> extra) && std::isfinite(value) && (!positive || value > 0.0)) {
        result = value;
        return true;
    }
    out << (positive ? "Введите положительное число.\n" : "Введите корректное число.\n");
    return false;
}
