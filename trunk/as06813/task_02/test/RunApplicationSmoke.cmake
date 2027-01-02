execute_process(
    COMMAND "${APP}"
    INPUT_FILE "${INPUT_FILE}"
    WORKING_DIRECTORY "${WORK_DIR}"
    RESULT_VARIABLE app_result
    OUTPUT_VARIABLE app_output
    ERROR_VARIABLE app_error
    TIMEOUT 20
)
if(NOT app_result EQUAL 0)
    message(FATAL_ERROR "Application smoke test failed (${app_result}).\nstdout:\n${app_output}\nstderr:\n${app_error}")
endif()
if(NOT EXISTS "${WORK_DIR}/result_1.3_step.csv")
    message(FATAL_ERROR "Application did not create the expected CSV file.\nstdout:\n${app_output}\nstderr:\n${app_error}")
endif()
file(REMOVE "${WORK_DIR}/result_1.3_step.csv")
