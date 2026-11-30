#include "Model_3_6.h"
#include <iomanip>
#include <sstream>

using namespace std;

Model_3_6::Model_3_6(double a_val, double b_val, double dt_val)
    : a(a_val), b(b_val), dt(dt_val), y(0.0)
{
}

double Model_3_6::processStep(double u)
{
    double y_curr = y;
    double y3 = y_curr * y_curr * y_curr;
    double dydt = a * y3 + b * u;
    y = y_curr + dt * dydt;
    return y;
}

void Model_3_6::resetState()
{
    y = 0.0;
}

string Model_3_6::getName() const
{
    return "Model_3_6";
}

string Model_3_6::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "dy/dt = " << a << "*y^3 + " << b << "*u, dt = " << dt;
    return out.str();
}

vector<double> Model_3_6::characteristicCoefficients() const
{
    vector<double> coeffs;
    coeffs.push_back(-1.0);
    coeffs.push_back(1.0);
    return coeffs;
}

void Model_3_6::setInitialState(const vector<double>& init)
{
    if (init.empty())
    {
        y = 0.0;
    }
    else
    {
        y = init.front();
    }
}

double Model_3_6::getState() const
{
    return y;
}

double Model_3_6::getA() const
{
    return a;
}

double Model_3_6::getB() const
{
    return b;
}

double Model_3_6::getDt() const
{
    return dt;
}