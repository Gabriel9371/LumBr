# LumBr

## Documento de Arquitetura, v0.1

**Status:** proposta inicial, muita coisa aqui ainda pode mudar  
**Linguagem principal:** C17  
**Linguagem de extensão:** Lua 5.4  
**Plataforma inicial:** Linux / X11  
**Backend inicial:** XCB

---

## 1. O que é o LumBr

LumBr é um programa nativo para Linux que serve para criar barras de status, widgets flutuantes e outros componentes visuais para o desktop.

A ideia central é que tudo seja extensível em Lua. Quem usa consegue criar, configurar e programar a própria interface sem mexer no código em C e sem recompilar nada.

O que eu quero juntar no projeto:

- desempenho de aplicação nativa, gastando pouca memória e CPU
- a flexibilidade de uma linguagem de script
- personalização de verdade, não só trocar cor e fonte
- código modular, que dê para estender
- funcionar em qualquer distro, não só na minha

### 1.1 Filosofia

**Core pequeno, API rápida e liberdade para o usuário.**

O C cuida do baixo nível. O Lua fica por cima, com uma API mais confortável para configuração, widgets, eventos e aparência.

No caso comum, configurar deve ser só declarar uma tabela. Quem precisar de mais que isso pode programar.

## 2. Objetivos

### 2.1 O que ele precisa fazer

1. Criar barras de status personalizáveis.
2. Criar widgets independentes e flutuantes.
3. Ser configurado e programado em Lua.
4. Ter uma API de desenho acessível pelos scripts.
5. Tratar eventos de mouse e teclado.
6. Atualizar componentes dinamicamente.
7. Recarregar a configuração sem reiniciar o programa.
8. Aceitar componentes reutilizáveis e módulos feitos pelos usuários.

### 2.2 Como ele precisa se comportar

- Consumir pouca memória e CPU.
- Redesenhar só quando precisa.
- Abrir rápido.
- Não depender de nenhum serviço pesado rodando junto.
- Ter código organizado em módulos.
- Compilar sem dor de cabeça em distros diferentes.
- Ser previsível, inclusive quando dá erro.

## 3. Arquitetura geral

São quatro camadas: core, backend de plataforma, renderer e runtime Lua.

### 3.1 Core

Escrito em C17. É quem segura o resto junto:

- inicialização e encerramento
- gerenciamento de memória
- janelas e superfícies
- loop principal de eventos
- componentes
- integração entre os módulos internos
- comunicação com o runtime Lua

Nada específico de uma distro entra aqui.

### 3.2 Backend de plataforma

É a parte que conversa com o sistema gráfico. O primeiro backend é X11, usando XCB.

Ele cuida de:

- criar e destruir janelas
- processar os eventos do servidor X
- gerenciar as propriedades das janelas
- controlar posição e tamanho
- passar para o core as informações que ele precisa

Esse código fica isolado das outras camadas. Quero suportar Wayland no futuro, mas não no primeiro MVP.

### 3.3 Renderer

Faz a composição e o desenho. Começa com Cairo para o 2D e Pango para texto, fontes e layout tipográfico.

Ele cuida de:

- desenhar formas geométricas
- renderizar texto
- lidar com cores, e com transparência quando houver suporte
- controlar as superfícies de desenho
- evitar redesenho à toa

O renderer não sabe o que é um widget. Ele recebe o que desenhar e desenha.

### 3.4 Runtime Lua

Usa Lua 5.4 e cuida de:

- iniciar e administrar a VM
- carregar as configurações
- expor a API pública do LumBr
- registrar as funções e bibliotecas que os scripts podem usar
- executar callbacks
- tratar erros de execução
- permitir a criação de componentes personalizados

Por enquanto, a aplicação inteira usa uma VM só. Não vai ter uma VM por widget.

## 4. Organização dos módulos

A estrutura que tenho em mente:

```text
src/
├── core/
│   ├── application.c
│   ├── event_loop.c
│   ├── window_manager.c
│   └── component.c
│
├── platform/
│   └── x11/
│       ├── x11_backend.c
│       ├── x11_window.c
│       └── x11_events.c
│
├── renderer/
│   ├── renderer.c
│   ├── cairo_renderer.c
│   └── text_renderer.c
│
├── scripting/
│   ├── lua_runtime.c
│   ├── lua_api.c
│   ├── lua_window.c
│   └── lua_drawing.c
│
└── main.c
```

Isso deve mudar conforme o código for andando. Abstração só entra quando fizer falta.

## 5. Janelas

O LumBr roda como um processo só, que pode administrar várias janelas: a barra, os widgets flutuantes e outros componentes gráficos independentes. Cada uma tem seu tamanho, posição, comportamento e conteúdo.

Widget não mexe direto em estrutura do XCB nem em recurso interno do sistema gráfico. Tudo que envolve janela passa pelas interfaces do core.

### 5.1 Gerenciadores de janelas

Os primeiros testes vão ser no bspwm e no i3.

Ainda preciso estudar quais propriedades EWMH são necessárias para barras e janelas auxiliares, e implementar isso direito.

Também está em aberto como tratar as janelas flutuantes: deixar o WM gerenciar ou usar `override_redirect`. Vou testar os dois na prática antes de bater o martelo.

## 6. API pública em Lua

Essa é a parte mais importante do LumBr para quem usa. Dá para montar uma interface inteira sem escrever uma linha de C.

A API vai crescer aos poucos, até cobrir:

- inicialização e configuração
- criação de janelas
- criação de widgets
- desenho
- eventos
- timers e atualizações
- temas e estilos
- componentes reutilizáveis

### 6.1 Exemplo

Nada disso está implementado ainda. É só para mostrar a cara que eu quero que a API tenha:

```lua
local lumbr = require("lumbr")

lumbr.setup({
    theme = "catppuccin-mocha"
})

lumbr.widget({
    name = "system_monitor",

    window = {
        x = 20,
        y = 60,
        width = 280,
        height = 160
    },

    update_interval = 1000,

    draw = function(ctx, state)
        ctx:rounded_rect({
            x = 0,
            y = 0,
            width = 280,
            height = 160,
            radius = 12,
            color = "#1e1e2e"
        })

        ctx:text("SYSTEM", {
            x = 18,
            y = 20,
            size = 14
        })
    end
})
```

### 6.2 Regras da API

- Simples para quem está começando, sem limitar quem já manja.
- Nomes consistentes, que dê para adivinhar.
- Documentação clara.
- Erro em Lua tem que dizer o que quebrou e onde.
- API pública e implementação interna ficam separadas.

A API também não pode depender do backend gráfico. O script não precisa saber se está rodando em cima de XCB ou de outra coisa.

## 7. Desempenho e recursos

Desempenho entra na arquitetura desde o começo. Não quero deixar para otimizar depois.

### 7.1 Redesenhar só quando precisa

Nada de loop a 60 FPS para desenhar um componente parado. Só redesenha quando:

- o conteúdo mudou
- o estado do componente mudou
- a janela precisa ser redesenhada
- tem uma animação rodando

### 7.2 Cada componente no seu ritmo

Cada componente pode ter o próprio intervalo de atualização. Um relógio não precisa atualizar na mesma frequência que um monitor de CPU.

### 7.3 Coletar é uma coisa, desenhar é outra

A coleta de dados do sistema fica separada da renderização. No caso de um widget de CPU:

- a coleta busca os dados
- o estado do widget guarda os dados
- o renderer desenha o que estiver no estado

### 7.4 Memória

O que evitar:

- alocar demais durante a renderização
- copiar superfície sem necessidade
- esquecer de liberar recurso gráfico
- criar objeto Lua à toa

O gerenciamento de memória tem que ser explícito, e documentado.

## 8. Eventos

O loop principal fica no core. Para começar, ele trata:

- exposição e redesenho
- movimento do mouse
- cliques
- teclas
- mudança de tamanho
- pedido de encerramento

O que for relevante para o script é repassado aos callbacks registrados em Lua. Processar um evento não deve travar o resto da aplicação sem necessidade.

## 9. Portabilidade

O LumBr tem que compilar em distros diferentes. As prioritárias são:

- Ubuntu e derivados, incluindo o Linux Mint
- Arch e derivados

Para isso funcionar, o código-fonte fica separado do empacotamento. O build usa CMake, com pkg-config para achar as dependências, e nenhum caminho absoluto específico de distro.

### 9.1 Dependências iniciais

- GCC ou Clang com suporte a C17
- CMake
- pkg-config
- XCB
- Cairo com suporte a XCB
- Pango
- Lua 5.4

## 10. Primeiro MVP

O MVP serve para provar que as camadas funcionam juntas.

### O que entra

1. Projeto compilando com CMake.
2. Inicialização do core em C.
3. Inicialização da VM Lua 5.4.
4. Conexão com o servidor X11 via XCB.
5. Criação de uma janela nativa.
6. Integração com Cairo.
7. Texto renderizado com Pango.
8. Carregamento de um `init.lua`.
9. API Lua básica para criar e configurar uma janela.
10. Tratamento básico de eventos.
11. Encerramento limpo.

### O que fica para depois

- Wayland
- system tray
- integração completa com workspaces
- widgets de áudio
- calendário
- animações complexas
- gerenciador de temas completo
- sistema de plugins distribuídos
- gerenciamento avançado de múltiplos monitores

## 11. Como vai ser desenvolvido

Aos poucos, um pedaço por vez. Cada módulo com uma responsabilidade clara e uma interface bem definida.

Compilar não quer dizer que está pronto. Antes de dar algo por concluído, conferir se:

- compila
- roda
- faz o que deveria
- trata os erros
- libera o que alocou
- funciona nos ambientes suportados

Toda mudança passa por revisão antes de ir para a branch principal.

## 12. Princípios de engenharia

1. Complexidade só entra se provar que é necessária.
2. Não trocar desempenho por conveniência.
3. Não trocar extensibilidade por micro-otimização prematura.
4. O core não depende da API pública Lua.
5. A API pública não depende do backend gráfico.
6. Nada fora do escopo entra sem aprovação.
7. Preferir código explícito e fácil de manter.
8. Medir antes de dizer que algo é mais rápido.
9. Anotar as decisões de arquitetura que importam.
10. Não quebrar a compatibilidade entre distros.

---

**LumBr: Brazilian spirit. Linux freedom.**
