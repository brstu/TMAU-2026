#include <iostream>
#include <string>
#include <limits>
#include <memory>
#include "InputSignal.h"
#include "Model_1_2.h"
#include "Model_2_4.h"
#include "Model_3_6.h"
#include "Simulator.h"
#include "StabilityAnalyzer.h"
#include <windows.h>

using namespace std;

// Очистка потока ввода при ошибке
void clearInputStream(const string& errorMsg)
{
    cout << errorMsg << "\n";
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Чтение целого числа с проверкой диапазона
int readInt(const string& prompt, int minValue, int maxValue)
{
    int value;
    while (true)
    {
        cout << prompt;
        if (cin >> value && value >= minValue && value <= maxValue)
        {
            return value;
        }
        clearInputStream("[Ошибка] Недопустимый ввод. Введите целое число в диапазоне ["
                         + to_string(minValue) + "; " + to_string(maxValue) + "]");
    }
}

// Чтение числа с плавающей точкой
double readDouble(const string& prompt)
{
    double value;
    while (true)
    {
        cout << prompt;
        if (cin >> value)
        {
            return value;
        }
        clearInputStream("[Ошибка] Недопустимый ввод. Введите корректное число");
    }
}

int main()
{
    SetConsoleOutputCP(CP_UTF8);
    
    cout << "--- Интерактивная настройка модели (вариант 2) ---\n";

    // Ввод количества шагов
    int steps = readInt("Введите количество шагов (n) [1-100]: ", 1, 100);

    cout << "\nВыберите модель для расчета:\n";
    cout << "1. Модель 1.2 (задержка)\n";
    cout << "2. Модель 2.4 (логарифмическая)\n";
    cout << "3. Модель 3.6 (кубическая)\n";
    int choice = readInt("Введите выбор (1-3): ", 1, 3);

    // Ввод коэффициентов
    double a = readDouble("Введите коэффициент a: ");
    double b = readDouble("Введите коэффициент b: ");

    int k_delay = 0;
    if (choice == 1)
    {
        k_delay = readInt("Введите задержку k [0-10]: ", 0, 10);
    }

    // Создание модели
    unique_ptr<Model> model;
    switch (choice)
    {
        case 1:
            model = make_unique<Model_1_2>(a, b, k_delay);
            break;
        case 2:
            model = make_unique<Model_2_4>(a, b);
            break;
        case 3:
            model = make_unique<Model_3_6>(a, b, 0.1);
            break;
        default:
            return 1;
    }

    cout << "\n" << StabilityAnalyzer::formatReport(*model);
    
    if (StabilityAnalyzer::writeWarning(*model, cout))
    {
        cout << "\nПродолжить симуляцию неустойчивого процесса? (1 - да, 0 - нет): ";
        int answer = readInt("", 0, 1);
        if (answer == 0)
        {
            cout << "Симуляция прервана пользователем.\n";
            return 0;
        }
    }

    cout << "\nВыберите тип входного сигнала:\n";
    cout << "1. Ступенчатый\n";
    cout << "2. Импульсный\n";
    cout << "3. Гармонический\n";
    int sigChoice = readInt("Введите выбор (1-3): ", 1, 3);

    InputSignal::Type sigType = InputSignal::Type::STEP;
    if (sigChoice == 2)
    {
        sigType = InputSignal::Type::IMPULSE;
    }
    else if (sigChoice == 3)
    {
        sigType = InputSignal::Type::HARMONIC;
    }
    InputSignal signal(sigType);

    Simulator simulator(steps);
    SimulationResult result = simulator.run(*model, signal);

    simulator.printTable(result);

    string filename = "doc/" + model->getName() + "_" + signal.toString() + ".csv";
    simulator.exportCSV(result, filename);

    cout << "\n[Инфо] Результаты сохранены в " << filename << "\n";

    return 0;
}