/**
 * @file main.cpp
 * @brief Интерактивный ввод параметров и запуск прогона цикла регулирования.
 */

#include <filesystem>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

#include "LoopSimulator.h"
#include "PidRegulator.h"
#include "Plant.h"

using namespace std;

void clearInputStream(const string& errorMsg)
{
    cout << errorMsg << "\n";
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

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
        clearInputStream("[Ошибка] Недопустимый ввод! Введите целое число в диапазоне ["
                         + to_string(minValue) + "; " + to_string(maxValue) + "]");
    }
}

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
        clearInputStream("[Ошибка] Недопустимый ввод! Введите корректное число");
    }
}

double readPositiveDouble(const string& prompt)
{
    double value;
    while (true)
    {
        cout << prompt;
        if (cin >> value && value > 0.0)
        {
            return value;
        }
        clearInputStream("[Ошибка] Недопустимый ввод! Введите положительное число");
    }
}

int main()
{
    filesystem::create_directories("doc");

    cout << "--- Настройка цикла регулирования (вариант 2) ---\n";

    cout << "\nВыберите объект управления:\n";
    cout << "1. Модель 1.2 (линейная с задержкой)\n";
    cout << "2. Модель 2.4 (логарифмическая)\n";
    cout << "3. Модель 3.6 (кубическая)\n";
    int plantChoice = readInt("Введите выбор (1-3): ", 1, 3);

    double a = readDouble("Введите коэффициент a: ");
    double b = readDouble("Введите коэффициент b: ");

    PlantKind kind = PlantKind::Model12;
    double extra = 0.0;
    if (plantChoice == 1)
    {
        kind = PlantKind::Model12;
        extra = static_cast<double>(readInt("Введите задержку k [0-10]: ", 0, 10));
    }
    else if (plantChoice == 2)
    {
        kind = PlantKind::Model24;
    }
    else
    {
        kind = PlantKind::Model36;
        extra = readPositiveDouble("Введите шаг интегрирования dt: ");
    }

    unique_ptr<IPlant> plant = PlantFactory::create(kind, a, b, extra);

    cout << "\n--- Настройка ПИД-регулятора ---\n";
    PidGains gains;
    gains.kp = readDouble("Введите Kp: ");
    gains.ki = readDouble("Введите Ki: ");
    gains.kd = readDouble("Введите Kd: ");
    double sampleTime = readPositiveDouble("Введите шаг квантования T0: ");

    ControlLimits limits;
    while (true)
    {
        limits.min = readDouble("Введите u_min: ");
        limits.max = readDouble("Введите u_max: ");
        if (limits.min < limits.max)
        {
            break;
        }
        cout << "[Ошибка] u_min должен быть меньше u_max\n";
    }

    double setpoint = readDouble("Введите задание w: ");

    cout << "\nВыберите режим симуляции:\n";
    cout << "1. Режим А: фиксированное число шагов\n";
    cout << "2. Режим Б: до достижения порога ошибки\n";
    int modeChoice = readInt("Введите выбор (1-2): ", 1, 2);

    LoopConfig config;
    if (modeChoice == 1)
    {
        config.mode = SimulationMode::FixedSteps;
        config.steps = readInt("Введите число шагов n [1-10000]: ", 1, 10000);
    }
    else
    {
        config.mode = SimulationMode::UntilSettled;
        config.epsilon = readPositiveDouble("Введите порог epsilon: ");
        config.settleHold = readInt("Введите число шагов подтверждения [1-100]: ", 1, 100);
        config.maxSteps = readInt("Введите максимальное число шагов [1-100000]: ", 1, 100000);
    }

    PidRegulator regulator(gains, sampleTime, limits);
    LoopSimulator simulator;

    cout << "\n--- Сведения об объекте ---\n";
    cout << "Объект:    " << plant->getName() << "\n";
    cout << "Уравнение: " << plant->getEquation() << "\n";

    LoopResult result = simulator.run(*plant, regulator, setpoint, config);

    simulator.printTable(result);

    // Итог прогона в режиме Б
    if (config.mode == SimulationMode::UntilSettled)
    {
        if (result.settled)
        {
            cout << "\n[Инфо] Порог ошибки достигнут за " << result.stepsDone << " шагов\n";
        }
        else
        {
            cout << "\n[Инфо] Достигнут предел шагов, порог ошибки не достигнут\n";
        }
    }

    LoopResult openLoop = simulator.runOpenLoop(*plant, setpoint, result.stepsDone, sampleTime);
    simulator.exportCsv(openLoop, "doc/" + plant->getName() + "_openloop.csv");

    cout << "\nВведите метку имени файла (Enter для автоматического имени): ";
    string tag;
    getline(cin >> ws, tag);

    // Удаление возврата каретки и пробелов в конце метки
    while (!tag.empty() && (tag.back() == '\r' || tag.back() == ' ' || tag.back() == '\t'))
    {
        tag.pop_back();
    }

    // Сохранение результатов в csv с меткой
    string filename;
    if (tag.empty())
    {
        // Автоматическое имя файла
        ostringstream wTag;
        wTag << setpoint;
        filename = "doc/" + plant->getName() + "_pid_w" + wTag.str() + ".csv";
    }
    else
    {
        // Пользовательская метка
        filename = "doc/" + tag + ".csv";
    }
    
    if (simulator.exportCsv(result, filename))
    {
        cout << "[Инфо] Результаты сохранены в файл с меткой: " << tag << "\n";
    }
    else
    {
        cout << "[Ошибка] Не удалось сохранить " << filename << "\n";
    }

    return 0;
}