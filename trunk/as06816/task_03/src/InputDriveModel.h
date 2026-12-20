#ifndef INPUT_DRIVE_MODEL_H
#define INPUT_DRIVE_MODEL_H

#include "Model.h"
#include "Input.h"

/** @brief Модель 3.2: dy/dt=b*u; явный метод Эйлера. */
class InputDriveModel : public Model {
    double b = 0.5;
    double dt = 0.1;
public:
    InputDriveModel() = default;
    InputDriveModel(double bCoef, double timeStep) : b(bCoef), dt(timeStep) {}
    /** @brief Интегрирует вход за один интервал dt. */
    double step(double u) override {
        double next = output() + dt * b * u;
        setOutput(next);
        return next;
    }
    void reset() override { setOutput(0.0); }
    void readParameters(std::istream& in, std::ostream& out) override {
        out << "Параметры модели 3.2 (Enter — по умолчанию):\n";
        b = readCoef("b",b,in,out);
        dt = readCoef("dt",dt,0.0001,100.0,in,out);
    }
    double timeStep() const override { return dt; }
    std::unique_ptr<Model> clone() const override { return std::make_unique<InputDriveModel>(*this); }
    std::string name() const override { return "Дифференциальная модель 3.2"; }
    std::string code() const override { return "3.2"; }
};
#endif
