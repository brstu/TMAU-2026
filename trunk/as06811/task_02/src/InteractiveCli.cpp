#include "InteractiveCli.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <stdexcept>
#include <string_view>

#include "DiffEquations.h"
#include "LinearModels.h"
#include "NonLinearModels.h"
#include "StabilityAnalyzer.h"

namespace {

constexpr int kMaxSteps = 100000;

std::string stripControlChars(std::string_view text) {
    std::string clean;
    clean.reserve(text.size());
    for (const unsigned char ch : text) {
        if (ch >= 0x20U && ch != 0x7FU) {
            clean.push_back(static_cast<char>(ch));
        }
    }
    return clean;
}

const char* resolveModelDisplayTitle(std::string_view rawTitle) {
    if (rawTitle == "Модель 1.10") {
        return "Модель 1.10";
    }
    if (rawTitle == "Модель 2.2") {
        return "Модель 2.2";
    }
    if (rawTitle == "Модель 3.4") {
        return "Модель 3.4";
    }
    if (rawTitle == "Модель 1.1") {
        return "Модель 1.1";
    }
    if (rawTitle == "Модель 2.3") {
        return "Модель 2.3";
    }
    return "Модель объекта";
}

const char* resolveModelCsvName(std::string_view rawCsv) {
    if (rawCsv == "Model 1.10") {
        return "Model 1.10";
    }
    if (rawCsv == "Model 2.2") {
        return "Model 2.2";
    }
    if (rawCsv == "Model 3.4") {
        return "Model 3.4";
    }
    if (rawCsv == "Model 1.1") {
        return "Model 1.1";
    }
    if (rawCsv == "Model 2.3") {
        return "Model 2.3";
    }
    return "CustomModel";
}

const char* describeStabilityState(StabilityState state) {
    switch (state) {
        case StabilityState::Stable:
            return "Система устойчива: все полюса внутри единичного круга (|z|max < 1).";
        case StabilityState::OnBoundary:
            return "Процесс находится на границе устойчивости (|z|max = 1).";
        case StabilityState::Unstable:
            return "Система неустойчива: полюс выходит за пределы единичного круга (|z|max > 1).";
        case StabilityState::NotApplicable:
        default:
            return "Z-анализ применим только к линейным дискретным моделям.";
    }
}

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
        if (const bool onlySpacesLeft =
                std::string_view(end).find_first_not_of(" \t\r") == std::string_view::npos;
            hasNumber && onlySpacesLeft && std::isfinite(parsed)) {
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
        if (const bool isWhole = std::abs(value - std::round(value)) < 1e-9;
            isWhole && value >= low && value <= high) {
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
            double a1 = 0.0;
            double b1 = 0.0;
            double b2 = 0.0;
            out_ << "\nНастройка модели 1.10\n";
            if (!readNumber("Введите коэффициент a1: ", a1) ||
                !readNumber("Введите коэффициент b1: ", b1) ||
                !readNumber("Введите коэффициент b2: ", b2)) {
                return nullptr;
            }
            return std::make_unique<Model1_10>(a1, b1, b2);
        }
        case 2: {
            double a = 0.0;
            double b = 0.0;
            double uMin = 0.0;
            double uMax = 0.0;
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
            double a = 0.0;
            double deltaT = 0.0;
            double y0 = 0.0;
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
            double a = 0.0;
            double b = 0.0;
            out_ << "\nНастройка модели 1.1\n";
            if (!readNumber("Введите коэффициент a: ", a) ||
                !readNumber("Введите коэффициент b: ", b)) {
                return nullptr;
            }
            return std::make_unique<Model1_1>(a, b);
        }
        case 5: {
            double a = 0.0;
            double b = 0.0;
            double delta = 0.0;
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

    if (const StabilityCheckResult stability = StabilityAnalyzer::evaluate(*model);
        stability.shouldWarn()) {
        out_ << "\n"
             << StabilityAnalyzer::buildWarning(stability, resolveModelDisplayTitle(model->title()));
        if (!askContinueUnstable()) {
            out_ << "Моделирование отменено пользователем.\n";
            return 0;
        }
    } else if (model->supportsStabilityCheck()) {
        out_ << "\nАнализ устойчивости: " << describeStabilityState(stability.state) << "\n";
    }

    WaveformKind kind = WaveformKind::Step;
    if (!promptWaveform(kind)) {
        return 1;
    }

    WaveformSource source(kind, 1.0);
    std::vector<StepRecord> records;
    try {
        records = SimulationRunner::run(*model, source, steps);
    } catch (const ProcessDivergenceError& ex) {
        out_ << "\nОшибка: " << stripControlChars(ex.what()) << "\n";
        return 1;
    } catch (const std::invalid_argument& ex) {
        out_ << "\nОшибка: " << stripControlChars(ex.what()) << "\n";
        return 1;
    }

    out_ << "\nМодель: " << resolveModelDisplayTitle(model->title()) << "\n\n";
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
            out_ << "Ошибка: не удалось создать " << stripControlChars(csvPath) << ".\n";
            return 1;
        }
        SimulationRunner::writeCsv(csv, records, resolveModelCsvName(model->csvName()), source.csvName());
        csv.close();
        if (!csv) {
            out_ << "Ошибка при записи в " << stripControlChars(csvPath) << ".\n";
            return 1;
        }
        out_ << "\nРезультаты сохранены в " << stripControlChars(csvPath) << "\n";
    }

    return 0;
}
