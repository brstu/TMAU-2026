include(FetchContent)

# Google Test скачивается при конфигурации (нужен доступ к github.com).
find_package(GTest CONFIG QUIET)
if(NOT TARGET GTest::gtest_main)
  FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)
endif()

add_executable(pid_tests
  test_models.cpp
  test_pid.cpp
  test_simulation.cpp
  test_factory.cpp)
target_link_libraries(pid_tests PRIVATE pid_core_task_03 GTest::gtest_main)

if(MSVC)
  target_compile_options(pid_tests PRIVATE /W3 /utf-8)
else()
  target_compile_options(pid_tests PRIVATE -Wall -Wextra)
endif()

# Тесты собираются в <build>/bin рядом с программой.
set_target_properties(pid_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER "${CONFIG}" CONFIG_UPPER)
  set_target_properties(pid_tests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin")
endforeach()

# Один тест CTest запускает весь набор Google Test.
add_test(NAME pid_tests COMMAND pid_tests)
