cmake_minimum_required(VERSION 3.15)

# ---------------------------------------------------------------------------
# Google Test: локальная вендорённая копия или FetchContent.
# ---------------------------------------------------------------------------
set(TMAU_GTEST_CANDIDATES
    "${CMAKE_CURRENT_SOURCE_DIR}/../third_party/googletest"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../task_02/third_party/googletest"
)
if(DEFINED TMAU_GTEST_DIR)
    list(PREPEND TMAU_GTEST_CANDIDATES "${TMAU_GTEST_DIR}")
endif()

set(TMAU_GTEST_SOURCE "")
foreach(candidate IN LISTS TMAU_GTEST_CANDIDATES)
    if(EXISTS "${candidate}/CMakeLists.txt")
        set(TMAU_GTEST_SOURCE "${candidate}")
        break()
    endif()
endforeach()

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)

if(TMAU_GTEST_SOURCE)
    message(STATUS "Google Test: используется ${TMAU_GTEST_SOURCE}")
    # Вендорённая копия Google Test в task_02 не содержит переменной версии
    # в корневом CMakeLists. Без неё CMake 4 отказывается обрабатывать
    # set_target_properties(... VERSION ...), поэтому задаём значение явно.
    if(NOT DEFINED GOOGLETEST_VERSION)
        set(GOOGLETEST_VERSION 1.11.0)
    endif()
    add_subdirectory(${TMAU_GTEST_SOURCE} ${CMAKE_BINARY_DIR}/googletest EXCLUDE_FROM_ALL)
else()
    message(STATUS "Google Test: загрузка через FetchContent (v1.17.0)")
    include(FetchContent)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(googletest)
endif()

include(GoogleTest)

add_executable(as06805_task_03_tests
    PidRegulatorTest.cpp
    PlantModelsTest.cpp
    PlantFactoryTest.cpp
    MetricsTest.cpp
    SimulationTest.cpp
    CsvExporterTest.cpp
    CommandLineTest.cpp
    DemoRunnerTest.cpp
)

target_link_libraries(as06805_task_03_tests
    PRIVATE
        as06805_pid_core
        gtest
        gtest_main
)

if(MSVC)
    target_compile_options(as06805_task_03_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06805_task_03_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

# gtest_add_tests не создаёт JSON-файл в каталоге сборки и работает
# с кириллицей в пути (в отличие от gtest_discover_tests).
gtest_add_tests(TARGET as06805_task_03_tests
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    TEST_PREFIX "gtest:")
