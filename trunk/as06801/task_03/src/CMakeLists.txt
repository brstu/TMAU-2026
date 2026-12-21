# Этот файл подключается и из task_03/CMakeLists.txt, и из корневого CMakeLists.txt
# репозитория, поэтому здесь нет project() и имена целей уникальны для работы.
add_library(pid_core_task_03 STATIC
  Model.cpp
  PidController.cpp
  Simulation.cpp
  PlantFactory.cpp)
target_include_directories(pid_core_task_03 PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(pid_core_task_03 PUBLIC cxx_std_17)
target_compile_options(pid_core_task_03 PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
  $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>)

add_executable(pid_task_03 main.cpp PlotLauncher.cpp)
target_link_libraries(pid_task_03 PRIVATE pid_core_task_03)
target_compile_options(pid_task_03 PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall;-Wextra;-Wpedantic>
  $<$<CXX_COMPILER_ID:MSVC>:/W4;/utf-8>)
if(MSVC)
  target_compile_definitions(pid_task_03 PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Исполняемый файл попадает в <build>/bin, plot.py копируется рядом с ним.
set_target_properties(pid_task_03 PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)
  string(TOUPPER "${CONFIG}" CONFIG_UPPER)
  set_target_properties(pid_task_03 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER} "${CMAKE_BINARY_DIR}/bin")
endforeach()
add_custom_command(TARGET pid_task_03 POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
          "${CMAKE_CURRENT_SOURCE_DIR}/plot.py" "$<TARGET_FILE_DIR:pid_task_03>")
