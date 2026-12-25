# Registra um teste que executa um programa e confere o resultado
# (run_test.cmake).
#
#   TARGET  alvo a executar (padrão: lumbr)
#   DIR     diretório de onde o programa é executado
#   ARGS    argumentos passados ao programa
#   ENV     alterações no ambiente, no formato de "cmake -E env"
#   EXIT    código de saída esperado
#   STDOUT  saída padrão exata, sem a quebra de linha final (padrão: vazia)
#   STDERR  trechos que devem aparecer em stderr (padrão: stderr vazio)
function(lumbr_add_test name)
    cmake_parse_arguments(TEST "" "TARGET;DIR;EXIT;STDOUT" "ARGS;ENV;STDERR" ${ARGN})

    if(NOT TEST_TARGET)
        set(TEST_TARGET lumbr)
    endif()

    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND} -E env ${TEST_ENV} ${CMAKE_COMMAND}
            "-DPROGRAM=$<TARGET_FILE:${TEST_TARGET}>"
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

# Configuração padrão (sem argumentos). Cada init.lua de tests/config imprime de
# onde veio, para o teste saber qual foi carregado.
set(CONFIG_DIR "${CMAKE_CURRENT_SOURCE_DIR}/config")
set(XDG_DIR "${CONFIG_DIR}/xdg")
set(HOME_DIR "${CONFIG_DIR}/home")

lumbr_add_test(config_xdg
    DIR "${CONFIG_DIR}"
    ENV "XDG_CONFIG_HOME=${XDG_DIR}" "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "config: xdg"
)

lumbr_add_test(config_xdg_without_home
    DIR "${CONFIG_DIR}"
    ENV "XDG_CONFIG_HOME=${XDG_DIR}" --unset=HOME
    EXIT 0
    STDOUT "config: xdg"
)

lumbr_add_test(config_xdg_unset
    DIR "${CONFIG_DIR}"
    ENV --unset=XDG_CONFIG_HOME "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "config: home"
)

lumbr_add_test(config_xdg_empty
    DIR "${CONFIG_DIR}"
    ENV "XDG_CONFIG_HOME=" "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "config: home"
)

# A partir de CONFIG_DIR, "xdg" existe: só não é usado por ser relativo.
lumbr_add_test(config_xdg_relative
    DIR "${CONFIG_DIR}"
    ENV "XDG_CONFIG_HOME=xdg" "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "config: home"
)

lumbr_add_test(config_home_unset
    DIR "${CONFIG_DIR}"
    ENV --unset=XDG_CONFIG_HOME --unset=HOME
    EXIT 1
    STDERR "defina XDG_CONFIG_HOME ou HOME com um caminho absoluto"
)

lumbr_add_test(config_home_relative
    DIR "${CONFIG_DIR}"
    ENV --unset=XDG_CONFIG_HOME "HOME=home"
    EXIT 1
    STDERR "defina XDG_CONFIG_HOME ou HOME com um caminho absoluto"
)

# HOME tem uma configuração válida, que não deve ser usada como alternativa.
lumbr_add_test(config_missing
    DIR "${CONFIG_DIR}"
    ENV "XDG_CONFIG_HOME=${CONFIG_DIR}/nao_existe" "HOME=${HOME_DIR}"
    EXIT 1
    STDERR
        "não foi possível ler o script"
        "cannot open ${CONFIG_DIR}/nao_existe/lumbr/init.lua"
)

# O diretório de trabalho contém outro init.lua, que deve ser ignorado.
lumbr_add_test(config_ignores_working_directory
    DIR "${PROJECT_SOURCE_DIR}/examples"
    ENV "XDG_CONFIG_HOME=${XDG_DIR}" "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "config: xdg"
)

lumbr_add_test(config_explicit_script
    DIR "${PROJECT_SOURCE_DIR}/examples"
    ARGS init.lua
    ENV "XDG_CONFIG_HOME=${XDG_DIR}" "HOME=${HOME_DIR}"
    EXIT 0
    STDOUT "LumBr ${PROJECT_VERSION}"
)

# Linha de comando. --version e --help rodam sem HOME nem XDG_CONFIG_HOME para
# garantir que não dependem da configuração.
lumbr_add_test(cli_version
    DIR "${SCRIPTS_DIR}"
    ARGS --version
    ENV --unset=XDG_CONFIG_HOME --unset=HOME
    EXIT 0
    STDOUT "LumBr ${PROJECT_VERSION}"
)

lumbr_add_test(cli_help
    DIR "${SCRIPTS_DIR}"
    ARGS --help
    ENV --unset=XDG_CONFIG_HOME --unset=HOME
    EXIT 0
    STDOUT
"uso: lumbr [script.lua]
     lumbr --version
     lumbr --help

Sem argumentos, carrega a configuração padrão:
  $XDG_CONFIG_HOME/lumbr/init.lua ou ~/.config/lumbr/init.lua

  script.lua  executa o script informado
  --version   mostra a versão e sai
  --help      mostra esta ajuda e sai"
)

lumbr_add_test(cli_unknown_option
    DIR "${SCRIPTS_DIR}"
    ARGS --desconhecida
    EXIT 1
    STDERR "opção desconhecida: --desconhecida" "uso: lumbr"
)

lumbr_add_test(cli_version_extra_argument
    DIR "${SCRIPTS_DIR}"
    ARGS --version api.lua
    EXIT 1
    STDERR "argumento inesperado: api.lua" "uso: lumbr"
)

lumbr_add_test(cli_help_extra_argument
    DIR "${SCRIPTS_DIR}"
    ARGS --help api.lua
    EXIT 1
    STDERR "argumento inesperado: api.lua" "uso: lumbr"
)

lumbr_add_test(cli_relative_path
    DIR "${CMAKE_CURRENT_SOURCE_DIR}"
    ARGS scripts/api.lua
    EXIT 0
    STDOUT "${PROJECT_VERSION}"
)

lumbr_add_test(cli_absolute_path
    DIR "${CONFIG_DIR}"
    ARGS "${SCRIPTS_DIR}/api.lua"
    EXIT 0
    STDOUT "${PROJECT_VERSION}"
)

# Backend X11, sem exigir um servidor. Como DISPLAY está ausente, uma tentativa
# de conexão falharia antes com outra mensagem: ver a mensagem da validação
# garante que a entrada foi recusada sem conectar.
if(LUMBR_BUILD_X11_DEMO)
    add_executable(x11-input-test
        x11_input_test.c
        "${PROJECT_SOURCE_DIR}/src/platform/x11/x11_backend.c"
    )
    target_include_directories(x11-input-test PRIVATE "${PROJECT_SOURCE_DIR}/src")
    target_compile_options(x11-input-test PRIVATE -Wall -Wextra -Wpedantic)
    target_link_libraries(x11-input-test PRIVATE PkgConfig::XCB)

    function(lumbr_add_x11_input_test case message)
        lumbr_add_test(x11_${case}
            TARGET x11-input-test
            DIR "${CMAKE_CURRENT_SOURCE_DIR}"
            ARGS ${case}
            ENV --unset=DISPLAY
            EXIT 1
            STDERR "${message}"
        )
    endfunction()

    lumbr_add_x11_input_test(null_title "o título não foi informado")
    lumbr_add_x11_input_test(empty_title "o título está vazio")
    lumbr_add_x11_input_test(truncated_utf8 "o título não é UTF-8 válido")
    lumbr_add_x11_input_test(overlong_utf8 "o título não é UTF-8 válido")
    lumbr_add_x11_input_test(surrogate_utf8 "o título não é UTF-8 válido")
    lumbr_add_x11_input_test(zero_width "a largura deve ser maior que zero")
    lumbr_add_x11_input_test(zero_height "a altura deve ser maior que zero")

    lumbr_add_test(x11_connection_failure
        TARGET lumbr-x11-demo
        DIR "${CMAKE_CURRENT_SOURCE_DIR}"
        ENV --unset=DISPLAY
        EXIT 1
        STDERR "não foi possível conectar ao servidor"
    )
endif()
