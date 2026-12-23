#ifndef APPLICATION_H
#define APPLICATION_H

#include "CsvWriter.h"
#include "InputDriveModel.h"
#include "DiscreteIntegrator.h"
#include "LogisticModel.h"
#include "StabilityAnalyzer.h"
#include <functional>
#include <iomanip>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

using PlotLauncher = std::function<int(const std::string&)>;

/** @brief Выбирает одну из трёх неизменённых моделей варианта 14. */
inline std::unique_ptr<Model> makeModel(int choice) {
    switch (choice) {
        case 1: return std::make_unique<DiscreteIntegrator>();
        case 2: return std::make_unique<LogisticModel>();
        case 3: return std::make_unique<InputDriveModel>();
        default: throw std::invalid_argument("Invalid model");
    }
}

/** @brief Начальные настройки регулятора, подобранные для демонстрации трёх объектов. */
inline PIDParameters defaultPID(std::string_view modelCode) {
    if (modelCode == "1.4") return {0.1, 0.4, 0.02, -10., 10.};
    if (modelCode == "2.8") return {1.0, 0.5, 0.15, -10., 10.};
    if (modelCode == "3.2") return {2.0, 0.005, 0.1, -10., 10.};
    throw std::invalid_argument("Unknown model code");
}

/** @brief Преобразует статус расчёта в текст для консоли. */
inline const char* stopMessage(StopReason reason) {
    switch (reason) {
        case StopReason::FixedSteps: return "Выполнено заданное число шагов.";
        case StopReason::ToleranceReached: return "Ошибка удерживается в заданном допуске.";
        case StopReason::StepLimit: return "Достигнут лимит шагов; допуск не подтверждён.";
        case StopReason::Diverged: return "Расчёт остановлен: численная расходимость.";
    }
    return "Неизвестный статус";
}

/** @brief Считывает коэффициенты ПИД и проверяет пределы актуатора. */
inline PIDParameters readPIDParameters(const Model& model, std::istream& in,
                                      std::ostream& out) {
    PIDParameters p = defaultPID(model.code());
    p.kp = readCoef("Kp", p.kp, 0., 1000., in, out);
    p.ki = readCoef("Ki", p.ki, 0., 1000., in, out);
    p.kd = readCoef("Kd", p.kd, 0., 1000., in, out);
    do {
        p.uMin = readCoef("uMin", -10., -1000., 1000., in, out);
        p.uMax = readCoef("uMax", 10., -1000., 1000., in, out);
        if (p.uMin >= p.uMax) out << "Ошибка: uMin должно быть меньше uMax.\n";
    } while (p.uMin >= p.uMax);
    return p;
}

/** @brief Считывает настройки выбранного режима симуляции. */
inline void readSimulationMode(const Model& model, SimulationConfig& cfg,
                               std::istream& in, std::ostream& out) {
    out << "Такт квантования dt = " << model.timeStep() << "\n"
        << "\n[1] Режим A — фиксированное число шагов\n"
        << "[2] Режим B — до достижения допуска\n";
    if (const int mode = readInt("Режим: ", 1, 2, in, out); mode == 1) {
        cfg.maxSteps = static_cast<std::size_t>(readInt("Число шагов n: ", 1, 100000, in, out));
    } else {
        cfg.mode = SimulationMode::UntilTolerance;
        cfg.tolerance = readCoef("Допуск epsilon", 0.02, 1e-9, 1000., in, out);
        cfg.maxSteps = static_cast<std::size_t>(readInt("Предельное число шагов: ", 1, 100000, in, out));
        out << "Критерий: 5 последовательных отсчётов в допуске.\n";
    }
}

/** @brief Сохраняет результат и при необходимости строит график. */
inline void saveSimulationResult(const std::string& file, const SimulationResult& result,
                                 std::istream& in, std::ostream& out,
                                 const PlotLauncher& plotLauncher) {
    if (!writeSimulationCsv(file, result)) {
        out << "Ошибка записи CSV.\n";
        return;
    }
    out << "Таблица результатов: " << file << "\n";
    if (plotLauncher && readInt("Построить график? 1 - да, 0 - нет: ", 0, 1, in, out)) {
        out << (plotLauncher(file) != 0
                ? "График не создан: проверьте Python и matplotlib.\n"
                : "График сохранён рядом с CSV (PNG).\n");
    }
}

/** @brief Интерактивное меню. Параметры можно задать или принять по Enter. */
inline int runApplication(std::istream& in, std::ostream& out,
                          const PlotLauncher& plotLauncher = {}) {
    out << "Лабораторная работа №3. ПИД-регулятор. Вариант 14 (АС-68)\n";
    try {
        int again;
        std::size_t run = 0;
        do {
            out << "\n[1] Линейная модель 1.4\n[2] Нелинейная модель 2.8\n"
                << "[3] Дифференциальная модель 3.2\n";
            auto model = makeModel(readInt("Модель: ", 1, 3, in, out));
            model->readParameters(in, out);
            if (const auto* linear = dynamic_cast<const DiscreteIntegrator*>(model.get())) {
                StabilityAnalyzer::checkAndWarn(linear->coefficientA(), out);
                out << "Модель 1.4 реагирует на изменение u; ненулевое постоянное задание "
                    << "при a ≠ 1 и ограниченном u не может длительно поддерживаться.\n";
            }
            out << "\nНастройка ПИД (Enter — значение по умолчанию):\n";
            SimulationConfig cfg;
            // Separate initial settings are provided for the three very different plants.
            const double defaultG = model->code() == "3.2" ? 3.0 : 0.5;
            cfg.setpoint = readCoef("Задание g", defaultG, -1000., 1000., in, out);
            const PIDParameters p = readPIDParameters(*model, in, out);
            readSimulationMode(*model, cfg, in, out);
            PIDController pid(p);
            const auto result = runSimulation(*model, pid, cfg);
            const auto& last = result.points.back();
            const std::string file = "result_" + model->code() + "_" + std::to_string(++run) + ".csv";
            out << "\n" << stopMessage(result.reason)
                << "\nШагов: " << last.k << " | y = " << last.y << " | e = " << last.e << "\n";
            saveSimulationResult(file, result, in, out, plotLauncher);
            again = readInt("Повторить? 1 - да, 0 - нет: ", 0, 1, in, out);
        } while (again);
    } catch (const InputEnded&) {
        out << "\nВвод завершён.\n";
    } catch (const std::invalid_argument& e) {
        out << "\nОшибка: " << e.what() << '\n';
        return 1;
    } catch (const std::overflow_error& e) {
        out << "\nОшибка: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
#endif
