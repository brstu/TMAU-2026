# Модели объекта управления берутся из практической работы №1 (без копирования)
set(TASK1 ${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src)

# Библиотека с регулятором и контуром: общая для программы и тестов
add_library(as06720_pid STATIC
    PIDController.cpp
    Plant.cpp
    ClosedLoop.cpp
    ZieglerNichols.cpp
    ResultWriter.cpp
    ${TASK1}/Model1_5.cpp
    ${TASK1}/Model2_9.cpp
    ${TASK1}/Model3_3.cpp
)
target_include_directories(as06720_pid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${TASK1})

add_executable(as06720_task_03 main.cpp)
target_link_libraries(as06720_task_03 PRIVATE as06720_pid)

# Каталог src может подключаться и из корневого CMakeLists.txt репозитория,
# поэтому стандарт задаётся для целей, а не для проекта
set_target_properties(as06720_pid as06720_task_03 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(as06720_pid PRIVATE /W4)
    target_compile_options(as06720_task_03 PRIVATE /W4)
else()
    target_compile_options(as06720_pid PRIVATE -Wall -Wextra)
    target_compile_options(as06720_task_03 PRIVATE -Wall -Wextra)
endif()
