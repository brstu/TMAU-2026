add_library(task02_core STATIC
    ConsoleUI.cpp
    impact.cpp
    LinearModel.cpp
    PureLinearDecayModel.cpp
    simulation.cpp
    SquareRootModel.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(task02_core
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)

add_executable(task02_app main.cpp)

target_link_libraries(task02_app PRIVATE task02_core)
