cmake_minimum_required(VERSION 3.14)
project(lab2_models LANGUAGES CXX)

if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)  # время файлов при распаковке архива = время распаковки
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Исполняемые файлы всегда попадают в <build>/bin
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)

option(ENABLE_COVERAGE "Инструментировать тесты для измерения покрытия (gcc/clang)" OFF)

# Модели, симулятор и анализатор устойчивости — заголовочная библиотека.
add_library(models INTERFACE)
target_include_directories(models INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)

add_executable(sim src/main.cpp)
target_link_libraries(sim PRIVATE models)
if(MSVC)
  target_compile_options(sim PRIVATE /W3 /utf-8)
  target_compile_definitions(sim PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(sim PRIVATE -Wall -Wextra)
endif()

# plot.py кладём рядом с sim: программа ищет его в каталоге исполняемого файла.
add_custom_command(TARGET sim POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          ${CMAKE_CURRENT_SOURCE_DIR}/src/plot.py $<TARGET_FILE_DIR:sim>)

enable_testing()
add_subdirectory(test)
