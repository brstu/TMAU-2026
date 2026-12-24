#include "simulation.hpp"
#include <array>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace lab {
namespace {
class ConsoleError final : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

template<typename T>
T ask(std::istream& in, std::ostream& out, const char* label, T fallback,
      T low, T high) {
    for (;;) {
        out << label << " [" << fallback << "]: ";
        std::string line;
        if (!std::getline(in, line)) {
            throw ConsoleError("Ввод прерван");
        }
        if (line.empty()) {
            return fallback;
        }
        std::istringstream parser(line);
        T value{};
        if (char extra{}; (parser >> value) && !(parser >> extra) && value >= low && value <= high) {
            return value;
        }
        out << "Введите число от " << low << " до " << high << ".\n";
    }
}

Model parameters(int choice, std::istream& in, std::ostream& out) {
    const auto coefficient = [&in, &out](const char* name, double value) {
        return ask(in, out, name, value, -1e6, 1e6);
    };
    if (choice == 1) {
        return Linear{coefficient("a1", 0.8), coefficient("b1", 0.5), coefficient("b2", 0.2)};
    }
    if (choice == 2) {
        return Logarithmic{coefficient("a", 0.7), coefficient("b", 0.8)};
    }
    return Decay{coefficient("a1", 0.5), coefficient("a2", 0.05), coefficient("b", 1.0),
                 ask(in, out, "Шаг Эйлера", 0.1, 1e-6, 10.0)};
}
}

int console(std::istream& in, std::ostream& screen, std::ostream& csv) {
    try {
        const int choice = ask(in, screen, "Модель (1 — 1.10, 2 — 2.4, 3 — 3.8)", 1, 1, 3);
        const int mode = ask(in, screen, "Сигнал (1 — ступень, 2 — импульс, 3 — синус)", 1, 1, 3);
        const double initial = ask(in, screen, "y(0)", 0.0, -1000.0, 1000.0);
        const double level = mode == 1 ? ask(in, screen, "Уровень ступени", 1.0, -1e6, 1e6) : 1.0;
        const Model model = parameters(choice, in, screen);
        const int steps = ask(in, screen, "Количество шагов", 20, 1, 100000);
        constexpr std::array<const char*, 3> names = {"1.10", "2.4", "3.8"};
        constexpr std::array<const char*, 3> signals = {"Ступень", "Импульс", "Синус"};
        screen << '\n';
        csv << "Model;Input;Tau;Time;u_tau;y_tau\n" << std::setprecision(17);
        const auto writeRow = [&screen, &csv, choice, mode, &names, &signals](const Sample& s) {
            if (s.k == 0) {
                screen << "k\tВремя\tu[k]\ty[k]\n";
            }
            screen << s.k << '\t' << s.time << '\t' << s.input << '\t' << s.output << '\n';
            csv << names[choice-1] << ';' << signals[mode-1] << ';' << s.k << ';'
                << s.time << ';' << s.input << ';' << s.output << '\n';
        };
        const bool ok = simulate(model, steps, initial, makeSignal(static_cast<Mode>(mode), level),
                                 writeRow, screen);
        if (!csv.flush()) {
            throw ConsoleError("Ошибка записи simulation.csv");
        }
        screen << "Данные сохранены в simulation.csv\n";
        return ok ? 0 : 1;
    } catch (const ConsoleError& error) {
        screen << error.what() << '\n';
        return 1;
    }
}
}
