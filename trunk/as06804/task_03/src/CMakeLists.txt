add_library(task03_core STATIC
    LinearModel.cpp
    NonLinearModel.cpp
    DiffEqModel.cpp
    PID.cpp
    Simulation.cpp
)

# The interface lives in a header-only base class; keep the translation unit
# so that coverage reports include it as well.
add_library(task03_core_headers INTERFACE)
target_include_directories(task03_core_headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}")

target_include_directories(task03_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(task03_core PUBLIC task03_core_headers)

add_executable(task_03 main.cpp)
target_link_libraries(task_03 PRIVATE task03_core)
set_target_properties(task_03 PROPERTIES OUTPUT_NAME task_03)

foreach(target task03_core task_03)
    if(MSVC)
        target_compile_options(${target} PRIVATE /utf-8 /W4)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endforeach()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang" AND TASK03_ENABLE_COVERAGE)
    target_compile_options(task03_core PUBLIC -O0 -g --coverage)
    target_link_options(task03_core PUBLIC --coverage)
endif()
