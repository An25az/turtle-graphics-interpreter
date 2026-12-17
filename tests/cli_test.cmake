execute_process(
    COMMAND "${TURTLE_APP}" --summary "${EXAMPLES}/square.turtle"
    RESULT_VARIABLE exit_code OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT exit_code EQUAL 0)
    message(FATAL_ERROR "The square summary failed: ${error}")
endif()

string(REPLACE "\r\n" "\n" output "${output}")
foreach(expected "Total distance: 400" "Net displacement: 0" "Final position: (0, 0)")
    string(FIND "${output}" "${expected}\n" match)
    if(match EQUAL -1)
        message(FATAL_ERROR "Missing summary line '${expected}' in: ${output}")
    endif()
endforeach()

execute_process(
    COMMAND "${TURTLE_APP}" --summary "${EXAMPLES}/missing-file.turtle"
    RESULT_VARIABLE exit_code OUTPUT_VARIABLE output ERROR_VARIABLE error)
if(NOT exit_code EQUAL 1 OR NOT error MATCHES "Could not open" OR NOT output STREQUAL "")
    message(FATAL_ERROR "Missing program should fail with a file error. Got: ${exit_code}, ${output}, ${error}")
endif()
