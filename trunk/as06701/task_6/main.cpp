#include "weights.hpp"
#include <array>
#include <iostream>


int main() {
    std::cout << "Практическая работа №6\n";
    std::cout << "Сеть встроена через weights.hpp\n";

    constexpr float TEMP_ROOM0   = 20.0f;
    constexpr float TEMP_ROOM1   = 21.0f;
    constexpr float TEMP_ROOM2   = 22.0f;
    constexpr float TEMP_ROOM3   = 23.0f;
    constexpr float TEMP_OUTDOOR = 15.0f;

    std::array<float, nn::IN> temps = {
        TEMP_ROOM0, TEMP_ROOM1, TEMP_ROOM2, TEMP_ROOM3, TEMP_OUTDOOR
    };

    auto out = nn::predict(temps, nn::WEIGHTS_RAW);
    std::cout << "Пример мощностей: ";
    for (float p : out) std::cout << p << ' ';
    std::cout << '\n';
    return 0;
}
