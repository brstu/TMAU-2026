cmake_minimum_required(VERSION 3.16)
project(Variant21 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(variant21
    main.cpp
    model.cpp
    input_signal.cpp
    simulator.cpp
)

# Исполняемый файл остаётся в стандартной папке CMake:
# build/variant21.exe или build/Release/variant21.exe.
# Файлы результатов программа сохраняет отдельно, в папку src.
if(MSVC)
    target_compile_options(variant21 PRIVATE /utf-8 /W4)
else()
    target_compile_options(variant21 PRIVATE
        -Wall -Wextra -Wpedantic
        -finput-charset=UTF-8
        -fexec-charset=UTF-8
    )
endif()

# При запуске из Visual Studio рабочей папкой будет src,
# чтобы CSV и графики создавались рядом с исходниками.
set_property(TARGET variant21 PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
