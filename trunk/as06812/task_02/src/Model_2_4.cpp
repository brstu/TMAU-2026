#include "Model_2_4.h"
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

Model_2_4::Model_2_4(double a_val, double b_val)
    : a(a_val), b(b_val), y(0.0)
{
}

double Model_2_4::processStep(double u)
{
    double y_curr = y;
    double cos_part = a * y_curr * cos(y_curr);
    double log_part = b * log(1.0 + fabs(u));
    y = cos_part + log_part;
    return y;
}

void Model_2_4::resetState()
{
    y = 0.0;
}

string Model_2_4::getName() const
{
    return "Model_2_4";
}

string Model_2_4::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "y(t+1) = " << a << "*y(t)*cos(y(t)) + "
        << b << "*ln(1 + |u(t)|)";
    return out.str();
}

vector<double> Model_2_4::characteristicCoefficients() const
{
    vector<double> coeffs;
    coeffs.push_back(-a);
    coeffs.push_back(1.0);
    return coeffs;
}

void Model_2_4::setInitialState(const vector<double>& init)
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

double Model_2_4::getState() const
{
    return y;
}

double Model_2_4::getA() const
{
    return a;
}

double Model_2_4::getB() const
{
    return b;
}