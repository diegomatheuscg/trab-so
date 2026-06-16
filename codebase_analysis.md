# Análise da Infraestrutura do Simulador e Guia de Início

Este documento explica o que já foi fornecido pelo professor e como você pode dar os primeiros passos no código para construir a Fase 1 do seu SO Simulado.

## 1. O que já está implementado?

Você não precisa (e nem deve) alterar os arquivos das pastas `my-lib` e `arch`. Toda a infraestrutura de hardware já está programada e funciona como se fosse o mundo real. Abaixo estão as peças-chave que você usará:

### A Classe `Arch::Cpu`
Essa é a "placa-mãe" do seu SO. No arquivo `arch/cpu.h` vemos que ela fornece as funções para você controlar o hardware:
- **I/O (Portas)**: `cpu->read_io(port)` e `cpu->write_io(port, value)`. Você usará muito para falar com teclado e tela.
- **Registradores**: `cpu->get_gpr(codigo)` e `cpu->set_gpr(codigo, valor)`. Útil para as chamadas de sistema, onde `r0` é o código da syscall e `r1`, `r2` são os argumentos.
- **Memória Física**: `cpu->pmem_read(paddr)` e `cpu->pmem_write(paddr, value)` para ler e escrever diretamente na memória RAM.
- **Memória Virtual**: Funções como `set_vmem_mode()` e `set_page_table()` para ativar a paginação depois.
- **Controle de Energia**: `cpu->turn_off()` desliga o simulador.

### Funções Auxiliares (`lib.h` e `os-lib.h`)
- O arquivo `os-lib.h` tem um excelente atalho: `terminal_println(cpu, Terminal::Command, "Sua string");`. Isso facilita muito a escrita na tela, poupando você de ter que enviar caractere por caractere manualmente para a porta de I/O de vídeo. Ele faz o loop para você!
- Funções como `terminal_is_backspace(c)` ou `terminal_is_return(c)` ajudam a saber se a tecla pressionada no teclado foi Enter ou Apagar.
- Em `lib.h`, temos `Lib::load_from_disk_to_16bit_buffer("nome.bin")`, que vai ser a chave para ler os programas na Fase 2.

### O Esqueleto do SO (`os.cpp`)
Atualmente, ele tem 3 funções vazias ou quase vazias:
1. `boot(Arch::Cpu *cpu)`: Roda uma vez quando o simulador liga. Hoje ele apenas "suja" os terminais de texto mostrando onde eles ficam.
2. `interrupt(const InterruptCode interrupt)`: Chamada **automaticamente** pelo hardware quando ocorre um evento de fora (ex: alguém aperta o teclado ou dá erro de memória).
3. `syscall()`: Chamada quando um programa do usuário faz a instrução de interrupção por software, pedindo um serviço do kernel.

---

## 2. Como Começar a Codar (Recomendação Passo a Passo)

Como combinamos de não usar Orientação a Objetos no código que nós formos escrever, tudo será global ou estático no `os.cpp`. A **Fase 1** consiste em criar o interpretador de comandos. Siga este roteiro:

### Passo 2.1: Criar o Buffer Global do Terminal
Abra o `os.cpp` e crie variáveis para guardar o que o usuário digita:
```cpp
namespace OS {

// Variáveis globais em C-style para o buffer de entrada
static char cmd_buffer[256];
static int cmd_length = 0;

// Ponteiro global para a CPU (útil para não ter que ficar passando por parâmetro)
static Arch::Cpu* global_cpu = nullptr;
```

Na função `boot()`, inicialize o `global_cpu`:
```cpp
void boot (Arch::Cpu *cpu) {
    global_cpu = cpu;
    cmd_length = 0;
    terminal_println(cpu, Terminal::Command, "SO Iniciado. Digite comandos:");
}
```

### Passo 2.2: Tratar o Teclado
Toda vez que o usuário digitar uma letra, a função `interrupt` é chamada com `interrupt == 0`. Altere a `interrupt` para lidar com isso:
```cpp
void interrupt (const InterruptCode interrupt) {
    if (interrupt == 0) { // Keyboard
        // 1. Ler o caractere que causou a interrupção lendo a porta de I/O
        char c = (char) global_cpu->read_io(IO_Port::TerminalReadTypedChar);

        // 2. Se for Enter, significa que terminou de digitar o comando
        if (terminal_is_return(c)) {
            cmd_buffer[cmd_length] = '\0'; // Fecha a string em C
            global_cpu->write_io(IO_Port::TerminalUpload, '\n'); // Pula linha na tela
            
            parse_command(cmd_buffer); // Faremos essa função a seguir!
            
            cmd_length = 0; // Reseta pro próximo comando
        } 
        // 3. Se for Backspace (apagar)
        else if (terminal_is_backspace(c)) {
            if (cmd_length > 0) {
                cmd_length--; // Esquece a última letra
                global_cpu->write_io(IO_Port::TerminalUpload, '\b'); // Apaga na tela
            }
        } 
        // 4. Tecla normal
        else {
            if (cmd_length < 255) {
                cmd_buffer[cmd_length] = c;
                cmd_length++;
                // Faz o echo do caractere na tela (para o usuário ver o que digita)
                global_cpu->write_io(IO_Port::TerminalSet, static_cast<uint16_t>(Terminal::Command));
                global_cpu->write_io(IO_Port::TerminalUpload, c);
            }
        }
    }
}
```

### Passo 2.3: Analisar e Executar o Comando
Crie uma função `parse_command` acima da `interrupt` no `os.cpp`:
```cpp
void parse_command(const char* cmd) {
    // Usar std::string_view facilita a comparação, mas continua C-like
    std::string_view command(cmd); 

    if (command == "exit") {
        terminal_println(global_cpu, Terminal::Command, "Desligando o simulador...");
        global_cpu->turn_off();
    } 
    else if (command.starts_with("load ")) {
        // Por enquanto, apenas avise na tela
        terminal_println(global_cpu, Terminal::Command, "Carregar comando recebido!");
    } 
    else if (command.empty()) {
        // Apenas deu enter vazio
    }
    else {
        terminal_println(global_cpu, Terminal::Command, "Comando desconhecido!");
    }
}
```

### Passo 2.4: Teste sua Obra de Arte!
Se você implementar essas 3 coisas, já pode ir para o terminal do Linux/Windows e rodar:
```bash
make
./simulador (ou o nome do executável gerado)
```
Tente digitar alguma coisa, veja se o Backspace funciona, digite `exit` e veja o simulador encerrar magicamente de forma limpa.

---

> [!TIP]
> Essa é a melhor forma de atacar a **Fase 1** rapidamente. Assim que isso funcionar com perfeição, podemos passar para a **Fase 2**, que é implementar a lógica do comando `load` usando a `struct Process` e pondo o código do `idle.bin` na memória.
