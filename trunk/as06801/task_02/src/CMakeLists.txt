# Этот файл подключается и из task_02/CMakeLists.txt, и из корневого CMakeLists.txt
# репозитория (он вызывает add_subdirectory для каждого trunk/as0*/*/src/),
# поэтому здесь нет project() и имена целей уникальны для этой работы.
add_library(model_core_task_02 STATIC
  Model.cpp
  StabilityAnalyzer.cpp
  LinearModels.cpp
  NonLinearModels.cpp
  DiffEquations.cpp
  InputSignal.cpp
  Simulation.cpp)
target_include_directories(model_core_task_02 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(model_core_task_02 PUBLIC cxx_std_17)
target_compile_options(model_core_task_02 PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
  $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>)

if(ENABLE_COVERAGE AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(model_core_task_02 PRIVATE --coverage -O0 -g)
  target_link_options(model_core_task_02 INTERFACE --coverage)
endif()

add_executable(sim_task_02 main.cpp PlotLauncher.cpp)
target_link_libraries(sim_task_02 PRIVATE model_core_task_02)
target_compile_options(sim_task_02 PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
  $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>)
if(MSVC)
  target_compile_definitions(sim_task_02 PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Исполняемый файл попадает в <build>/bin, plot.py копируется рядом с ним:
# программа ищет его в каталоге исполняемого файла.
set_target_properties(sim_task_02 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER "${CONFIG}" CONFIG_UPPER)
  set_target_properties(sim_task_02 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin")
endforeach()
add_custom_command(TARGET sim_task_02 POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${CMAKE_CURRENT_SOURCE_DIR}/plot.py" "$<TARGET_FILE_DIR:sim_task_02>")
