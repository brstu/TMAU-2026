# GoogleTest 1.14.0 лежит рядом с тестами, поэтому для сборки не нужны
# ни Git, ни доступ в Интернет.
set(GTEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/googletest")
if(NOT EXISTS "${GTEST_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "GoogleTest not found in ${GTEST_DIR}")
endif()

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(BUILD_GMOCK ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_build_tests OFF CACHE BOOL "" FORCE)
set(gmock_build_tests OFF CACHE BOOL "" FORCE)

add_subdirectory("${GTEST_DIR}" "${CMAKE_BINARY_DIR}/googletest" EXCLUDE_FROM_ALL)

set(LAB1_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../src/lab1")
set(LAB2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../src")

add_executable(as06810_unit_tests
    test_lab1_models.cpp
    test_pole_analysis.cpp
    test_excitation_mock.cpp
    "${LAB2_DIR}/PoleAnalysis.cpp"
    "${LAB2_DIR}/Excitation.cpp"
    "${LAB2_DIR}/Runner.cpp"
    "${LAB1_DIR}/Model1_7.cpp"
    "${LAB1_DIR}/Model2_9.cpp"
    "${LAB1_DIR}/Model3_1.cpp"
    "${LAB1_DIR}/InputSignal.cpp"
)

target_include_directories(as06810_unit_tests PRIVATE
    "${LAB2_DIR}"
    "${LAB1_DIR}"
)

target_link_libraries(as06810_unit_tests PRIVATE
    GTest::gtest_main
    GTest::gmock
)

set_target_properties(as06810_unit_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(as06810_unit_tests PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06810_unit_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Один агрегированный тест CTest: так сборка работает и в каталогах
# с кириллицей, где gtest_discover_tests не может открыть JSON-файл.
# Количество отдельных TestCase видно в выводе самого Google Test.
# Google Test uses narrow file APIs on Windows and cannot create its XML
# report inside a path with Cyrillic characters. The test therefore runs with
# an ASCII temporary working directory, where it writes test_report.xml.
set(GTEST_RUN_DIR "$ENV{TEMP}/as06810_gtest")
file(MAKE_DIRECTORY "${GTEST_RUN_DIR}")

add_test(NAME as06810_unit_tests COMMAND as06810_unit_tests --gtest_output=xml:test_report.xml)
set_tests_properties(as06810_unit_tests PROPERTIES
    TIMEOUT 120
    WORKING_DIRECTORY "${GTEST_RUN_DIR}"
)
