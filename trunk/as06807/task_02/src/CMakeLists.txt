add_library(as06807_task02_core STATIC
    ConsoleUI.cpp
    impact.cpp
    LinearModel.cpp
    PureLinearDecayModel.cpp
    simulation.cpp
    SquareRootModel.cpp
    StabilityAnalyzer.cpp
)

target_include_directories(as06807_task02_core
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../include"
)

add_executable(as06807_task02_app main.cpp)

target_link_libraries(as06807_task02_app PRIVATE as06807_task02_core)
