#pragma once
// Вспомогательные средства тестов: заглушка модели (Google Mock) и сравнение результатов.
#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "Model.h"
#include "Simulation.h"

// Подменяет модель: тест сам задаёт реакцию методов и проверяет, как к ним обращается симулятор.
class MockModel : public Model {
public:
    MOCK_METHOD(double, nextStep, (double, double), (const, override));
    MOCK_METHOD(std::string, id, (), (const, override));
    MOCK_METHOD(std::string, title, (), (const, override));
    MOCK_METHOD(bool, isStable, (), (const, override));
    MOCK_METHOD(std::string, stabilityInfo, (), (const, override));
};

// Сравнивает выходы y_0 ... y_n с ожидаемыми значениями.
inline void expectOutputs(const std::vector<Sample>& samples, const std::vector<double>& expected,
                          double tolerance = 1e-9) {
    ASSERT_EQ(samples.size(), expected.size());
    for (std::size_t i = 0; i < expected.size(); ++i) {
        EXPECT_NEAR(samples[i].output, expected[i], tolerance) << "tau = " << i;
    }
}
