cmake_minimum_required(VERSION 3.14)
project(DiscreteSim CXX)

# CMake 4.x: разрешаем FetchContent-подпроектам с политикой < 3.5
# (googletest 1.15.2 объявляет cmake_minimum_required 3.13).
if(CMAKE_VERSION VERSION_GREATER_EQUAL "4.0")
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5 CACHE STRING "" FORCE)
endif()

# Единое место сборки бинарников независимо от глубины add_subdirectory().
# Без этого target'ы попали бы в build/src/, а скрипты ждут build/aaaaa.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

# ctest должен видеть тесты, зарегистрированные в поддиректории src/.
enable_testing()

# Вся реальная логика сборки живёт в src/CMakeLists.txt — там же, откуда
# её читает GitHub CI при `cmake -S src -B build`.
add_subdirectory(src)
