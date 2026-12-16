add_library(as06823_task_03_core INTERFACE)

target_include_directories(as06823_task_03_core INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(as06823_task_03_core INTERFACE
    cxx_std_17
)

add_executable(as06823_task_03
    main.cpp
)

target_link_libraries(as06823_task_03 PRIVATE
    as06823_task_03_core
)

if(MSVC)
    target_compile_options(as06823_task_03 PRIVATE /W4)
else()
    target_compile_options(as06823_task_03 PRIVATE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()