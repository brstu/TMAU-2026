
#include "models.h"
#include "StabilityAnalyzer.h"

#include <cerrno>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <utility>

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <spawn.h>
#include <sys/types.h>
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
    using runtime_error::runtime_error;
};

class FileSaveException : public runtime_error {
public:
    using runtime_error::runtime_error;
};

enum class ModelKind {
    Linear,
    Nonlinear,
    Differential
};

enum class CsvKind {
    Step,
    Impulse,
    Harmonic
};

static string modelName(ModelKind model) {
    switch (model) {
    case ModelKind::Linear:
        return "Model 1.4 — дискретный интегратор с потерями";

    case ModelKind::Nonlinear:
        return "Model 2.6 — асимметричная полиномиальная модель";

    case ModelKind::Differential:
        return "Model 3.8 — линейно-квадратичное затухание";
    }

    throw invalid_argument("Недопустимый тип модели.");
}

static string modelId(ModelKind model) {
    switch (model) {
    case ModelKind::Linear:
        return "Model_1_4";

    case ModelKind::Nonlinear:
        return "Model_2_6";

    case ModelKind::Differential:
        return "Model_3_8";
    }

    throw invalid_argument("Недопустимый идентификатор модели.");
}

static const char* csvFileName(CsvKind kind) {
    switch (kind) {
    case CsvKind::Step:
        return "results_step.csv";

    case CsvKind::Impulse:
        return "results_impulse.csv";

    case CsvKind::Harmonic:
        return "results_harmonic.csv";
    }

    throw invalid_argument("Недопустимый тип CSV-файла.");
}

static string readLine(const string& prompt) {
    cout << prompt;

    string line;

    if (!getline(cin, line)) {
        throw InputException("Ввод был неожиданно завершён.");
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

        if (int value;
            (input >> value) &&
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

        if (double value;
            (input >> value) &&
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
    const string& modelTitle,
    const string& signalName
) {
    cout << "\n" << modelTitle << "\n"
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
    CsvKind kind
) {
    const char* fileName = csvFileName(kind);

    ofstream file(
        fileName,
        ios::out | ios::trunc
    );

    if (!file.is_open()) {
        throw FileSaveException(
            string("Не удалось создать файл ") + fileName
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

    file.close();

    if (file.fail()) {
        throw FileSaveException(
            string("Ошибка записи файла ") + fileName
        );
    }
}

static void clearOldResults() {
    const CsvKind kinds[] = {
        CsvKind::Step,
        CsvKind::Impulse,
        CsvKind::Harmonic
    };

    for (CsvKind kind : kinds) {
        error_code ec;

        fs::remove(csvFileName(kind), ec);

        string plotFileName = "plot_data_";
        switch (kind) {
        case CsvKind::Step:
            plotFileName += "step.csv";
            break;

        case CsvKind::Impulse:
            plotFileName += "impulse.csv";
            break;

        case CsvKind::Harmonic:
            plotFileName += "harmonic.csv";
            break;
        }

        ec.clear();
        fs::remove(plotFileName, ec);
    }
}

static unique_ptr<Model> createModel(
    ModelKind model,
    double p1,
    double p2,
    double p3
) {
    switch (model) {
    case ModelKind::Linear:
        return make_unique<Model14>(p1, p2);

    case ModelKind::Nonlinear:
        return make_unique<Model26>(p1, p2, p3);

    case ModelKind::Differential:
        return make_unique<Model38>(p1, p2, p3);
    }

    throw invalid_argument("Недопустимый тип модели.");
}

static int startProcess(
    const string& interpreter,
    const vector<string>& arguments
) {
    vector<string> argumentStorage;
    argumentStorage.reserve(arguments.size() + 1);

    argumentStorage.push_back(interpreter);

    for (const string& argument : arguments) {
        argumentStorage.push_back(argument);
    }

#ifdef _WIN32
    vector<const char*> argv;
    argv.reserve(argumentStorage.size() + 1);

    for (const string& argument : argumentStorage) {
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
    argv.reserve(argumentStorage.size() + 1);

    for (string& argument : argumentStorage) {
        argv.push_back(argument.data());
    }

    argv.push_back(nullptr);

    pid_t processId = 0;

    if (int spawnResult = posix_spawnp(
            &processId,
            interpreter.c_str(),
            nullptr,
            nullptr,
            argv.data(),
            environ
        );
        spawnResult != 0) {
        return -1;
    }

    int status = 0;
    pid_t waitResult = 0;

    do {
        waitResult = waitpid(processId, &status, 0);
    } while (waitResult == -1 && errno == EINTR);

    if (waitResult == -1) {
        return -1;
    }

    if (WIFEXITED(status)) {
        return WEXITSTATUS(status);
    }

    return -1;
#endif
}

static int runPlotScript(
    ModelKind model,
    const vector<CsvKind>& csvFiles
) {
    const fs::path scriptPath(PLOT_SCRIPT_PATH);

    if (!fs::exists(scriptPath) ||
        !fs::is_regular_file(scriptPath)) {
        cerr << "Не найден файл построения графиков: "
             << scriptPath.string() << '\n';

        return -1;
    }

    vector<string> arguments;

    arguments.push_back(scriptPath.string());
    arguments.push_back(modelId(model));

    for (CsvKind kind : csvFiles) {
        arguments.push_back(csvFileName(kind));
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

        if (int result = startProcess(interpreter, arguments);
            result == 0) {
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

        ModelKind selectedModel;

        if (modelChoice == 1) {
            selectedModel = ModelKind::Linear;
        }
        else if (modelChoice == 2) {
            selectedModel = ModelKind::Nonlinear;
        }
        else {
            selectedModel = ModelKind::Differential;
        }

        const string modelTitle = modelName(selectedModel);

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

        if (selectedModel == ModelKind::Linear) {
            cout << "\nПараметры Model 1.4: "
                 << "y(t+1) = a*y(t) + b*(u(t)-u(t-1))\n";

            p1 = readDoubleDefault("Коэффициент a", 0.5);
            p2 = readDoubleDefault("Коэффициент b", 1.0);

            yZero = readDoubleDefault(
                "Начальное значение y(0)",
                0.0
            );
        }
        else if (selectedModel == ModelKind::Nonlinear) {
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

        if (selectedModel == ModelKind::Linear) {
            stability =
                StabilityAnalyzer::analyzeFirstOrder(p1);
        }
        else if (selectedModel == ModelKind::Nonlinear) {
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

        unique_ptr<InputSignal> signal;
        CsvKind selectedCsv;

        if (signalChoice == 1) {
            double constantValue = readDoubleDefault(
                "Постоянное значение C для ступенчатого воздействия",
                1.0
            );

            signal = make_unique<StepInput>(constantValue);
            selectedCsv = CsvKind::Step;
        }
        else if (signalChoice == 2) {
            signal = make_unique<ImpulseInput>();
            selectedCsv = CsvKind::Impulse;
        }
        else {
            signal = make_unique<HarmonicInput>();
            selectedCsv = CsvKind::Harmonic;
        }

        clearOldResults();

        unique_ptr<Model> model = createModel(
            selectedModel,
            p1,
            p2,
            p3
        );

        vector<Row> rows = simulate(
            *model,
            *signal,
            n,
            dt,
            yMinusOne,
            yZero
        );

        saveCsv(rows, selectedCsv);

        printTable(
            rows,
            modelTitle,
            signal->name()
        );

        const char* fileName = csvFileName(selectedCsv);

        cout << "Результаты сохранены в файл: "
             << fileName << "\n";

        vector<CsvKind> plotFiles;
        plotFiles.push_back(selectedCsv);

        cout << "\nМоделирование завершено. "
             << "Передача результатов в plot.py...\n";

        cout.flush();

        int plotResult = runPlotScript(
            selectedModel,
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
