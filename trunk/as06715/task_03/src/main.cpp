#include "model.h"
#include "pid_controller.h"
#include "simulator.h"

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <locale>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

namespace {

    // Возвращает значение, если строка — корректное double, иначе nullopt.
    // Внутри используются конкретные catch-блоки: stod бросает ровно эти два типа.
    optional<double> parseDouble(const string& line) {
        if (line.empty()) return nullopt;
        try {
            size_t used = 0;
            if (double v = stod(line, &used);
                used == line.size() && isfinite(v)) {
                return v;
            }
        }
        catch (const invalid_argument&) { return nullopt; }
        catch (const out_of_range&) { return nullopt; }
        return nullopt;
    }

    // Возвращает целое в [minimum, maximum], иначе nullopt.
    optional<long long> parseLongLong(const string& line,
        long long minimum,
        long long maximum) {
        if (line.empty()) return nullopt;
        try {
            size_t used = 0;
            if (long long v = stoll(line, &used);
                used == line.size() && v >= minimum && v <= maximum) {
                return v;
            }
        }
        catch (const invalid_argument&) { return nullopt; }
        catch (const out_of_range&) { return nullopt; }
        return nullopt;
    }

    double readNumber(const string& prompt, double defaultValue) {
        while (true) {
            cout << prompt << " [" << defaultValue << "]: ";
            string line;
            getline(cin, line);
            if (line.empty()) return defaultValue;

            if (auto v = parseDouble(line); v.has_value()) return *v;
            cout << "Введите корректное число.\n";
        }
    }

    int readInteger(const string& prompt, int defaultValue, int minimum) {
        while (true) {
            cout << prompt << " [" << defaultValue << "]: ";
            string line;
            getline(cin, line);
            if (line.empty()) return defaultValue;

            if (auto v = parseLongLong(line, minimum, 1000000); v.has_value())
                return static_cast<int>(*v);
            cout << "Введите целое число от " << minimum << " до 1000000.\n";
        }
    }

    int readChoice(const string& prompt, int maximum) {
        while (true) {
            cout << prompt;
            string line;
            getline(cin, line);

            if (auto v = parseLongLong(line, 1, maximum); v.has_value())
                return static_cast<int>(*v);
            cout << "Выберите пункт от 1 до " << maximum << ".\n";
        }
    }

    unique_ptr<DynamicModel> chooseModel() {
        cout << "\nВыберите объект управления:\n";
        cout << "1. Model 1.2 — линейная с задержкой управления\n";
        cout << "2. Model 2.7 — релейная с гистерезисом\n";
        cout << "3. Model 3.5 — гармоническая движущая сила\n";

        const int c = readChoice("Номер модели: ", 3);

        if (c == 1) {
            cout << "\nПараметры Model 1.2\n";
            const double a = readNumber("a", 0.8);
            const double b = readNumber("b", 0.5);
            const int k = readInteger("Задержка k", 2, 1);
            return make_unique<DelayModel>(a, b, k);
        }
        if (c == 2) {
            cout << "\nПараметры Model 2.7\n";
            const double a = readNumber("a", 0.8);
            const double b = readNumber("b", 0.5);
            double eps = readNumber("ε", 0.1);
            while (eps < 0.0) {
                cout << "Порог не может быть отрицательным.\n";
                eps = readNumber("ε", 0.1);
            }
            return make_unique<RelayModel>(a, b, eps);
        }

        cout << "\nПараметры Model 3.5\n";
        const double b = readNumber("b", 1.0);
        double dt = readNumber("Δt (шаг метода Эйлера)", 0.1);
        while (dt <= 0.0) {
            cout << "Шаг должен быть больше нуля.\n";
            dt = readNumber("Δt", 0.1);
        }
        return make_unique<DifferentialModel>(b, dt);
    }

    PidParameters choosePid(const DynamicModel& model) {
        PidParameters p;

        if (dynamic_cast<const DifferentialModel*>(&model)) {
            p.kp = 0.3;
            p.ki = 0.0;
            p.kd = 0.0;
            p.minimum = -3.14;
            p.maximum = 3.14;
        }
        else if (dynamic_cast<const RelayModel*>(&model)) {
            p.kp = 0.5;
            p.ki = 0.05;
            p.kd = 0.0;
            p.minimum = -100.0;
            p.maximum = 100.0;
        }
        else {
            p.kp = 0.3;
            p.ki = 0.05;
            p.kd = 0.0;
            p.minimum = -100.0;
            p.maximum = 100.0;
        }

        cout << "\n=== Параметры ПИД-регулятора ===\n";
        p.kp = readNumber("Kp", p.kp);
        p.ki = readNumber("Ki", p.ki);
        p.kd = readNumber("Kd", p.kd);
        p.minimum = readNumber("Нижний предел u", p.minimum);
        p.maximum = readNumber("Верхний предел u", p.maximum);

        while (p.minimum >= p.maximum) {
            cout << "Нижний предел должен быть меньше верхнего.\n";
            p.minimum = readNumber("Нижний предел u", -100.0);
            p.maximum = readNumber("Верхний предел u", 100.0);
        }
        return p;
    }

    SimulationConfig chooseConfig(double defaultSetpoint) {
        SimulationConfig cfg;
        cfg.setpoint = readNumber("Задание w", defaultSetpoint);
        cfg.initialValue = readNumber("Начальное y(0)", 0.0);
        cfg.dt = readNumber("Шаг квантования Δt", 1.0);
        while (cfg.dt <= 0.0) {
            cout << "Δt должен быть > 0.\n";
            cfg.dt = readNumber("Шаг квантования Δt", 1.0);
        }

        cout << "\nРежим симуляции:\n";
        cout << "1. A — фиксированное число шагов n\n";
        cout << "2. B — до |e| ≤ ε на заданном числе шагов подряд\n";

        if (const int mode = readChoice("Режим: ", 2); mode == 1) {
            cfg.stopOnError = false;
            cfg.maxSteps = readInteger("Количество шагов n", 80, 1);
        }
        else {
            cfg.stopOnError = true;
            cfg.maxSteps = readInteger("Максимум шагов", 500, 1);
            cfg.errorTolerance = readNumber("Допуск |e| ≤ ε", 0.01);
            while (cfg.errorTolerance <= 0.0) {
                cout << "Допуск должен быть > 0.\n";
                cfg.errorTolerance = readNumber("Допуск |e| ≤ ε", 0.01);
            }
            cfg.consecutiveSteps = readInteger(
                "Сколько шагов подряд |e| ≤ ε", 3, 1);
        }
        return cfg;
    }

    filesystem::path getExecutablePath() {
#ifdef _WIN32
        wstring buffer(32768, L'\0');
        const DWORD length = GetModuleFileNameW(
            nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0 || length >= buffer.size())
            throw SimulationException("Не удалось определить путь к exe.");
        buffer.resize(length);
        return filesystem::path(buffer);
#else
        error_code ec;
        auto exe = filesystem::read_symlink("/proc/self/exe", ec);
        if (!ec) return exe;
        return filesystem::absolute("variant21");
#endif
    }

    // Цикл: условие зависит только от счётчика i, а не от dir.
    // Все выходы — через return, break отсутствует.
    filesystem::path findProjectRoot(const filesystem::path& exePath) {
        const filesystem::path fallback = exePath.parent_path();
        filesystem::path dir = fallback;
        if (dir.empty()) return fallback;

        for (int i = 0; i < 8; ++i) {
            if (filesystem::exists(dir / "CMakeLists.txt") &&
                filesystem::exists(dir / "src" / "plot.py"))
                return dir;

            const auto parent = dir.parent_path();
            if (parent == dir) return fallback;
            dir = parent;
        }
        return fallback;
    }

    void createPlot(const filesystem::path& scriptPath,
        const filesystem::path& csvPath) {
        if (!filesystem::exists(scriptPath)) {
            cout << "Не найден plot.py: " << scriptPath.string() << '\n';
            return;
        }
#ifdef _WIN32
        const wstring s = L"\"" + scriptPath.wstring() + L"\"";
        const wstring c = L"\"" + csvPath.wstring() + L"\"";
        wstring cmd = L"py -3 " + s + L" " + c;
        int rc = _wsystem(cmd.c_str());
        if (rc != 0) {
            cmd = L"python " + s + L" " + c;
            rc = _wsystem(cmd.c_str());
        }
#else
        const string s = "\"" + scriptPath.string() + "\"";
        const string c = "\"" + csvPath.string() + "\"";
        string cmd = "python3 " + s + " " + c;
        int rc = system(cmd.c_str());
        if (rc != 0) {
            cmd = "python " + s + " " + c;
            rc = system(cmd.c_str());
        }
#endif
        if (rc != 0)
            cout << "Не удалось построить график. "
            "Проверьте Python и Matplotlib.\n";
    }

} // namespace

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    setlocale(LC_ALL, ".UTF8");
#else
    setlocale(LC_ALL, "");
#endif
    cin.imbue(locale::classic());
    cout.imbue(locale::classic());

    try {
        const auto exePath = getExecutablePath();
        const auto projectRoot = findProjectRoot(exePath);
        const auto srcDir = projectRoot / "src";
        const auto docDir = projectRoot / "doc";
        filesystem::create_directories(docDir);

        cout << "==============================================\n";
        cout << "   САУ с ПИД-регулятором — ВАРИАНТ 21\n";
        cout << "==============================================\n";

        auto model = chooseModel();

        double defaultW = 1.0;
        if (const auto* relay = dynamic_cast<const RelayModel*>(model.get())) {
            if (std::abs(1.0 - relay->getA()) > 1e-9) {
                defaultW = relay->getB() / (1.0 - relay->getA());
                cout << "\nДля Model 2.7 равновесное задание w = b/(1-a) = "
                    << defaultW << "\n";
            }
        }

        const auto pidParams = choosePid(*model);
        const auto cfg = chooseConfig(defaultW);

        cout << "\nМодель: " << model->number() << " — " << model->name() << '\n';
        cout << "Уравнение: " << model->formula() << '\n';
        cout << "ПИД: Kp=" << pidParams.kp
            << " Ki=" << pidParams.ki
            << " Kd=" << pidParams.kd
            << " u ∈ [" << pidParams.minimum << ", " << pidParams.maximum << "]\n";
        cout << "Задание w=" << cfg.setpoint
            << ", y(0)=" << cfg.initialValue
            << ", Δt=" << cfg.dt << '\n';

        cout << "\n=== Анализ устойчивости объекта ===\n";
        cout << model->stabilityInfo() << '\n';
        if (!model->isStable())
            cout << "*** ПРЕДУПРЕЖДЕНИЕ: ОБЪЕКТ НЕУСТОЙЧИВ ***\n";
        cout << "=================================\n\n";

        PIDController pid(pidParams);
        Simulator simulator;
        const auto result = simulator.run(*model, pid, cfg);
        simulator.printTable(result);

        const auto csvPath = docDir / "experiment.csv";
        simulator.saveCsv(csvPath, *model, result);
        cout << "\nТаблица сохранена: " << csvPath.string() << '\n';

        cout << "\nПостроение графиков...\n";
        createPlot(srcDir / "plot.py", csvPath);
    }
    catch (const exception& e) {
        cerr << "\nОшибка: " << e.what() << '\n';
        return 1;
    }

    cout << "\nМоделирование завершено.\n";
    return 0;
}