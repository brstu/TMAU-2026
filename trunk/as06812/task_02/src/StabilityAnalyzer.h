#pragma once

#include <iosfwd>
#include <string>

class Model;

enum class Stability
{
    Stable,
    Marginal,
    Unstable
};

struct StabilityResult
{
    double root;
    Stability classification;

    bool isAsymptoticallyStable() const;
};

class StabilityAnalyzer
{
public:
    static StabilityResult analyzeLinear12(double a);
    static StabilityResult analyzeFirstOrder(double a);
    static StabilityResult analyze(const Model& model);

    static const char* statusName(Stability s);
    static std::string formatReport(const Model& model);
    static bool writeWarning(const Model& model, std::ostream& os);
};