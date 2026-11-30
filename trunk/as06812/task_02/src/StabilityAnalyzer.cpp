#include "StabilityAnalyzer.h"
#include "Model.h"
#include <cmath>
#include <complex>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <vector>

using namespace std;

namespace
{
    constexpr double kEps = 1e-9;

    // Форматирование комплексного числа для вывода
    string formatComplex(const complex<double>& z)
    {
        ostringstream out;
        out << fixed << setprecision(4) << z.real();
        if (abs(z.imag()) > 1e-12)
        {
            if (z.imag() >= 0.0)
            {
                out << " + " << abs(z.imag()) << "j";
            }
            else
            {
                out << " - " << abs(z.imag()) << "j";
            }
        }
        return out.str();
    }
}

bool StabilityResult::isAsymptoticallyStable() const
{
    return classification == Stability::Stable;
}

const char* StabilityAnalyzer::statusName(Stability s)
{
    switch (s)
    {
        case Stability::Stable:   return "Stable";
        case Stability::Marginal: return "Marginal";
        case Stability::Unstable: return "Unstable";
    }
    return "Unknown";
}

// Анализ устойчивости модели первого порядка
StabilityResult StabilityAnalyzer::analyzeLinear12(double a)
{
    StabilityResult result;
    result.root = a;

    double modulus = abs(a);
    if (modulus < 1.0 - kEps)
    {
        result.classification = Stability::Stable;
    }
    else if (modulus <= 1.0 + kEps)
    {
        result.classification = Stability::Marginal;
    }
    else
    {
        result.classification = Stability::Unstable;
    }

    return result;
}

// Анализ по первому порядку (универсальный)
StabilityResult StabilityAnalyzer::analyzeFirstOrder(double a)
{
    return analyzeLinear12(a);
}

// Анализ конкретной модели через коэффициенты
StabilityResult StabilityAnalyzer::analyze(const Model& model)
{
    vector<double> coeffs = model.characteristicCoefficients();

    if (coeffs.size() != 2 || abs(coeffs[1]) < kEps)
    {
        StabilityResult result;
        result.root = 0.0;
        result.classification = Stability::Unstable;
        return result;
    }

    double root = -coeffs[0] / coeffs[1];
    return analyzeFirstOrder(root);
}

string StabilityAnalyzer::formatReport(const Model& model)
{
    StabilityResult result = analyze(model);

    ostringstream out;
    out << "--- Анализ устойчивости ---\n";
    out << "Модель:     " << model.getName() << "\n";
    out << "Уравнение:  " << model.getEquation() << "\n";
    out << "Полюс:      z = " << formatComplex({result.root, 0.0})
        << ", |z| = " << fixed << setprecision(6) << abs(result.root) << "\n";
    out << "Статус:     " << statusName(result.classification) << "\n";
    if (result.isAsymptoticallyStable())
    {
        out << "Вывод:      все полюса внутри единичного круга, процесс сходится\n";
    }
    else
    {
        out << "Вывод:      есть полюса на границе или вне единичного круга, процесс может расходиться\n";
    }
    return out.str();
}

bool StabilityAnalyzer::writeWarning(const Model& model, ostream& os)
{
    StabilityResult result = analyze(model);
    if (result.classification == Stability::Stable)
    {
        return false;
    }

    os << "Предупреждение: ";
    if (result.classification == Stability::Marginal)
    {
        os << "процесс находится на границе устойчивости (|z| = 1)!\n";
    }
    else
    {
        os << "обнаружен неустойчивый (расходящийся) процесс!\n";
    }
    os << "  полюс z = " << formatComplex({result.root, 0.0})
       << ", |z| = " << fixed << setprecision(6) << abs(result.root) << "\n";
    os << "  симуляция может привести к расходящимся значениям.\n";
    os.flush();
    return true;
}