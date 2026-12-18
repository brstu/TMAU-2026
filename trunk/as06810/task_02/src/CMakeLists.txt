# Исходники первой лабораторной работы подключены из подкаталога lab1,
# чтобы вторая работа собиралась автономно, без соседней папки task_01.
set(LAB1_DIR "${CMAKE_CURRENT_SOURCE_DIR}/lab1")

add_executable(as06810_task_02
    main.cpp
    PoleAnalysis.cpp
    Excitation.cpp
    Runner.cpp
    "${LAB1_DIR}/Model1_7.cpp"
    "${LAB1_DIR}/Model2_9.cpp"
    "${LAB1_DIR}/Model3_1.cpp"
    "${LAB1_DIR}/InputSignal.cpp"
)

target_include_directories(as06810_task_02 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${LAB1_DIR}"
)

set_target_properties(as06810_task_02 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

if(MSVC)
    target_compile_options(as06810_task_02 PRIVATE /W4 /utf-8)
else()
    target_compile_options(as06810_task_02 PRIVATE -Wall -Wextra -Wpedantic)
endif()
