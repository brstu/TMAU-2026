
#include <array>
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

#ifdef _WIN32
#include <windows.h>
#include <process.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

using namespace std;
namespace fs = std::filesystem;

#ifndef PLOT_SCRIPT_PATH
#define PLOT_SCRIPT_PATH "plot.py"
#endif

enum class CsvKind {
    Step,
    Impulse,
    Harmonic
};

enum class ModelKind {
    Linear,
    Nonlinear,
    Differential
};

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

static const char* csvSuffix(CsvKind kind) {
    switch (kind) {
    case CsvKind::Step:
        return "step";
    case CsvKind::Impulse:
        return "impulse";
    case CsvKind::Harmonic:
        return "harmonic";
    }

    throw invalid_argument("Недопустимый тип воздействия.");
}

static const char* modelId(ModelKind model) {
    switch (model) {
    case ModelKind::Linear:
        return "Model_1_4";
    case ModelKind::Nonlinear:
        return "Model_2_6";
    case ModelKind::Differential:
        return "Model_3_8";
    }

    throw invalid_argument("Недопустимый тип модели.");
}

static string cleanText(const string& value) {
    string result;
    result.reserve(value.size());

    for (unsigned char ch : value) {
        if (ch >= 32 && ch != 127) {
            result += static_cast<char>(ch);
        } else if (ch == '\t') {
            result += ' ';
        }
    }

    return result;
}

class InputSignal {
public:
    virtual ~InputSignal() = default;
    virtual double value(int tau) const = 0;
    virtual string name() const = 0;
    virtual CsvKind fileKind() const = 0;
};

class StepInput : public InputSignal {
private:
    double constantValue;

public:
    explicit StepInput(double value)
        : constantValue(value) {}

    double value(int) const override {
        return constantValue;
    }

    string name() const override {
        return "Ступенчатое воздействие";
    }

    CsvKind fileKind() const override {
        return CsvKind::Step;
    }
};

class ImpulseInput : public InputSignal {
public:
    double value(int tau) const override {
        return tau == 0 ? 1.0 : 0.0;
    }

    string name() const override {
        return "Импульсное воздействие";
    }

    CsvKind fileKind() const override {
        return CsvKind::Impulse;
    }
};

class HarmonicInput : public InputSignal {
public:
    double value(int tau) const override {
        return sin(static_cast<double>(tau));
    }

    string name() const override {
        return "Гармоническое воздействие";
    }

    CsvKind fileKind() const override {
        return CsvKind::Harmonic;
    }
};

class Model {
private:
    double previousOutput = 0.0;
    double currentOutput = 0.0;

protected:
    double currentOutputValue() const noexcept {
        return currentOutput;
    }

    double previousOutputValue() const noexcept {
        return previousOutput;
    }

    virtual double calculateNext(
        int tau,
        double input,
        double dt
    ) = 0;

    virtual void resetInternal() noexcept {
        // Базовая модель не содержит дополнительных внутренних состояний для сброса.
    }

public:
    virtual ~Model() = default;

    virtual string name() const = 0;

    void initialize(double yMinusOne, double yZero) {
        previousOutput = yMinusOne;
        currentOutput = yZero;
        resetInternal();
    }

    double advance(int tau, double input, double dt) {
        double nextOutput = calculateNext(tau, input, dt);

        if (!isfinite(nextOutput)) {
            throw overflow_error(
                "Получено слишком большое или неопределённое значение y."
            );
        }

        previousOutput = currentOutput;
        currentOutput = nextOutput;

        return currentOutput;
    }
};

class Model14 : public Model {
private:
    double a;
    double b;
    double previousInput = 0.0;

protected:
    double calculateNext(
        int,
        double input,
        double
    ) override {
        double result =
            a * currentOutputValue() +
            b * (input - previousInput);

        previousInput = input;

        return result;
    }

    void resetInternal() noexcept override {
        previousInput = 0.0;
    }

public:
    Model14(double aValue, double bValue)
        : a(aValue), b(bValue) {}

    string name() const override {
        return "Model 1.4 — дискретный интегратор с потерями";
    }

    double coefficientA() const {
        return a;
    }
};

class Model26 : public Model {
private:
    double a1;
    double a2;
    double b;

protected:
    double calculateNext(
        int,
        double input,
        double
    ) override {
        double y = currentOutputValue();

        return a1 * y * y * y
            - a2 * previousOutputValue()
            + b * input * input;
    }

public:
    Model26(
        double a1Value,
        double a2Value,
        double bValue
    ) : a1(a1Value), a2(a2Value), b(bValue) {}

    string name() const override {
        return "Model 2.6 — асимметричная полиномиальная модель";
    }
};

class Model38 : public Model {
private:
    double a1;
    double a2;
    double b;

protected:
    double calculateNext(
        int,
        double input,
        double dt
    ) override {
        double y = currentOutputValue();

        double derivative =
            -a1 * y - a2 * y * y + b * input;

        return y + dt * derivative;
    }

public:
    Model38(
        double a1Value,
        double a2Value,
        double bValue
    ) : a1(a1Value), a2(a2Value), b(bValue) {}

    string name() const override {
        return "Model 3.8 — линейно-квадратичное затухание";
    }
};

struct Row {
    int tau;
    double input;
    double output;
};

struct SimulationResult {
    string signalName;
    CsvKind fileKind;
    vector<Row> rows;
};

class InputClosedError : public runtime_error {
public:
    InputClosedError()
        : runtime_error("Ввод был неожиданно завершён.") {}
};

class FileOpenError : public runtime_error {
public:
    explicit FileOpenError(const string& fileName)
        : runtime_error(
            "Не удалось создать файл " + cleanText(fileName)
        ) {}
};

static string readLine(const string& prompt) {
    cout << cleanText(prompt);

    string line;

    if (!getline(cin, line)) {
        throw InputClosedError();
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
             << "(десятичный разделитель — точка или запятая).\n";
    }
}

static void printTable(
    const vector<Row>& rows,
    const string& modelName,
    const string& signalName
) {
    const string safeModelName = cleanText(modelName);
    const string safeSignalName = cleanText(signalName);

    cout << "\n" << safeModelName
         << "\n" << safeSignalName << "\n";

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
        throw FileOpenError(fileName);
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
        throw FileOpenError(fileName);
    }
}

static vector<Row> simulate(
    Model& model,
    const InputSignal& signal,
    int n,
    double dt,
    double yMinusOne,
    double yZero
) {
    model.initialize(yMinusOne, yZero);

    vector<Row> rows;
    rows.reserve(static_cast<size_t>(n) + 1);

    rows.push_back({
        0,
        signal.value(0),
        yZero
    });

    for (int tau = 0; tau < n; ++tau) {
        double input = signal.value(tau);

        double nextOutput = model.advance(
            tau,
            input,
            dt
        );

        rows.push_back({
            tau + 1,
            signal.value(tau + 1),
            nextOutput
        });
    }

    return rows;
}

static void clearOldResults() {
    const array<CsvKind, 3> kinds = {
        CsvKind::Step,
        CsvKind::Impulse,
        CsvKind::Harmonic
    };

    for (CsvKind kind : kinds) {
        error_code ec;

        fs::remove(csvFileName(kind), ec);

        string plotFileName = "plot_data_";
        plotFileName += csvSuffix(kind);
        plotFileName += ".csv";

        ec.clear();
        fs::remove(plotFileName, ec);
    }
}

static unique_ptr<Model> createModel(
    ModelKind modelChoice,
    double p1,
    double p2,
    double p3
) {
    switch (modelChoice) {
    case ModelKind::Linear:
        return make_unique<Model14>(p1, p2);

    case ModelKind::Nonlinear:
        return make_unique<Model26>(p1, p2, p3);

    case ModelKind::Differential:
        return make_unique<Model38>(p1, p2, p3);
    }

    throw invalid_argument("Недопустимый тип модели.");
}

static unique_ptr<InputSignal> createSignal(
    CsvKind kind,
    double constantValue
) {
    switch (kind) {
    case CsvKind::Step:
        return make_unique<StepInput>(constantValue);

    case CsvKind::Impulse:
        return make_unique<ImpulseInput>();

    case CsvKind::Harmonic:
        return make_unique<HarmonicInput>();
    }

    throw invalid_argument("Недопустимый тип воздействия.");
}

static int startProcess(
    const string& interpreter,
    const vector<string>& arguments
) {
    vector<string> argumentStorage;
    argumentStorage.reserve(arguments.size() + 1);

    argumentStorage.emplace_back(interpreter);

    for (const string& argument : arguments) {
        argumentStorage.emplace_back(argument);
    }

#ifdef _WIN32
    vector<const char*> argv;
    argv.reserve(argumentStorage.size() + 1);

    for (const string& argument : argumentStorage) {
        argv.emplace_back(argument.c_str());
    }

    argv.emplace_back(nullptr);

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
        argv.emplace_back(argument.data());
    }

    argv.emplace_back(nullptr);

    pid_t processId = fork();

    if (processId < 0) {
        return -1;
    }

    if (processId == 0) {
        execvp(interpreter.c_str(), argv.data());
        _exit(127);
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

    error_code ec;

    if (!fs::is_regular_file(scriptPath, ec) || ec) {
        cerr << "Не найден файл построения графиков.\n";
        return -1;
    }

    vector<string> arguments;

    arguments.emplace_back(scriptPath.string());
    arguments.emplace_back(modelId(model));

    for (CsvKind kind : csvFiles) {
        arguments.emplace_back(csvFileName(kind));
    }

#ifdef _WIN32
    const array<string, 3> interpreters = {
        "py",
        "python",
        "python3"
    };
#else
    const array<string, 2> interpreters = {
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

        ModelKind selectedModel;

        if (modelChoice == 1) {
            selectedModel = ModelKind::Linear;
        } else if (modelChoice == 2) {
            selectedModel = ModelKind::Nonlinear;
        } else {
            selectedModel = ModelKind::Differential;
        }

        double p1 = 0.0;
        double p2 = 0.0;
        double p3 = 0.0;
        double yMinusOne = 0.0;
        double yZero = 0.0;
        double dt = 1.0;

        int n = readIntDefault(
            "Количество шагов симуляции n (1..10000)",
            1,
            10000,
            20
        );

        if (selectedModel == ModelKind::Linear) {
            cout << "\nПараметры Model 1.4: "
                 << "y(t+1) = a*y(t) + b*(u(t)-u(t-1))\n";

            p1 = readDoubleDefault("Коэффициент a", 0.5);
            p2 = readDoubleDefault("Коэффициент b", 1.0);

            yZero = readDoubleDefault(
                "Начальное значение y(0)",
                0.0
            );
        } else if (selectedModel == ModelKind::Nonlinear) {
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
        } else {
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

        unique_ptr<Model> model = createModel(
            selectedModel,
            p1,
            p2,
            p3
        );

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

        CsvKind selectedSignal;

        if (signalChoice == 1) {
            selectedSignal = CsvKind::Step;
        } else if (signalChoice == 2) {
            selectedSignal = CsvKind::Impulse;
        } else {
            selectedSignal = CsvKind::Harmonic;
        }

        double constantValue = 1.0;

        if (selectedSignal == CsvKind::Step) {
            constantValue = readDoubleDefault(
                "Постоянное значение C для ступенчатого воздействия",
                1.0
            );
        }

        clearOldResults();

        unique_ptr<InputSignal> signal = createSignal(
            selectedSignal,
            constantValue
        );

        SimulationResult result;

        result.signalName = signal->name();
        result.fileKind = signal->fileKind();

        result.rows = simulate(
            *model,
            *signal,
            n,
            dt,
            yMinusOne,
            yZero
        );

        saveCsv(
            result.rows,
            result.fileKind
        );

        printTable(
            result.rows,
            model->name(),
            result.signalName
        );

        cout << "Результаты сохранены в файл: "
             << csvFileName(result.fileKind) << '\n';

        vector<CsvKind> plotFiles;
        plotFiles.emplace_back(result.fileKind);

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
        } else {
            cout << "Расчёт завершён, но график "
                 << "автоматически построить не удалось.\n";
        }
    } catch (const exception& error) {
        cerr << "\nОшибка: "
             << cleanText(error.what()) << '\n';

        return 1;
    }

    cout << "\nРабота программы завершена.\n";

    return 0;
}
