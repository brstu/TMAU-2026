/** @file main.cpp @brief Интерактивный ввод и пакетный расчёт с выводом CSV. */
#include "control.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr char resultFile[] = "results.csv";

template<class T> T number(const std::string& value) {
    std::istringstream input(value);
    T parsed{};
    if (char extra{}; !(input >> parsed) || (input >> extra)) {
        throw std::invalid_argument("Expected a numeric parameter");
    }
    return parsed;
}
std::string ask(const std::string& prompt, const std::string& fallback) {
    std::cout << prompt << " [" << fallback << "]: ";
    std::string line;
    if (!std::getline(std::cin, line)) throw std::invalid_argument("Input interrupted");
    return line.empty() ? fallback : line;
}
std::vector<std::string> menu() {
    std::vector<std::string> fields;
    fields.push_back(ask("Plant: 1 = 1.10, 2 = 2.4, 3 = 3.8", "1"));
    const auto gains = thermal::preset(static_cast<thermal::Object>(number<int>(fields.front())));
    fields.push_back(ask("Mode A (steps) or B (tolerance)", "A"));
    fields.push_back(ask("Target temperature, C", "21"));
    fields.push_back(ask("Steps / maximum steps", "200"));
    fields.push_back(ask("Tolerance, C", "0.02"));
    fields.push_back(ask("Kp", std::to_string(gains.kp)));
    fields.push_back(ask("Ki", std::to_string(gains.ki)));
    fields.push_back(ask("Kd", std::to_string(gains.kd)));
    return fields;
}

class UnknownStopCondition final : public std::logic_error {
public:
    UnknownStopCondition() : std::logic_error("Unknown stop condition") {}
};

const char* reasonFor(thermal::Stop stop) {
    switch (stop) {
    case thermal::Stop::completed: return "fixed";
    case thermal::Stop::reached: return "tolerance";
    case thermal::Stop::limit: return "limit";
    }
    throw UnknownStopCondition{};
}
}
/// Без аргументов открыть меню. Пакетный порядок аргументов приведён в отчёте.
int main(int argc, char** argv) {
    try {
        const auto f = argc == 1 ? menu() : std::vector<std::string>(argv+1, argv+argc);
        if (f.size() != 8) throw std::invalid_argument("Usage: pid20 plant A|B target steps eps kp ki kd");
        const auto object = static_cast<thermal::Object>(number<int>(f[0]));
        (void)thermal::preset(object);
        if (f[1] != "A" && f[1] != "B") throw std::invalid_argument("Mode must be A or B");
        const thermal::Experiment s{object, f[1]=="A" ? thermal::Mode::fixed : thermal::Mode::tolerance,
            {number<double>(f[5]),number<double>(f[6]),number<double>(f[7])},
            number<double>(f[2]),number<double>(f[4]),number<int>(f[3])};
        const auto result = thermal::run(s);
        std::ofstream out(resultFile);
        thermal::writeCsv(out, s, result);
        out.close();
        if (!out) throw std::ios_base::failure("Cannot finish CSV");
        std::cout << reasonFor(result.stop) << " k=" << result.samples.back().k
                  << " csv=" << resultFile << '\n';
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        return 1;
    }
}
