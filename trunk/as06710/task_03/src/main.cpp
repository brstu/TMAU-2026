/**
 * @file main.cpp
 * @brief Консольный интерфейс ЛР №3: САУ с ПИД-регулятором для моделей ЛР №1.
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

#ifdef _WIN32
#include <windows.h>
#endif

#include "PID.h"
#include "Simulation.h"

namespace
{
    int readInt(const std::string& prompt, int minValue)
    {
        int value;
        while (true)
        {
            std::cout << prompt;
            if (std::cin >> value && value >= minValue)
                return value;
            std::cout << "Ошибка ввода. Повторите.\n";
            std::cin.clear();
            std::cin.ignore(10000, '\n');
        }
    }

    double readDouble(const std::string& prompt)
    {
        double value;
        while (true)
        {
            std::cout << prompt;
            if (std::cin >> value && std::isfinite(value))
                return value;
            std::cout << "Ошибка ввода. Повторите.\n";
            std::cin.clear();
            std::cin.ignore(10000, '\n');
        }
    }

    PlantType readPlant(PlantParams& params)
    {
        int choice = 0;
        while (choice < 1 || choice > 3)
            choice = readInt(
                "\nОбъект управления:\n"
                "1 - Model 1.1 (линейная)\n"
                "2 - Model 2.3 (зона нечувствительности)\n"
                "3 - Model 3.5 (дифференциальная, метод Эйлера)\n"
                "Ваш выбор: ", 1);

        const auto type = static_cast<PlantType>(choice);
        if (type != PlantType::Diff_3_5)
            params.a = readDouble("a = ");
        params.b = readDouble("b = ");
        if (type == PlantType::Deadzone_2_3)
            params.delta = readDouble("delta = ");
        return type;
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif

    std::cout << "============================================\n";
    std::cout << " TMAU-2026 | Лабораторная работа №3\n";
    std::cout << " САУ с ПИД-регулятором | Вариант 1\n";
    std::cout << "============================================\n";

    PlantParams params;
    const PlantType type = readPlant(params);
    const auto plant = makePlant(type, params);

    std::cout << "\nНастройка ПИД-регулятора:\n";
    const double Kp = readDouble("Kp = ");
    const double Ki = readDouble("Ki = ");
    const double Kd = readDouble("Kd = ");

    double dt = 1.0;
    if (type == PlantType::Diff_3_5)
        dt = readDouble("dt (шаг квантования) = ");
    while (dt <= 0.0)
        dt = readDouble("dt должен быть > 0, повторите: ");

    std::cout << "\nОграничения исполнительного устройства";
    std::cout << (type == PlantType::Diff_3_5 ? " (для 3.5 рекомендуется +-1.5):\n" : " (например, -100 100):\n");
    double uMin = readDouble("uMin = ");
    double uMax = readDouble("uMax = ");
    if (uMin > uMax)
        std::swap(uMin, uMax);

    PID pid(Kp, Ki, Kd, dt, uMin, uMax);
    std::cout << "Kp = " << pid.getKp()
              << ", Ki = " << pid.getKi()
              << ", Kd = " << pid.getKd()
              << ", dt = " << pid.getDt() << '\n';

    const double w  = readDouble("\nЗадание w = ");
    const double y0 = readDouble("Начальное значение y0 = ");

    int mode = 0;
    while (mode < 1 || mode > 2)
        mode = readInt(
            "\nРежим симуляции:\n"
            "1 - Режим А: фиксированное число шагов n\n"
            "2 - Режим Б: до установления |e| < eps\n"
            "Ваш выбор (1/2): ", 1);

    Simulation sim(*plant, pid, w, y0, dt);
    SimResult result;

    if (mode == 2)
    {
        double eps = readDouble("eps = ");
        while (eps <= 0.0)
            eps = readDouble("eps должен быть > 0, повторите: ");
        const int maxSteps = readInt("Максимум шагов (защита от зацикливания) = ", 1);
        result = sim.runUntilSteady(eps, maxSteps);
    }
    else
    {
        const int n = readInt("Число тактов n = ", 1);
        result = sim.runFixedSteps(n);
    }

    std::cout << "\nОбъект: " << plant->getName() << "\n\n";
    printTable(result.rows, std::cout);

    if (mode == 2)
    {
        const Record& last = result.rows.back();
        if (result.steady)
            std::cout << "\nУстановившийся режим достигнут на шаге k = " << last.k
                      << " (t = " << last.t << "), e = " << last.e << '\n';
        else
            std::cout << "\nЗа " << last.k << " шагов установившийся режим не достигнут, e = "
                      << last.e << '\n';
    }

    if (saveCsv(result.rows, "results.csv"))
        std::cout << "\nРезультаты сохранены в results.csv\n";
    else
        std::cerr << "\nНе удалось записать results.csv\n";

    std::ostringstream title;
    title << plant->getName() << " | Kp=" << Kp << " Ki=" << Ki << " Kd=" << Kd << " w=" << w;
    const std::string cmd = "python plot.py results.csv result.png \"" + title.str() + "\"";
    
    if (const int plotRc = std::system(cmd.c_str()); plotRc != 0)
        std::cerr << "\nНе удалось построить график (python plot.py).\n";

#ifdef _WIN32
    std::system("pause");
#endif
    return 0;
}