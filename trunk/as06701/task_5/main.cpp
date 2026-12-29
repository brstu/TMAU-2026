#include <iostream>

int main() {
    std::cout << "Практическая работа №5\n";
    std::cout << "Эволюционная стратегия обучения:\n";
    std::cout << "- Популяция: 40 кандидатов\n";
    std::cout << "- Элита: 8 лучших\n";
    std::cout << "- Поколений: 100\n";
    std::cout << "- Шагов симуляции: 30\n";
    std::cout << "- Награда: exp(-0.05 * (T - 22)^2)\n";
    std::cout << "Веса сохраняются в weights.bin и weights.hpp\n";
    return 0;
}
