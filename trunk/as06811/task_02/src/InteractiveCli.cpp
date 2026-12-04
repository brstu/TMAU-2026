#include "InteractiveCli.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <stdexcept>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "StabilityAnalyzer.h"

namespace {
constexpr int kMaxSteps = 100000;
}  // namespace

InteractiveCli::InteractiveCli(std::istream& in, std::ostream& out)
    : in_(in), out_(out) {
}

bool InteractiveCli::readNumber(const std::string& prompt, double& value) {
    std::string line;
    while (out_ << prompt && std::getline(in_, line)) {
        char* end = nullptr;
        const double parsed = std::strtod(line.c_str(), &end);
        const bool hasNumber = end != line.c_str();
        const bool onlySpacesLeft =
            std::string(end).find_first_not_of(" \t\r") == std::string::npos;
        if (hasNumber && onlySpacesLeft && std::isfinite(parsed)) {
            value = parsed;
            return true;
        }
        out_ << "Ошибка: нужно ввести конечное число.\n";
    }
    return false;
}

bool InteractiveCli::readInt(const std::string& prompt, int low, int high, int& result) {
    double value = 0.0;
    while (readNumber(prompt, value)) {
        const bool isWhole = std::abs(value - std::round(value)) < 1e-9;
        if (isWhole && value >= low && value <= high) {
            result = static_cast<int>(std::lround(value));
            return true;
        }
        out_ << "Ошибка: нужно целое число от " << low << " до " << high << ".\n";
    }
    return false;
}

std::unique_ptr<ControlModel> InteractiveCli::promptModel() {
    out_ << "\nВыберите модель:\n"
         << "1 - Модель 1.10 (линейная, вариант 10)\n"
         << "2 - Модель 2.2 (нелинейная с насыщением, вариант 10)\n"
         << "3 - Модель 3.4 (дифференциальная, вариант 10)\n"
         << "4 - Модель 1.1 (линейная 1-го порядка)\n"
         << "5 - Модель 2.3 (зона нечувствительности)\n";

    int choice = 0;
    if (!readInt("Ваш выбор: ", 1, 5, choice)) {
        return nullptr;
    }

    switch (choice) {
        case 1: {
            double a1 = 0.0, b1 = 0.0, b2 = 0.0;
            out_ << "\nНастройка модели 1.10\n";
            if (!readNumber("Введите коэффициент a1: ", a1) ||
                !readNumber("Введите коэффициент b1: ", b1) ||
                !readNumber("Введите коэффициент b2: ", b2)) {
                return nullptr;
            }
            return std::make_unique<Model1_10>(a1, b1, b2);
        }
        case 2: {
            double a = 0.0, b = 0.0, uMin = 0.0, uMax = 0.0;
            out_ << "\nНастройка модели 2.2\n";
            if (!readNumber("Введите коэффициент a: ", a) ||
                !readNumber("Введите коэффициент b: ", b) ||
                !readNumber("Введите нижний предел насыщения Umin: ", uMin) ||
                !readNumber("Введите верхний предел насыщения Umax: ", uMax)) {
                return nullptr;
            }
            if (uMax < uMin) {
                out_ << "Ошибка: Umax не может быть меньше Umin.\n";
                return nullptr;
            }
            return std::make_unique<Model2_2>(a, b, uMin, uMax);
        }
        case 3: {
            double a = 0.0, deltaT = 0.0, y0 = 0.0;
            out_ << "\nНастройка модели 3.4\n";
            if (!readNumber("Введите коэффициент a: ", a) ||
                !readNumber("Введите шаг времени deltaT: ", deltaT) ||
                !readNumber("Введите начальное значение y0: ", y0)) {
                return nullptr;
            }
            if (deltaT <= 0.0) {
                out_ << "Ошибка: шаг времени должен быть больше нуля.\n";
                return nullptr;
            }
            return std::make_unique<Model3_4>(a, deltaT, y0);
        }
        case 4: {
            double a = 0.0, b = 0.0;
            out_ << "\nНастройка модели 1.1\n";
            if (!readNumber("Введите коэффициент a: ", a) ||
                !readNumber("Введите коэффициент b: ", b)) {
                return nullptr;
            }
            return std::make_unique<Model1_1>(a, b);
        }
        case 5: {
            double a = 0.0, b = 0.0, delta = 0.0;
            out_ << "\nНастройка модели 2.3\n";
            if (!readNumber("Введите коэффициент a: ", a) ||
                !readNumber("Введите коэффициент b: ", b) ||
                !readNumber("Введите порог зоны нечувствительности delta: ", delta)) {
                return nullptr;
            }
            if (delta < 0.0) {
                out_ << "Ошибка: delta не может быть отрицательной.\n";
                return nullptr;
            }
            return std::make_unique<Model2_3>(a, b, delta);
        }
        default:
            return nullptr;
    }
}

bool InteractiveCli::promptWaveform(WaveformKind& kind) {
    out_ << "\nВыберите входное воздействие:\n"
         << "1 - Ступенчатое\n"
         << "2 - Импульсное\n"
         << "3 - Гармоническое\n";

    int choice = 0;
    if (!readInt("Ваш выбор: ", 1, 3, choice)) {
        return false;
    }
    kind = static_cast<WaveformKind>(choice);
    return true;
}

bool InteractiveCli::askContinueUnstable() {
    out_ << "Продолжить моделирование? (y/n): ";
    std::string line;
    if (!std::getline(in_, line)) {
        return false;
    }
    const std::size_t first = line.find_first_not_of(" \t\r");
    if (first == std::string::npos) {
        return false;
    }
    const char ch = line[first];
    return ch == 'y' || ch == 'Y' || ch == '1';
}

int InteractiveCli::execute(const std::string& csvPath) {
    int steps = 0;
    if (!readInt("Введите количество шагов моделирования n: ", 1, kMaxSteps, steps)) {
        return 1;
    }

    auto model = promptModel();
    if (!model) {
        return 1;
    }

    const StabilityCheckResult stability = StabilityAnalyzer::evaluate(*model);
    if (stability.shouldWarn()) {
        out_ << "\n" << StabilityAnalyzer::buildWarning(stability, model->title());
        if (!askContinueUnstable()) {
            out_ << "Моделирование отменено пользователем.\n";
            return 0;
        }
    } else if (model->supportsStabilityCheck()) {
        out_ << "\nАнализ устойчивости: " << stability.explanation << "\n";
    }

    WaveformKind kind = WaveformKind::Step;
    if (!promptWaveform(kind)) {
        return 1;
    }

    WaveformSource source(kind, 1.0);
    std::vector<StepRecord> records;
    try {
        records = SimulationRunner::run(*model, source, steps);
    } catch (const std::exception& ex) {
        out_ << "\nОшибка: " << ex.what() << "\n";
        return 1;
    }

    out_ << "\nМодель: " << model->title() << "\n\n";
    out_ << std::setw(11) << "Шаг"
         << std::setw(16) << "u(tau)"
         << std::setw(16) << "y(tau+1)" << '\n'
         << std::string(40, '-') << '\n'
         << std::fixed << std::setprecision(4);

    for (const auto& rec : records) {
        out_ << std::setw(8) << rec.stepNumber
             << std::setw(16) << rec.input
             << std::setw(16) << rec.output << '\n';
    }

    if (!csvPath.empty()) {
        std::ofstream csv(csvPath, std::ios::out | std::ios::trunc);
        if (!csv) {
            out_ << "Ошибка: не удалось создать " << csvPath << ".\n";
            return 1;
        }
        SimulationRunner::writeCsv(csv, records, model->csvName(), source.csvName());
        csv.close();
        if (!csv) {
            out_ << "Ошибка при записи в " << csvPath << ".\n";
            return 1;
        }
        out_ << "\nРезультаты сохранены в " << csvPath << "\n";
    }

    return 0;
}
