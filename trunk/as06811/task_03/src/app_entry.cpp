/**
 * @file app_entry.cpp
 * @brief Точка входа консольного приложения ПР №3 (вариант 10).
 */

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

#include "TerminalMenu.hpp"

/**
 * @mainpage ПР №3 (Вариант 10) — ПИД-управление дискретными объектами
 *
 * Проект реализует замкнутую систему автоматического управления на C++17 для объектов
 * варианта 10 (Мищенко А. Ф., группа АС-68, руководитель Дворанинович Д. А.):
 * - **Модель 3.4**: @f$y(\tau+1) = y(\tau) + \Delta t(-a\,y^2(\tau) + b\,u(\tau))@f$ (`QuadraticEulerPlant34`)
 * - **Модель 1.10**: @f$y(\tau+1) = a_1 y(\tau) + b_1 u(\tau) + b_2 u(\tau-2)@f$ (`DiscretePlant110`)
 * - **Модель 2.2**: @f$y(\tau+1) = a\,y(\tau) + b\,\operatorname{sat}(u(\tau), [u_{\min}, u_{\max}])@f$ (`ClampPlant22`)
 *
 * Режимы запуска исполняемого файла `pid_v10_app`:
 * - Интерактивный режим (без аргументов)
 * - Пакетный режим: `pid_v10_app --batch`
 * - Сохранение отсчётов: `pid_v10_app --batch --export-csv path`
 */

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    std::vector<std::string> rawArgs;
    for (int i = 1; i < argc; ++i) {
        rawArgs.emplace_back(argv[i]);
    }

    try {
        const tmau::as06811::CliOptions opts = tmau::as06811::TerminalMenu::parseArgs(rawArgs);
        return tmau::as06811::TerminalMenu::runSession(std::cin, std::cout, std::cerr, opts);
    } catch (const std::invalid_argument& ex) {
        std::cerr << "[ОШИБКА АРГУМЕНТОВ] " << ex.what() << '\n';
        return 1;
    }
}
