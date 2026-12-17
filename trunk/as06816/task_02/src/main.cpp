#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "DiscreteIntegrator.h"
#include "StabilityAnalyzer.h"
#include "InputSignal.h"
#include "Simulation.h"
#include "LogisticModel.h"
#include "InputDriveModel.h"
#include "ConsoleInput.h"
#include "Application.h"

// Чтение строки; при конце ввода (EOF) программа завершается
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nВвод завершён. Выход.\n";
        std::exit(0);
    }
    return line;
}

int readInt(const std::string& prompt, int minValue, int maxValue) {
    while (true) {
        if (int value{}; readIntValue(std::cin, std::cout, prompt, minValue, maxValue, value)) return value;
        if (!std::cin) { std::cout << "\nВвод завершён. Выход.\n"; std::exit(0); }
    }
}

// Ввод вещественного числа; пустая строка - значение по умолчанию
double readDouble(const std::string& name, double defaultValue, bool positive = false) {
    while (true) {
        std::ostringstream prompt;
        prompt << "  " << name << " [" << defaultValue << "]: ";
        if (double value{}; readDoubleValue(std::cin, std::cout, prompt.str(), defaultValue, positive, value)) return value;
        if (!std::cin) { std::cout << "\nВвод завершён. Выход.\n"; std::exit(0); }
    }
}

// Ввод параметров выбранной модели; создание объекта выполняет Application.h.
std::unique_ptr<Model> readModelParameters(int modelNumber) {
    std::cout << "\nПараметры модели (Enter - значение по умолчанию):\n";
    double a = 0.6;
    double b = 1.0;
    double c = 0.2;
    double dt = 0.1;
    if (modelNumber == 1) {
        a = readDouble("a", 0.6);
        b = readDouble("b", 1.0);
    } else if (modelNumber == 2) {
        a = readDouble("a", 2.5);
        b = readDouble("b", 0.3);
        c = readDouble("c", 0.2);
    } else if (modelNumber == 3) {
        b = readDouble("b", 0.5);
        dt = readDouble("dt", 0.1, true);
    }
    return createModel(modelNumber, a, b, c, dt, std::cout);
}

int main() {
#ifdef _WIN32
    // Русский текст в консоли Windows
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::cout <<"Моделирование объектов управления\n";

    while (true) {
        std::cout << "\nВыберите модель:\n"
                  << "  1 - линейная модель 1.4:          y(t+1) = a*y(t) + b*(u(t) - u(t-1))\n"
                  << "  2 - нелинейная модель 2.8:        y(t+1) = a*y(t)*(1 - y(t)) + b*u(t) + c*sin(y(t-1)*u(t))\n"
                  << "  3 - дифференциальная модель 3.2:  dy/dt = b*u \n"
                  << "  0 - выход\n";
        int modelNumber = readInt("Ваш выбор: ", 0, 3);
        if (modelNumber == 0) {
            break;
        }

        std::unique_ptr<Model> model = readModelParameters(modelNumber);
        if (!model) continue;

        std::cout << "\nВыберите входное воздействие:\n"
                  << "  1 - ступенчатое\n"
                  << "  2 - импульсное\n"
                  << "  3 - гармоническое\n";
        int signalType = readInt("Ваш выбор: ", 1, 3);

        int n = readInt("\nКоличество шагов n (1-10000): ", 1, 10000);

        std::string fileName = makeResultsFileName(modelNumber, signalType);

        if (!simulate(*model, [signalType](int k) { return inputSignal(signalType, k); }, n, fileName)) {
            continue;
        }
        std::cout << "\nРезультаты сохранены в файл " << fileName << std::endl;

        // Вывод таблицы и графика выполняет Python-скрипт
        if (std::string command = "py -3 \"" + std::string(PLOT_SCRIPT) + "\" " + fileName; std::system(command.c_str()) != 0) {
            std::cout << "Не удалось запустить plot.py. Проверьте, что установлены Python и matplotlib.\n";
        }
    }

    std::cout << "\nПрограмма завершена.\n";
    return 0;
}
