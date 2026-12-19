
#include "input_signal.h"
#include "model.h"
#include "simulator.h"

#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

namespace {

    class ProjectDirectoryError : public runtime_error {
    public:
        using runtime_error::runtime_error;
    };

    double readNumber(const string& prompt, double defaultValue) {
        while (true) {
            cout << prompt << " [" << defaultValue << "]: ";
            string line;
            getline(cin, line);
            if (line.empty()) return defaultValue;

            istringstream stream(line);
            if (double value; stream >> value) {
                stream >> ws;
                if (stream.eof() && isfinite(value)) return value;
            }

            cout << "Введите корректное число.\n";
        }
    }

    int readInteger(const string& prompt, int defaultValue, int minimum) {
        while (true) {
            cout << prompt << " [" << defaultValue << "]: ";
            string line;
            getline(cin, line);
            if (line.empty()) return defaultValue;

            istringstream stream(line);
            if (long long value; stream >> value) {
                stream >> ws;
                if (stream.eof() && value >= minimum && value <= 1000000)
                    return static_cast<int>(value);
            }

            cout << "Введите целое число от " << minimum << " до 1000000.\n";
        }
    }

    int readChoice(const string& prompt, int maximum) {
        while (true) {
            cout << prompt;
            string line;
            getline(cin, line);

            istringstream stream(line);
            if (int value; stream >> value) {
                stream >> ws;
                if (stream.eof() && value >= 1 && value <= maximum)
                    return value;
            }

            cout << "Выберите пункт от 1 до " << maximum << ".\n";
        }
    }

    unique_ptr<DynamicModel> chooseModel() {
        cout << "\nВыберите модель:\n";
        cout << "1. Model 1.2 — линейная с задержкой управления\n";
        cout << "2. Model 2.7 — релейная с гистерезисом\n";
        cout << "3. Model 3.5 — гармоническая движущая сила\n";

        const int choice = readChoice("Номер модели: ", 3);

        if (choice == 1) {
            cout << "\nПараметры Model 1.2\n";
            const double a = readNumber("Коэффициент a", 0.8);
            const double b = readNumber("Коэффициент b", 0.5);
            const int k = readInteger("Задержка k", 2, 1);
            return make_unique<DelayModel>(a, b, k);
        }

        if (choice == 2) {
            cout << "\nПараметры Model 2.7\n";
            const double a = readNumber("Коэффициент a", 0.8);
            const double b = readNumber("Коэффициент b", 0.5);
            double epsilon = readNumber("Порог гистерезиса ε", 0.1);

            while (epsilon < 0.0) {
                cout << "Порог не может быть отрицательным.\n";
                epsilon = readNumber("Порог гистерезиса ε", 0.1);
            }

            return make_unique<RelayModel>(a, b, epsilon);
        }

        cout << "\nПараметры Model 3.5\n";
        const double b = readNumber("Коэффициент b", 1.0);
        double dt = readNumber("Шаг интегрирования Δt", 0.1);

        while (dt <= 0.0) {
            cout << "Шаг должен быть больше нуля.\n";
            dt = readNumber("Шаг интегрирования Δt", 0.1);
        }

        return make_unique<DifferentialModel>(b, dt);
    }

    unique_ptr<InputSignal> chooseSignal() {
        cout << "\nВыберите входное воздействие:\n";
        cout << "1. Ступенчатое u(τ) = const\n";
        cout << "2. Импульсное u(0) = 1, далее 0\n";
        cout << "3. Гармоническое u(τ) = sin(τ)\n";

        const int choice = readChoice("Номер воздействия: ", 3);

        if (choice == 1)
            return make_unique<StepSignal>(
                readNumber("Значение постоянного сигнала", 1.0)
            );

        if (choice == 2)
            return make_unique<ImpulseSignal>();

        return make_unique<HarmonicSignal>();
    }

    filesystem::path getExecutablePath() {
#ifdef _WIN32
        wstring buffer(32768, L'\0');

        const DWORD length = GetModuleFileNameW(
            nullptr,
            buffer.data(),
            static_cast<DWORD>(buffer.size())
        );

        if (length == 0 || length >= buffer.size())
            throw ProjectDirectoryError(
                "Не удалось определить расположение исполняемого файла."
            );

        buffer.resize(length);
        return filesystem::path(buffer);
#else
        error_code error;
        filesystem::path executable =
            filesystem::read_symlink("/proc/self/exe", error);

        if (!error) return executable;

        return filesystem::absolute("variant21");
#endif
    }

    filesystem::path getProjectDirectory(
        const filesystem::path& executablePath
    ) {
        const filesystem::path executableDirectory =
            executablePath.parent_path();

        const array<filesystem::path, 4> candidates = {
            executableDirectory,
            executableDirectory.parent_path(),
            executableDirectory.parent_path().parent_path(),
            filesystem::current_path()
        };

        for (const auto& candidate : candidates) {
            if (!candidate.empty() &&
                filesystem::exists(candidate / "plot.py")) {
                return candidate;
            }
        }

        throw ProjectDirectoryError(
            "Не удалось найти папку src с файлом plot.py."
        );
    }

    void createPlot(const filesystem::path& projectDirectory) {
        const filesystem::path scriptPath =
            projectDirectory / "plot.py";

        const filesystem::path csvPath =
            projectDirectory / "experiment.csv";

        if (!filesystem::exists(scriptPath)) {
            cout << "Не найден файл построения графиков: "
                << scriptPath.string() << '\n';
            return;
        }

#ifdef _WIN32
        const wstring scriptArgument =
            L"\"" + scriptPath.wstring() + L"\"";

        const wstring csvArgument =
            L"\"" + csvPath.wstring() + L"\"";

        wstring command =
            L"py -3 " + scriptArgument + L" " + csvArgument;

        int result = _wsystem(command.c_str());

        if (result != 0) {
            command =
                L"python " + scriptArgument + L" " + csvArgument;
            result = _wsystem(command.c_str());
        }
#else
        const string scriptArgument =
            "\"" + scriptPath.string() + "\"";

        const string csvArgument =
            "\"" + csvPath.string() + "\"";

        string command =
            "python3 " + scriptArgument + " " + csvArgument;

        int result = system(command.c_str());

        if (result != 0) {
            command =
                "python " + scriptArgument + " " + csvArgument;
            result = system(command.c_str());
        }
#endif

        if (result != 0) {
            cout << "Не удалось построить график. "
                << "Проверьте установку Python и Matplotlib.\n";
        }
    }

}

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
        const filesystem::path executablePath =
            getExecutablePath();

        const filesystem::path projectDirectory =
            getProjectDirectory(executablePath);

        cout << "==============================================\n";
        cout << "       МОДЕЛИРОВАНИЕ ОБЪЕКТА — ВАРИАНТ 21\n";
        cout << "==============================================\n";

        unique_ptr<DynamicModel> model = chooseModel();
        unique_ptr<InputSignal> signal = chooseSignal();

        const int steps =
            readInteger("Количество шагов n", 50, 1);

        const double initial =
            readNumber("Начальное значение y(0)", 0.0);

        cout << "\nВыбрана модель: "
            << model->number() << " — "
            << model->name() << '\n';

        cout << "Уравнение: "
            << model->formula() << '\n';

        cout << "Вход: "
            << signal->title() << '\n';

        if (const auto* delayed =
            dynamic_cast<const DelayModel*>(model.get())) {

            cout << "\nПроверка устойчивости: z - a = 0, z = "
                << delayed->getA() << '\n';

            cout << "Критерий: |z| < 1.\n";

            if (!delayed->isStable()) {
                cout << "ПРЕДУПРЕЖДЕНИЕ: выбранные коэффициенты "
                    << "приводят к неустойчивой системе.\n";
            }
            else {
                cout << "Система устойчива.\n";
            }
        }

        Simulator simulator;

        const SimulationResult result =
            simulator.run(*model, *signal, steps, initial);

        simulator.printTable(result);

        const filesystem::path csvPath =
            projectDirectory / "experiment.csv";

        simulator.saveCsv(
            csvPath,
            *model,
            *signal,
            result
        );

        cout << "\nТаблица сохранена в "
            << csvPath.string() << '\n';

        cout << "\nПостроение графиков...\n";

        createPlot(projectDirectory);
    }
    catch (const exception& error) {
        cerr << "\nОшибка: " << error.what() << '\n';
        return 1;
    }

    cout << "\nМоделирование завершено.\n";
    return 0;
}
