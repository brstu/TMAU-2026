#include "Model_1_2.h"
#include <iomanip>
#include <sstream>

using namespace std;

Model_1_2::Model_1_2(double a_val, double b_val, int k_val)
    : a(a_val), b(b_val), k(k_val), y(0.0)
{
}

double Model_1_2::processStep(double u)
{
    u_history.push(u);

    double u_delayed = 0.0;
    if (u_history.size() > static_cast<size_t>(k))
    {
        u_delayed = u_history.front();
        u_history.pop();
    }

    y = a * y + b * u_delayed;
    return y;
}

void Model_1_2::resetState()
{
    y = 0.0;
    u_history = queue<double>();
}

string Model_1_2::getName() const
{
    return "Model_1_2";
}

string Model_1_2::getEquation() const
{
    ostringstream out;
    out << fixed << setprecision(4)
        << "y(t+1) = " << a << "*y(t) + " << b << "*u(t-" << k << ")";
    return out.str();
}

vector<double> Model_1_2::characteristicCoefficients() const
{
    vector<double> coeffs;
    coeffs.push_back(-a);
    coeffs.push_back(1.0);
    return coeffs;
}

void Model_1_2::setInitialState(const vector<double>& init)
{
    if (init.empty())
    {
        y = 0.0;
    }
    else
    {
        y = init.front();
    }
    u_history = queue<double>();
}

double Model_1_2::getState() const
{
    return y;
}

double Model_1_2::getA() const
{
    return a;
}

double Model_1_2::getB() const
{
    return b;
}

int Model_1_2::getK() const
{
    return k;
}