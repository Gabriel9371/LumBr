#ifndef LUMBR_CORE_CONFIG_PATH_H
#define LUMBR_CORE_CONFIG_PATH_H

/*
 * Monta o caminho do init.lua padrão, segundo a XDG Base Directory:
 *
 *   1. $XDG_CONFIG_HOME/lumbr/init.lua, se a variável for um caminho absoluto;
 *   2. $HOME/.config/lumbr/init.lua, caso contrário.
 *
 * Não verifica se o arquivo existe nem cria nada no disco.
 *
 * Quem chama é dono da string e deve liberá-la com free(). Em caso de falha,
 * descreve o erro em stderr e retorna NULL.
 */
char *config_path_default(void);

#endif
