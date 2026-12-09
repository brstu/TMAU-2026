/**
 * @file PlantModels.cpp
 * @brief Реализация объектов управления варианта 2 и фабрики их создания.
 */

#include "PlantModels.h"
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

Model12Plant::Model12Plant(double aVal, double bVal, int kVal)
    : a(aVal), b(bVal), k(kVal)
{
}

double Model12Plant::processStep(double u)
{
    uHistory.push(u);

    double uDelayed = 0.0;
    if (uHistory.size() > static_cast<size_t>(k))
    {
        uDelayed = uHistory.front();
        uHistory.pop();
    }

    y = a * y + b * uDelayed;
    return y;
}

void Model12Plant::resetState()
{
    y = 0.0;
    uHistory = queue<double>();
}

string Model12Plant::getName() const
{
    return "Model_1_2";
}

string Model12Plant::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "y(t+1) = " << a << "*y(t) + " << b << "*u(t-" << k << ")";
    return out.str();
}

Model24Plant::Model24Plant(double aVal, double bVal)
    : a(aVal), b(bVal)
{
}

double Model24Plant::processStep(double u)
{
    double yCurrent = y;
    y = a * yCurrent * cos(yCurrent) + b * log(1.0 + fabs(u));
    return y;
}

void Model24Plant::resetState()
{
    y = 0.0;
}

string Model24Plant::getName() const
{
    return "Model_2_4";
}

string Model24Plant::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "y(t+1) = " << a << "*y(t)*cos(y(t)) + "
        << b << "*ln(1 + |u(t)|)";
    return out.str();
}

Model36Plant::Model36Plant(double aVal, double bVal, double dtVal)
    : a(aVal), b(bVal), dt(dtVal)
{
}

double Model36Plant::processStep(double u)
{
    double yCurrent = y;
    double derivative = a * yCurrent * yCurrent * yCurrent + b * u;
    y = yCurrent + dt * derivative;
    return y;
}

void Model36Plant::resetState()
{
    y = 0.0;
}

string Model36Plant::getName() const
{
    return "Model_3_6";
}

string Model36Plant::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "dy/dt = " << a << "*y^3 + " << b << "*u, dt = " << dt;
    return out.str();
}

unique_ptr<IPlant> PlantFactory::create(PlantKind kind, double a, double b, double extra)
{
    switch (kind)
    {
        case PlantKind::Model12:
            return make_unique<Model12Plant>(a, b, static_cast<int>(extra));
        case PlantKind::Model24:
            return make_unique<Model24Plant>(a, b);
        case PlantKind::Model36:
            return make_unique<Model36Plant>(a, b, extra);
    }
    return nullptr;
}

double Model12Plant::getState() const
{
    return y;
}

double Model24Plant::getState() const
{
    return y;
}

double Model36Plant::getState() const
{
    return y;
}