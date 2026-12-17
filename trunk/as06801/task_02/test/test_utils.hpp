#pragma once
// Вспомогательные средства тестов: заглушка модели (Google Mock) и перехват std::cout.
#include <gmock/gmock.h>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "model.hpp"

// Подменяет модель: тест сам задаёт реакцию nextStep() и isStable(), а затем проверяет,
// как симулятор и модуль предупреждений обращаются к модели.
class MockModel : public Model {
public:
    MockModel() : Model("mock", "Заглушка модели") {}
    MOCK_METHOD(double, nextStep, (const Ctx&), (const, override));
    MOCK_METHOD(bool, isStable, (std::string&), (const, override));
};

// Перехватывает вывод в std::cout на время жизни объекта.
class CoutCapture {
public:
    CoutCapture() : old_(std::cout.rdbuf(buffer_.rdbuf())) {}
    ~CoutCapture() { std::cout.rdbuf(old_); }
    CoutCapture(const CoutCapture&) = delete;
    CoutCapture& operator=(const CoutCapture&) = delete;

    std::string str() const { return buffer_.str(); }

private:
    std::ostringstream buffer_;
    std::streambuf* old_;
};

// Контекст одного шага: история y и u, текущий момент t.
struct StepData {
    std::vector<double> y;
    std::vector<double> u;
    int t;
    Ctx ctx() const { return Ctx{y, u, t}; }
};
