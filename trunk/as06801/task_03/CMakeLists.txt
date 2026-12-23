cmake_minimum_required(VERSION 3.14)
project(lab3_pid_control LANGUAGES CXX)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_COVERAGE "Инструментировать тесты для измерения покрытия (gcc/clang)" OFF)

# Программа и библиотека моделей/регулятора.
add_subdirectory(src)

# Модульные тесты Google Test.
include(CTest)
if(BUILD_TESTING)
  add_subdirectory(test)
endif()
