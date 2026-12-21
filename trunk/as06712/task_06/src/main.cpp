#include <iostream>

int main() {
    int sum = 0;
    for (int i = 1; i <= 10; ++i) {
        sum += i;
    }
    std::cout << "Sum from 1 to 10 = " << sum << '\n';
    return 0;
}
