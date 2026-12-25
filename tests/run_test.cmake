# Executa um programa e confere código de saída, stdout e stderr.
# Chamado pelo CTest; os parâmetros são definidos em lumbr_add_test().

execute_process(
    COMMAND "${PROGRAM}" ${ARGS}
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE stdout
    ERROR_VARIABLE stderr
    OUTPUT_STRIP_TRAILING_WHITESPACE
)

set(failures "")

# Se o processo morrer por um sinal, exit_code é um texto, e não um número.
if(NOT "${exit_code}" STREQUAL "${EXPECTED_EXIT}")
    string(APPEND failures
        "código de saída: esperado ${EXPECTED_EXIT}, obtido ${exit_code}\n")
endif()

if(NOT "${stdout}" STREQUAL "${EXPECTED_STDOUT}")
    string(APPEND failures "stdout: esperado \"${EXPECTED_STDOUT}\"\n")
endif()

if("${EXPECTED_STDERR}" STREQUAL "" AND NOT "${stderr}" STREQUAL "")
    string(APPEND failures "stderr: deveria estar vazio\n")
endif()

foreach(text IN LISTS EXPECTED_STDERR)
    string(FIND "${stderr}" "${text}" position)
    if(position EQUAL -1)
        string(APPEND failures "stderr: não contém \"${text}\"\n")
    endif()
endforeach()

if(NOT "${failures}" STREQUAL "")
    message(FATAL_ERROR
        "${failures}--- stdout ---\n${stdout}\n--- stderr ---\n${stderr}")
endif()
