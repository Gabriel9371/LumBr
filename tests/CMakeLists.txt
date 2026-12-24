# Registra um teste que executa o lumbr e confere o resultado (run_test.cmake).
#
#   DIR     diretório de onde o lumbr é executado
#   ARGS    argumentos passados ao lumbr
#   EXIT    código de saída esperado
#   STDOUT  saída padrão exata, sem a quebra de linha final (padrão: vazia)
#   STDERR  trechos que devem aparecer em stderr (padrão: stderr vazio)
function(lumbr_add_test name)
    cmake_parse_arguments(TEST "" "DIR;EXIT;STDOUT" "ARGS;STDERR" ${ARGN})

    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND}
            "-DLUMBR=$<TARGET_FILE:lumbr>"
            "-DARGS=${TEST_ARGS}"
            "-DEXPECTED_EXIT=${TEST_EXIT}"
            "-DEXPECTED_STDOUT=${TEST_STDOUT}"
            "-DEXPECTED_STDERR=${TEST_STDERR}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/run_test.cmake"
        WORKING_DIRECTORY "${TEST_DIR}"
    )
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()

# Os scripts são passados por nome relativo a DIR: o Lua abrevia caminhos longos
# nas mensagens, o que faria o resultado depender de onde está o projeto.
set(SCRIPTS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/scripts")

lumbr_add_test(example
    DIR "${PROJECT_SOURCE_DIR}/examples"
    ARGS init.lua
    EXIT 0
    STDOUT "LumBr ${PROJECT_VERSION}"
)

lumbr_add_test(api
    DIR "${SCRIPTS_DIR}"
    ARGS api.lua
    EXIT 0
    STDOUT "${PROJECT_VERSION}"
)

lumbr_add_test(syntax_error
    DIR "${SCRIPTS_DIR}"
    ARGS syntax_error.lua
    EXIT 1
    STDERR "erro de sintaxe" "syntax_error.lua:2:"
)

lumbr_add_test(runtime_error
    DIR "${SCRIPTS_DIR}"
    ARGS runtime_error.lua
    EXIT 1
    STDERR
        "erro de execução"
        "runtime_error.lua:2: falha proposital"
        "stack traceback:"
        "runtime_error.lua:5: in main chunk"
)

lumbr_add_test(missing_file
    DIR "${SCRIPTS_DIR}"
    ARGS nao_existe.lua
    EXIT 1
    STDERR "não foi possível ler o script" "cannot open nao_existe.lua"
)

lumbr_add_test(too_many_arguments
    DIR "${SCRIPTS_DIR}"
    ARGS api.lua extra
    EXIT 1
    STDERR "uso: lumbr [script.lua]"
)
