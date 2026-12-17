#include "Model.h"

bool Model::isStable() const {
    return true;
}

std::string Model::stabilityInfo() const {
    return "Для выбранной модели проверка устойчивости не предусмотрена.";
}
