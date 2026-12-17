cmake_minimum_required(VERSION 3.16)
project(tmau_lr3_src LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Path from trunk/as06708/task_03/src to trunk/as06708/task_01/src.
set(MODELS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src")
if(NOT EXISTS "${MODELS_DIR}/model_realizations.cpp")
    message(FATAL_ERROR "Не найден исходный код моделей ЛР №1: ${MODELS_DIR}")
endif()

add_library(TmauPid STATIC
    pid_controller.cpp
    plant_factory.cpp
    simulation.cpp
    csv_writer.cpp
    "${MODELS_DIR}/model_realizations.cpp"
)
target_include_directories(TmauPid PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${MODELS_DIR}"
)

add_executable(tmau_lr3 main.cpp)
target_link_libraries(tmau_lr3 PRIVATE TmauPid)
target_compile_definitions(tmau_lr3 PRIVATE
    TMAU_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
)
set_target_properties(tmau_lr3 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(MSVC)
    target_compile_options(TmauPid PRIVATE /W4 /permissive-)
    target_compile_options(tmau_lr3 PRIVATE /W4 /permissive-)
else()
    target_compile_options(TmauPid PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(tmau_lr3 PRIVATE -Wall -Wextra -Wpedantic)
endif()
