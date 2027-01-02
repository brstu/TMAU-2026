#ifndef MODEL_H
#define MODEL_H

#include <iosfwd>
#include <string>

class Model {
private:
    double y_ = 0.0;

protected:
    void setOutput(double value) { y_ = value; }

public:
    virtual ~Model() = default;
    virtual void readParameters() = 0;
    virtual void readParameters(std::istream&, std::ostream&) { readParameters(); }
    virtual double nextStep(double u, double dt) = 0;
    virtual void reset() { setOutput(0.0); }
    virtual double timeStep() const { return 1.0; }
    virtual std::string name() const = 0;
    virtual std::string code() const = 0;
    double getOutput() const { return y_; }
};

#endif
