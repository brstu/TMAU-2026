include(FetchContent)

# Google Test / Google Mock скачиваются при конфигурации (нужен доступ к github.com).
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)  # единая CRT для MSVC
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(unit_tests
  test_stability.cpp
  test_linear_model.cpp
  test_nonlinear_model.cpp
  test_ode_model.cpp
  test_input_signals.cpp
  test_simulator.cpp)
target_link_libraries(unit_tests PRIVATE models GTest::gmock_main)

if(MSVC)
  target_compile_options(unit_tests PRIVATE /W3 /utf-8)
else()
  target_compile_options(unit_tests PRIVATE -Wall -Wextra)
endif()

if(ENABLE_COVERAGE AND NOT MSVC)
  target_compile_options(unit_tests PRIVATE --coverage -O0 -g)
  target_link_options(unit_tests PRIVATE --coverage)
endif()

# Один тест CTest запускает весь набор Google Test.
# xml-отчёт создаёт сам ctest (--output-junit в run_tests.bat): Google Test не умеет
# писать файлы по путям с кириллицей, например E:\3 курс\...
add_test(NAME unit_tests COMMAND unit_tests)
