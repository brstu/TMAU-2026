# Модели объекта управления берутся из практической работы №1 (без копирования)
set(TASK1 ${CMAKE_CURRENT_SOURCE_DIR}/../../task_01/src)

# Библиотека с регулятором и контуром: общая для программы и тестов
add_library(as06714_pid STATIC
    PIDController.cpp
    Plant.cpp
    DrivenModel3_1.cpp
    ClosedLoop.cpp
    ZieglerNichols.cpp
    ResultWriter.cpp
    ${TASK1}/Model1_7.cpp
    ${TASK1}/Model2_9.cpp
    ${TASK1}/Model3_1.cpp
)
target_include_directories(as06714_pid PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${TASK1})

add_executable(as06714_task_03 main.cpp)
target_link_libraries(as06714_task_03 PRIVATE as06714_pid)

# Каталог src может подключаться и из корневого CMakeLists.txt репозитория,
# поэтому стандарт задаётся для целей, а не для проекта
set_target_properties(as06714_pid as06714_task_03 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
if(MSVC)
    target_compile_options(as06714_pid PRIVATE /W4)
    target_compile_options(as06714_task_03 PRIVATE /W4)
else()
    target_compile_options(as06714_pid PRIVATE -Wall -Wextra)
    target_compile_options(as06714_task_03 PRIVATE -Wall -Wextra)
endif()
