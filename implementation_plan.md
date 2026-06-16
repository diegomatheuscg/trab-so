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
