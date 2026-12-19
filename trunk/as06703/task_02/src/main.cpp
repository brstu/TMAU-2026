
#include "models.h"
#include "StabilityAnalyzer.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <spawn.h>
#include <sys/wait.h>
extern char** environ;
#endif

namespace fs = std::filesystem;
using namespace std;

#ifndef PLOT_SCRIPT_PATH
#define PLOT_SCRIPT_PATH "plot.py"
#endif

class InputException : public runtime_error {
public:
    explicit InputException(const string& message)
        : runtime_error(message) {}
};

class FileSaveException : public runtime_error {
public:
    explicit FileSaveException(const string& message)
        : runtime_error(message) {}
};

static string readLine(const string& prompt) {
    cout << prompt;

    string line;

    if (!getline(cin, line)) {
        throw InputException(
            "Ввод был неожиданно завершён."
        );
    }

    return line;
}

static int readIntDefault(
    const string& prompt,
    int minValue,
    int maxValue,
    int defaultValue
) {
    while (true) {
        string line = readLine(
            prompt + " [" + to_string(defaultValue) + "]: "
        );

        if (line.empty()) {
            return defaultValue;
        }

        istringstream input(line);
        int value;

        if ((input >> value) &&
            (input >> ws).eof() &&
            value >= minValue &&
            value <= maxValue) {
            return value;
        }

        cout << "Ошибка: введите целое число от "
             << minValue << " до " << maxValue
             << " или нажмите Enter для значения по умолчанию.\n";
    }
}

static double readDoubleDefault(
    const string& prompt,
    double defaultValue
) {
    while (true) {
        string line = readLine(
            prompt + " [" + to_string(defaultValue) + "]: "
        );

        if (line.empty()) {
            return defaultValue;
        }

        for (char& ch : line) {
            if (ch == ',') {
                ch = '.';
            }
        }

        istringstream input(line);
        input.imbue(locale::classic());

        double value;

        if ((input >> value) &&
            (input >> ws).eof() &&
            isfinite(value)) {
            return value;
        }

        cout << "Ошибка: введите конечное число "
             << "(разделитель — точка или запятая).\n";
    }
}

static void printTable(
    const vector<Row>& rows,
    const string& modelName,
    const string& signalName
) {
    cout << "\n" << modelName << "\n"
         << signalName << "\n";

    cout << "------------------------------------------------------\n";
    cout << left << setw(10) << "tau"
         << setw(20) << "u_tau"
         << "y_tau\n";

    cout << "------------------------------------------------------\n";
    cout << fixed << setprecision(6);

    for (const Row& row : rows) {
        cout << left << setw(10) << row.tau
             << setw(20) << row.input
             << row.output << '\n';
    }

    cout << "------------------------------------------------------\n";
}

static void saveCsv(
    const vector<Row>& rows,
    const string& fileSuffix
) {
    static const array<string, 3> allowedSuffixes = {
        "step",
        "impulse",
        "harmonic"
    };

    if (find(
        allowedSuffixes.begin(),
        allowedSuffixes.end(),
        fileSuffix
    ) == allowedSuffixes.end()) {
        throw invalid_argument(
            "Недопустимое имя файла результатов."
        );
    }

    const string fileName = "results_" + fileSuffix + ".csv";

    ofstream file(fileName);

    if (!file.is_open()) {
        throw FileSaveException(
            "Не удалось создать файл " + fileName
        );
    }

    file.imbue(locale::classic());
    file << "tau;u_tau;y_tau\n";
    file << setprecision(12);

    for (const Row& row : rows) {
        file << row.tau << ';'
             << row.input << ';'
             << row.output << '\n';
    }

    if (!file.good()) {
        throw FileSaveException(
            "Ошибка записи файла " + fileName
        );
    }
}

static void clearOldResults() {
    for (const char* suffix : {
        "step",
        "impulse",
        "harmonic"
    }) {
        error_code ec;

        fs::remove(
            string("results_") + suffix + ".csv",
            ec
        );

        fs::remove(
            string("plot_data_") + suffix + ".csv",
            ec
        );
    }
}

static unique_ptr<Model> createModel(
    int modelChoice,
    double p1,
    double p2,
    double p3
) {
    if (modelChoice == 1) {
        return make_unique<Model14>(p1, p2);
    }

    if (modelChoice == 2) {
        return make_unique<Model26>(p1, p2, p3);
    }

    return make_unique<Model38>(p1, p2, p3);
}

static bool isAllowedCsv(const string& fileName) {
    static const array<string, 3> allowedFiles = {
        "results_step.csv",
        "results_impulse.csv",
        "results_harmonic.csv"
    };

    return find(
        allowedFiles.begin(),
        allowedFiles.end(),
        fileName
    ) != allowedFiles.end();
}

static int startProcess(
    const string& interpreter,
    const vector<string>& arguments
) {
#ifdef _WIN32
    vector<const char*> argv;

    argv.push_back(interpreter.c_str());

    for (const string& argument : arguments) {
        argv.push_back(argument.c_str());
    }

    argv.push_back(nullptr);

    return static_cast<int>(
        _spawnvp(
            _P_WAIT,
            interpreter.c_str(),
            argv.data()
        )
    );
#else
    vector<char*> argv;

    argv.push_back(
        const_cast<char*>(interpreter.c_str())
    );

    for (const string& argument : arguments) {
        argv.push_back(
            const_cast<char*>(argument.c_str())
        );
    }

    argv.push_back(nullptr);

    pid_t processId = 0;

    int spawnResult = posix_spawnp(
        &processId,
        interpreter.c_str(),
        nullptr,
        nullptr,
        argv.data(),
        environ
    );

    if (spawnResult != 0) {
        return -1;
    }

    int status = 0;

    while (waitpid(processId, &status, 0) == -1) {
        if (errno != EINTR) {
            return -1;
        }
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    return -1;
#endif
}

static int runPlotScript(
    const string& modelId,
    const vector<string>& csvFiles
) {
    fs::path scriptPath(PLOT_SCRIPT_PATH);

    if (!fs::exists(scriptPath) ||
        !fs::is_regular_file(scriptPath)) {
        cerr << "Не найден файл построения графиков: "
             << scriptPath.string() << '\n';

        return -1;
    }

    if (modelId != "Model_1_4" &&
        modelId != "Model_2_6" &&
        modelId != "Model_3_8") {
        throw invalid_argument(
            "Недопустимый идентификатор модели."
        );
    }

    for (const string& fileName : csvFiles) {
        if (!isAllowedCsv(fileName)) {
            throw invalid_argument(
                "Недопустимое имя CSV-файла."
            );
        }
    }

    vector<string> arguments;

    arguments.push_back(scriptPath.string());
    arguments.push_back(modelId);

    for (const string& fileName : csvFiles) {
        arguments.push_back(fileName);
    }

#ifdef _WIN32
    const vector<string> interpreters = {
        "py",
        "python",
        "python3"
    };
#else
    const vector<string> interpreters = {
        "python3",
        "python"
    };
#endif

    for (const string& interpreter : interpreters) {
        cout << "\nЗапуск построения графиков: "
             << interpreter << " ...\n";

        cout.flush();

        int result = startProcess(
            interpreter,
            arguments
        );

        if (result == 0) {
            return 0;
        }
    }

    cerr << "Не удалось запустить plot.py. "
         << "Проверьте установку Python и Matplotlib.\n";

    cerr << "Команда установки Matplotlib: "
         << "py -m pip install matplotlib\n";

    return -1;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    cout << "======================================================\n";
    cout << "       МОДЕЛИРОВАНИЕ ОБЪЕКТА УПРАВЛЕНИЯ\n";
    cout << "                   ВАРИАНТ 4\n";
    cout << "======================================================\n";

    try {
        cout << "\nВыберите модель:\n";
        cout << "1. Model 1.4 — линейная\n";
        cout << "2. Model 2.6 — нелинейная\n";
        cout << "3. Model 3.8 — дифференциальное уравнение\n";

        int modelChoice = readIntDefault(
            "Ваш выбор",
            1,
            3,
            1
        );

        string modelTitle;

        if (modelChoice == 1) {
            modelTitle =
                "Model 1.4 — дискретный интегратор с потерями";
        }
        else if (modelChoice == 2) {
            modelTitle =
                "Model 2.6 — асимметричная полиномиальная модель";
        }
        else {
            modelTitle =
                "Model 3.8 — линейно-квадратичное затухание";
        }

        int n = readIntDefault(
            "Количество шагов симуляции n (1..10000)",
            1,
            10000,
            20
        );

        double p1 = 0.0;
        double p2 = 0.0;
        double p3 = 0.0;
        double yMinusOne = 0.0;
        double yZero = 0.0;
        double dt = 1.0;

        if (modelChoice == 1) {
            cout << "\nПараметры Model 1.4: "
                 << "y(t+1) = a*y(t) + b*(u(t)-u(t-1))\n";

            p1 = readDoubleDefault("Коэффициент a", 0.5);
            p2 = readDoubleDefault("Коэффициент b", 1.0);
            yZero = readDoubleDefault(
                "Начальное значение y(0)",
                0.0
            );
        }
        else if (modelChoice == 2) {
            cout << "\nПараметры Model 2.6: "
                 << "y(t+1) = a1*y(t)^3 - a2*y(t-1) + b*u(t)^2\n";

            p1 = readDoubleDefault("Коэффициент a1", 0.1);
            p2 = readDoubleDefault("Коэффициент a2", 0.2);
            p3 = readDoubleDefault("Коэффициент b", 0.5);

            yMinusOne = readDoubleDefault(
                "Начальное значение y(-1)",
                0.0
            );

            yZero = readDoubleDefault(
                "Начальное значение y(0)",
                0.1
            );
        }
        else {
            cout << "\nПараметры Model 3.8: "
                 << "dy/dt = -a1*y - a2*y^2 + b*u\n";

            p1 = readDoubleDefault("Коэффициент a1", 0.5);
            p2 = readDoubleDefault("Коэффициент a2", 0.1);
            p3 = readDoubleDefault("Коэффициент b", 1.0);

            dt = readDoubleDefault(
                "Шаг интегрирования dt (больше 0)",
                0.1
            );

            while (dt <= 0.0) {
                cout << "Шаг dt должен быть больше нуля.\n";

                dt = readDoubleDefault(
                    "Введите dt",
                    0.1
                );
            }

            yZero = readDoubleDefault(
                "Начальное значение y(0)",
                0.0
            );
        }

        StabilityResult stability;

        if (modelChoice == 1) {
            stability =
                StabilityAnalyzer::analyzeFirstOrder(p1);
        }
        else if (modelChoice == 2) {
            stability =
                StabilityAnalyzer::analyzeSecondOrderNonlinear(
                    p1,
                    p2,
                    p3
                );
        }
        else {
            stability =
                StabilityAnalyzer::analyzeEulerLinearized(
                    p1,
                    p2,
                    p3,
                    dt
                );
        }

        cout << "\n" << stability.message << "\n";

        if (!stability.isStable) {
            cout << "Предупреждение: возможен расходящийся процесс. "
                 << "Симуляция будет выполнена, но результаты могут "
                 << "быть нестабильными.\n";
        }

        cout << "\nВыберите входное воздействие:\n";
        cout << "1. Ступенчатое: u(t) = C\n";
        cout << "2. Импульсное: u(0) = 1, u(t > 0) = 0\n";
        cout << "3. Гармоническое: u(t) = sin(t)\n";

        int signalChoice = readIntDefault(
            "Ваш выбор",
            1,
            3,
            1
        );

        vector<unique_ptr<InputSignal>> signals;

        if (signalChoice == 1) {
            double constantValue = readDoubleDefault(
                "Постоянное значение C для ступенчатого воздействия",
                1.0
            );

            signals.push_back(
                make_unique<StepInput>(constantValue)
            );
        }
        else if (signalChoice == 2) {
            signals.push_back(
                make_unique<ImpulseInput>()
            );
        }
        else {
            signals.push_back(
                make_unique<HarmonicInput>()
            );
        }

        clearOldResults();

        struct Result {
            string signalName;
            string fileSuffix;
            vector<Row> rows;
        };

        vector<Result> results;

        for (const auto& signal : signals) {
            unique_ptr<Model> model = createModel(
                modelChoice,
                p1,
                p2,
                p3
            );

            Result result;

            result.signalName = signal->name();
            result.fileSuffix = signal->fileSuffix();

            result.rows = simulate(
                *model,
                *signal,
                n,
                dt,
                yMinusOne,
                yZero
            );

            results.push_back(std::move(result));
        }

        vector<string> plotFiles;

        for (const Result& result : results) {
            saveCsv(
                result.rows,
                result.fileSuffix
            );

            const string fileName =
                "results_" + result.fileSuffix + ".csv";

            plotFiles.push_back(fileName);

            printTable(
                result.rows,
                modelTitle,
                result.signalName
            );

            cout << "Результаты сохранены в файл: "
                 << fileName << "\n";
        }

        string modelId;

        if (modelChoice == 1) {
            modelId = "Model_1_4";
        }
        else if (modelChoice == 2) {
            modelId = "Model_2_6";
        }
        else {
            modelId = "Model_3_8";
        }

        cout << "\nМоделирование завершено. "
             << "Передача результатов в plot.py...\n";

        cout.flush();

        int plotResult = runPlotScript(
            modelId,
            plotFiles
        );

        if (plotResult == 0) {
            cout << "График построен и сохранён "
                 << "в results_plot.png.\n";
        }
        else {
            cout << "Расчёт завершён, но график "
                 << "автоматически построить не удалось.\n";
        }
    }
    catch (const exception& error) {
        cerr << "\nОшибка: " << error.what() << '\n';
        return 1;
    }

    cout << "\nРабота программы завершена.\n";

    return 0;
}
