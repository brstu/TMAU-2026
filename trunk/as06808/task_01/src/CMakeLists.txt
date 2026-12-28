add_library(as06808_task01_core STATIC
    models.cpp
    output.cpp
    run.cpp
    signals.cpp
)

target_include_directories(as06808_task01_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06808_task01_core PUBLIC cxx_std_17)

add_executable(as06808_task01_app main.cpp)
target_link_libraries(as06808_task01_app PRIVATE as06808_task01_core)
