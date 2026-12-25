# Registra um teste que executa o lumbr e confere o resultado (run_test.cmake).
#
#   DIR     diretório de onde o lumbr é executado
#   ARGS    argumentos passados ao lumbr
#   ENV     alterações no ambiente, no formato de "cmake -E env"
#   EXIT    código de saída esperado
#   STDOUT  saída padrão exata, sem a quebra de linha final (padrão: vazia)
#   STDERR  trechos que devem aparecer em stderr (padrão: stderr vazio)
function(lumbr_add_test name)
    cmake_parse_arguments(TEST "" "DIR;EXIT;STDOUT" "ARGS;ENV;STDERR" ${ARGN})

    add_test(
        NAME ${name}
        COMMAND ${CMAKE_COMMAND} -E env ${TEST_ENV} ${CMAKE_COMMAND}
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
