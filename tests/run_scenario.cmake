execute_process(
    COMMAND "${EXECUTABLE}"
    INPUT_FILE "${SCENARIO}"
    OUTPUT_VARIABLE actual_output
    ERROR_VARIABLE error_output
    RESULT_VARIABLE result
    TIMEOUT 5
)

if(NOT "${result}" STREQUAL "0")
    message(FATAL_ERROR "CLI execution failed: ${result}\n${error_output}")
endif()

file(READ "${EXPECTED}" expected_output)

if(NOT "${actual_output}" STREQUAL "${expected_output}")
    message(FATAL_ERROR
        "Output mismatch.\n"
        "Expected:\n${expected_output}\n"
        "Actual:\n${actual_output}\n"
    )
endif()