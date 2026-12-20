#ifndef INPUT_H
#define INPUT_H

#include <cstdlib>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>

class InputEnded : public std::runtime_error {
public:
    InputEnded() : std::runtime_error("Ввод завершён.") {}
};

/** @brief Читает целое число в заданном диапазоне, повторяя ввод при ошибке. */
inline int readInt(const std::string& prompt, int minValue, int maxValue,
                   std::istream& input, std::ostream& output) {
    while (true) {
        output << prompt;
        std::string line;
        if (!std::getline(input, line)) throw InputEnded();
        std::istringstream in(line);
        int value;
        std::string rest;
        if (in >> value && !(in >> rest) && value >= minValue && value <= maxValue)
            return value;
        output << "Ошибка: нужно целое число от " << minValue << " до " << maxValue << "\n";
    }
}

/** @brief Читает конечное вещественное число; пустая строка выбирает значение по умолчанию. */
inline double readCoef(const std::string& name, double defaultValue,
                       double minValue, double maxValue,
                       std::istream& input, std::ostream& output) {
    while (true) {
        output << "  " << name << " [" << defaultValue << "]: ";
        std::string line;
        if (!std::getline(input, line)) throw InputEnded();
        if (line.empty()) return defaultValue;
        std::istringstream in(line);
        double value;
        if (std::string rest; in >> value && !(in >> rest) && std::isfinite(value) && value >= minValue && value <= maxValue)
            return value;
        output << "  Ошибка: нужно число от " << minValue << " до " << maxValue
               << " (дробная часть через точку)\n";
    }
}

inline double readCoef(const std::string& name, double defaultValue,
                       std::istream& input, std::ostream& output) {
    return readCoef(name, defaultValue, -1000.0, 1000.0, input, output);
}


#endif
