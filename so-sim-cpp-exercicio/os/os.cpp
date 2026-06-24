fazer a função idle

a função idle exibe uma mensagem no terminal que está executando o idle e fica 1 segundo parado e dps roda de novo
só pra saber que a função não está quebrando nada . irá rodar de novo se não tiver nenhum processo esperando na fila

se não estiver nenhum processo na fila, rodar idle

quando confirmarmos que está funcionando, poidemos mudar o timeout de 1 segundo pra uma quantidade muito menor
e retiramos a mensagem,  pois a mensagem é apenas de debug
´
device.cpp

gerenciador df ememória (carregar o processo), depois quiet tiver tudo fuincionando, fazer a parte de matar procesos


#include <stdexcept>
#include <string>
#include <string_view>

#include <cstdint>
#include <cstdlib>

#include "../config.h"
#include "../lib.h"
#include "../arch/arch.h"
#include "os.h"
#include "os-lib.h"


namespace OS {

struct Process {
	uint16_t pid;
	uint16_t regs[Config::nregs];
	uint16_t pc;
	bool alive;
	char name[64];
};

static char cmd_buffer[256];
static uint16_t cmd_length = 0;
static Arch::Cpu* global_cpu = nullptr;
static Process* current_process = nullptr;
static uint16_t next_pid = 1;

static void parse_command(const char* cmd);

void print_prompt()
{
	terminal_print_str(global_cpu, Terminal::Command, "> ");
}

void redraw_line()
{
	terminal_print_str(global_cpu, Terminal::Command, "\r> ");

	for (int i = 0; i < cmd_length; i++) {
		const char str[2] = { cmd_buffer[i], '\0' };
		terminal_print_str(global_cpu, Terminal::Command, str);
	}
}

static void load_idle()
{
	try {
		uint32_t Lib::get_file_size_words(const std::string_view fname);
		std::vector<uint16_t> buffer = Lib::load_from_disk_to_16bit_buffer("idle.bin");
		for (uint32_t i = 0; i < buffer.size(); i++)
			global_cpu->pmem_write(i, buffer[i]);
	}
	catch (const std::exception& e) {
		global_cpu->pmem_write(0, 0xE000);
		global_cpu->pmem_write(1, 0x8000);
		terminal_println(global_cpu, Terminal::Kernel, "idle.bin nao encontrado, usando fallback");
	}

	global_cpu->set_pc(0);

	for (uint8_t i = 0; i < Config::nregs; i++)
		global_cpu->set_gpr(i, 0);
}

static void load_program(const char* name)
{
	if (current_process != nullptr) {
		terminal_println(global_cpu, Terminal::Command, "Ja existe um processo em execucao");
		return;
	}

	try {
		auto buffer = Lib::load_from_disk_to_16bit_buffer(name);

		for (uint32_t i = 0; i < buffer.size(); i++)
			global_cpu->pmem_write(i, buffer[i]);

		current_process = new Process;
		current_process->pid = next_pid++;
		current_process->pc = 0;
		current_process->alive = true;

		uint32_t j = 0;
		while (name[j] && j < 63) {
			current_process->name[j] = name[j];
			j++;
		}
		current_process->name[j] = '\0';

		for (uint8_t i = 0; i < Config::nregs; i++)
			global_cpu->set_gpr(i, 0);

		global_cpu->set_pc(0);

		terminal_print(global_cpu, Terminal::Kernel, "Programa '", name, "' carregado (pid=", current_process->pid, ")\n");
	}
	catch (const std::exception& e) {
		terminal_print(global_cpu, Terminal::Command, "Erro ao carregar '", name, "'\n");
	}
}

void kill_current_process()
{
	if (current_process == nullptr) {
		terminal_println(global_cpu, Terminal::Command, "Nenhum processo em execucao");
		return;
	}

	terminal_print(global_cpu, Terminal::Kernel, "Processo '", current_process->name, "' finalizado\n");
	current_process->alive = false;
	delete current_process;
	current_process = nullptr;

	load_idle();
}

// ---------------------------------------

void boot(Arch::Cpu *cpu)
{
	global_cpu = cpu;
	cmd_length = 0;

	terminal_println(global_cpu, Terminal::Kernel, "SO inicializado");

	load_idle();

	print_prompt();
}

// ---------------------------------------

void interrupt(const InterruptCode interrupt)
{
	switch (interrupt) {
		case InterruptCode::Keyboard:
		{
			const uint16_t input = global_cpu->read_io(IO_Port::TerminalReadTypedChar);
			const char c = static_cast<char>(input);

			if (terminal_is_return(c)) {
				terminal_print_str(global_cpu, Terminal::Command, "\n");
				cmd_buffer[cmd_length] = '\0';
				parse_command(cmd_buffer);
				cmd_length = 0;
				print_prompt();
			}
			else if (terminal_is_backspace(c)) {
				if (cmd_length > 0) {
					cmd_length--;
					redraw_line();
				}
			}
			else if (cmd_length < 255) {
				cmd_buffer[cmd_length++] = c;
				global_cpu->write_io(IO_Port::TerminalSet, static_cast<uint16_t>(Terminal::Command));
				global_cpu->write_io(IO_Port::TerminalUpload, static_cast<uint16_t>(c));
			}
		}
		break;

		case InterruptCode::Timer:
		break;

		case InterruptCode::CpuException:
			terminal_println(global_cpu, Terminal::Kernel,
				"Erro de cpu: ", global_cpu->get_cpu_exception().type,
				"Endereço: ", global_cpu->get_cpu_exception().vaddr);
			if (current_process != nullptr)
				kill_current_process();
		break;

		default:
		break;
	}
}

// ---------------------------------------

static void parse_command(const char* cmd)
{
	std::string_view command(cmd);

	if (command.empty())
		return;

	if (command == "exit") {
		terminal_println(global_cpu, Terminal::Kernel, "Sistema encerrado pelo usuario.");
		global_cpu->turn_off();
	}
	else if (command.starts_with("load ")) {
		std::string_view program_name = command.substr(5);

		while (!program_name.empty() && program_name.front() == ' ')
			program_name.remove_prefix(1);

		if (program_name.empty()) {
			terminal_println(global_cpu, Terminal::Command, "usar: load <programa>");
		}
		else {
			std::string name_str(program_name);
			load_program(name_str.c_str());
		}
	}
	else if (command == "kill") {
		kill_current_process();
	}
	else {
		terminal_println(global_cpu, Terminal::Command, "Comando desconhecido: ", command);
	}
}

// ---------------------------------------

void syscall()
{
	const uint16_t syscall_num = global_cpu->get_gpr(0);

	switch (syscall_num) {
		case 0:
			kill_current_process();
		break;

		case 1:
		{
			uint16_t addr = global_cpu->get_gpr(1);
			uint16_t ch;
			while ((ch = global_cpu->pmem_read(addr)) != 0) {
				const char str[2] = { static_cast<char>(ch), '\0' };
				terminal_print_str(global_cpu, Terminal::App, str);
				addr++;
			}
		}
		break;

		case 2:
			terminal_print_str(global_cpu, Terminal::App, "\n");
		break;

		case 3:
		{
			uint16_t value = global_cpu->get_gpr(1);
			terminal_print(global_cpu, Terminal::App, value);
		}
		break;

		default:
			terminal_print(global_cpu, Terminal::Kernel, "Syscall desconhecida: ", syscall_num, "\n");
		break;
	}
}

// ---------------------------------------

} // end namespace OS
