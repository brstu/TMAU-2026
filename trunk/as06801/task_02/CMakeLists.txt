set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
cmake_minimum_required(VERSION 3.14)
project(lab2_models LANGUAGES CXX)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)  # время файлов при распаковке архива = время распаковки
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_COVERAGE "Инструментировать тесты для измерения покрытия (gcc/clang)" OFF)

# Программа и заголовочная библиотека моделей (цели models_task_02, sim_task_02).
add_subdirectory(src)

# Модульные тесты (Google Test / Google Mock).
enable_testing()
add_subdirectory(test)
