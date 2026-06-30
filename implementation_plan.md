# Plano de Implementação do SO Simulado

O objetivo deste documento é esclarecer o escopo do trabalho trimestral e fornecer um roteiro passo-a-passo para o desenvolvimento do Sistema Operacional Simulado. 

## Critérios de Avaliação e Restrições Arquiteturais

> [!IMPORTANT]  
> **Decisão de Arquitetura**: O sistema será desenvolvido em **C++ utilizando um subset focado em C (abordagem procedural / programação funcional)**. Não usaremos classes ou abstrações de Programação Orientada a Objetos para gerenciar as estruturas do SO. As estruturas de dados serão definidas via `struct` globais estáticas ou passadas por ponteiro/cópia, e as ações serão manipuladas por puras chamadas de funções.

O projeto será julgado através dos seguintes pontos de atenção durante todo o desenvolvimento:
- **Qualidade e Boas práticas**: Manter o código C-like organizado (ex: modularização com diferentes funções e headers se necessário).
- **Completude e Corretude**: Evitar memory leaks e comportamentos inesperados do simulador.
- **Experiência do Usuário (UX)**: O terminal deverá ser responsivo e fácil de interagir.
- **Domínio Teórico**: Entender *por que* o teclado usa espera ocupada vs interrupção, *por que* ocorre Page Fault, etc.

## Entendimento do Escopo (Entregáveis do Trimestre)

1. **Monotarefa**: O SO executa apenas 1 processo por vez.
2. **`idle.bin`**: Sempre que o SO estiver ocioso (sem nenhum programa do usuário executando), o programa `idle.bin` deve ser colocado em execução.
3. **Estrutura de Processo (PCB em struct)**: Representação em código (ex: struct) do estado de um processo em execução. Isso inclui salvar registradores e manter um ponteiro para a Tabela de Páginas do processo.
4. **Interrupção de Teclado e Terminal**: Receber caracteres digitados na interrupção `Keyboard`, armazenar em um buffer de string de C (char array ou std::string_view) e tratar comandos no terminal (`Command Terminal`). Comandos obrigatórios:
   - `exit`: Sair do simulador.
   - `load <programa>`: Carregar um programa.
   - `kill`: Matar o programa em execução.
5. **Chamadas de Sistema (Syscalls 0 a 3)**:
   - `0`: Fechar/Finalizar o processo.
   - `1`: Imprimir String (com tradução de endereço virtual -> físico).
   - `2`: Imprimir quebra de linha (New line).
   - `3`: Imprimir número Inteiro.
6. **Gerenciamento de Memória Virtual (Paginação)**:
   - A CPU será operada no modo `Paging` (Modo 2).
   - Estruturas de manipulação de bits na tabela serão feitas com operadores bit a bit ou `struct` em C.
   - Uso de **Demand Paging**.
7. **Tratamento de Exceções de CPU**:
   - Falhas de Página (`VmemPageFault`) para o *Demand Paging*.
   - Falhas de Proteção Geral (GPF): `VmemGPFnotReadable`, `VmemGPFnotWritable`, `VmemGPFnotExecutable`. Matar o processo via rotina C.

---

## Proposta de Cronograma e Entregas Semanais

### Fase 1: Infraestrutura de Entrada e Comandos (Semanas 1-2)
*O foco é conseguir interagir com o sistema puramente via funções procedurais.*
- [ ] Mapear as portas de I/O do Terminal (`TerminalSet`, `TerminalUpload`, `TerminalReadTypedChar`).
- [ ] Implementar a lógica do tratador de interrupção (na função `OS::interrupt` global) para capturar `Keyboard`.
- [ ] Criar um buffer estático ou global no namespace OS para ler caracteres.
- [ ] Implementar o interpretador de comandos em função isolada (`parse_command()`).
- [ ] Implementar comando `exit` (chama `cpu->turn_off()`).

### Fase 2: Estrutura do Processo e Execução Básica (Semanas 3-4)
*O foco é conseguir rodar o código do `idle.bin`.*
- [ ] Definir a `struct Process` e criar uma variável global `current_process` para guardar o contexto atual.
- [ ] Criar rotinas em C como `init_process()`, `save_context()`, e `restore_context()`.
- [ ] Rotina para carregar o binário `idle.bin` usando a API `load_from_disk_to_16bit_buffer` da biblioteca.
- [ ] Finalizar o comando `load` do terminal.
- [ ] Implementar o comando `kill` (destrói o contexto de `current_process` e retorna ao iddle).

### Fase 3: Chamadas de Sistema (Semanas 5-6)
*O foco é fazer os programas rodarem de verdade.*
- [ ] Implementar `OS::syscall()` com um grande bloco `switch` verificando `cpu->get_gpr(0)`.
- [ ] Syscall 0: Chama a função procedural que encapsula a lógica de `kill`.
- [ ] Syscalls 1, 2 e 3: Implementar as impressões (`terminal_print` de `os-lib.h`). O desafio será ler a string usando `pmem_read` com a devida conversão de endereços virtuais caso o ponteiro indique tal formato.

### Fase 4: Gerenciamento de Memória, Paginação e Exceções (Semanas 7-10)
- [ ] Alterar o modo da CPU para `Paging`.
- [ ] Criar um array estático que represente a Memória Física livre/ocupada (Gerenciador de Frames).
- [ ] Implementar o tratamento de `VmemPageFault` no bloco `switch` de `OS::interrupt`. Ao acessar algo não mapeado, checa se faz sentido pro processo, aloca o frame livre (função `alloc_frame()`), atualiza o ponteiro e devolve o controle.
- [ ] Capturar falhas de proteção (GPF): Chamar função `kill_current_process()` e reportar erro no terminal App ou Kernel.

---

## Perguntas em Aberto (Open Questions)

> [!WARNING]
> **Necessidade de Esclarecimento sobre Syscalls:** Como a documentação diz que as Syscalls da disciplina são a 0 até 3, o *Demand Paging* se referirá apenas a lidar com Falta de Página (Page Fault) no processo de execução inicial do arquivo e no limite da pilha? Ou você terá que fazer o tratamento também para a **Syscall 4 (Alocação dinâmica)** mesmo ela não constando na sua lista de itens requeridos?

## Plano de Verificação

A verificação do nosso progresso consistirá em:
1. Compilar o projeto a cada etapa usando o `Makefile` disponibilizado na raiz do projeto (`make`). Todo o código seguirá estrita sintaxe C.
2. Interações no terminal com verificação de ponteiros e loops da string.
3. Simulação de erros de memória e Page Faults forçados para verificar o Demand Paging.

---

---

# Plano de Refatoração e Simplificação (Fase Atual)

## User Review Required
> [!IMPORTANT]
> Avalie a separação de arquivos proposta abaixo. Vou extrair toda a parte de Processos de `os.cpp` para deixar o código limpo e organizado. Além disso, removerei os `try/catch` conforme solicitado. Observe as explicações técnicas antes de aprovar.

## Explicações Técnicas (O que está implementado, funciona e por quê)

### 1. O que é o `disk_image`?
Pense no `disk_image` (`std::vector<uint16_t>`) como um pendrive ou o HD do simulador. 
Em vez de copiar todo o arquivo `.bin` para a Memória RAM de uma vez só quando você digita `load` (o que encheria a RAM rápido), nós simplesmente guardamos os bytes originais do arquivo dentro da estrutura do Processo (no `disk_image`).
- **Funciona? SIM.** Isso é a base do **Demand Paging** (Paginação sob Demanda).
- **Como funciona?** O SO liga, a memória RAM está VAZIA. Quando a CPU tenta ler a instrução 0, ela não acha e grita ("Page Fault!"). O SO pausa, pega apenas 1 página (16 palavras) do `disk_image`, copia pra RAM, e manda a CPU tentar de novo. Funciona perfeitamente.

### 2. Por que remover os `try / catch`?
Você pediu para remover os blocos `try/catch` no carregamento dos programas (`load_idle` e `load_program`).
- **Simplificação:** O código vai ficar mais curto e direto.
- **Consequência:** A função da biblioteca do professor (`Lib::load_from_disk_to_16bit_buffer`) lança um erro (`std::exception`) se você tentar carregar um arquivo que não existe. Sem o `try/catch`, se você digitar `load arquivo_falso.bin`, o simulador vai **fechar sozinho/crashar** imediatamente. Como esse é um trabalho acadêmico de SO, isso é totalmente aceitável se o professor não exigiu tratamento de erro bonitinho no terminal.

### 3. O que Exatamente está Implementado e FUNCIONA?
- **Boot e Idle:** O simulador inicia com Paging ligado, carrega `idle.bin` (sob demanda) e a CPU roda ele. **(Funciona!)**
- **Execução de Programas:** O comando `load` carrega um arquivo, pausa o idle e roda o programa. **(Funciona!)**
- **Comando Kill (Syscall 0):** Encerra o programa atual e volta para o idle suavemente. **(Funciona!)**
- **Terminal e Comandos:** Digitação, backspace e a interrupção do teclado. **(Funciona!)**
- **Print de String (Syscall 1):** Lê char por char traduzindo endereço virtual para físico e joga na tela. **(Funciona!)**
- **Paginação:** Alocação de frames e tratamento de Falta de Página (Page Fault). **(Funciona!)**

## Proposed Changes

Para organizar melhor o código sem criar um milhão de arquivos, vamos dividir em 2 pilares:

### Pilar 1: Processos (Novo Componente)
#### [NEW] [process.h](file:///c:/Users/unimake01/Documents/trab-so/so-sim-cpp-exercicio/os/process.h)
- Vai conter a declaração da `struct Process` e das variáveis globais externas (`extern Process* current_process;`, etc).
- Declarações de `save_context`, `restore_context`, `load_idle`, `load_program`, `kill_current_process`, e o gerenciador de memória `alloc_frame`.

#### [NEW] [process.cpp](file:///c:/Users/unimake01/Documents/trab-so/so-sim-cpp-exercicio/os/process.cpp)
- Vai conter o "grosso" do código: a lógica de criação de processos, o array de frames (`free_frames`) e as funções de troca de contexto.
- **Simplificação:** Aqui, removeremos os `try/catch` de `load_idle` e `load_program`, deixando apenas a leitura direta do `Lib::load_from_disk...`.

### Pilar 2: O Núcleo do SO
#### [MODIFY] [os.cpp](file:///c:/Users/unimake01/Documents/trab-so/so-sim-cpp-exercicio/os/os.cpp)
- Ficará extremamente limpo.
- Terá apenas as funções base da arquitetura: `boot`, `interrupt` (onde fica o switch case do terminal e do Page Fault), `syscall` (switch case de chamadas) e o `parse_command`.
- Ele fará um `#include "process.h"` para poder acessar e criar os processos.

#### [MODIFY] [Makefile](file:///c:/Users/unimake01/Documents/trab-so/so-sim-cpp-exercicio/Makefile)
- Adicionar `os/process.o` às regras de compilação para que o novo arquivo seja compilado junto com o `os.cpp`.
