add_library(as06808_task02_core STATIC
    CsvWriter.cpp
    CubicDiffModel.cpp
    LinearModel18.cpp
    SaturationModel.cpp
    SignalGenerator.cpp
    Simulator.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(as06808_task02_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(as06808_task02_core PUBLIC cxx_std_17)

add_executable(as06808_task02_app main.cpp)
target_link_libraries(as06808_task02_app PRIVATE as06808_task02_core)
