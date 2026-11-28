// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "assembler.h"
#include "memory.h"
#include "pipeline_engine.h"
#include "terminal.h"
#include "types.h"
#include "utils.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

using namespace qtmips64;

namespace {

int failures = 0;

void check(bool condition, const std::string& message)
{
	if (!condition)
	{
		std::cerr << "FALLO: " << message << "\n";
		failures++;
	}
}

std::filesystem::path writeProgram(const std::string& name, const std::string& text)
{
	const auto path = std::filesystem::temp_directory_path() /
		("qtmips64_component_" + name + "_" +
		 std::to_string(reinterpret_cast<std::uintptr_t>(&text)) + ".s");
	std::ofstream out(path, std::ios::binary);
	out << text;
	out.close();
	return path;
}

void testMemory()
{
	Memory memory;
	check(memory.code().empty(), "Memory debe empezar con code vacío");
	check(memory.data().empty(), "Memory debe empezar con data vacío");
	check(memory.screen().empty(), "Memory debe empezar con screen vacío");

	memory.resize(0x100, 0x80);
	check(memory.code().size() == 0x100, "Memory debe dimensionar code");
	check(memory.codeStats().size() == 0x100, "Memory debe dimensionar cstat");
	check(memory.data().size() == 0x80, "Memory debe dimensionar data");
	check(memory.dataStats().size() == 0x80, "Memory debe dimensionar dstat");
	check(memory.screen().size() == static_cast<std::size_t>(GBYTES),
	      "Memory debe dimensionar screen");
	check(memory.screen()[0] == MIPS_WHITE, "screen debe inicializarse en blanco");

	memory.code()[3] = 0xaa;
	memory.codeStats()[3] = WRITTEN;
	memory.data()[5] = 0xbb;
	memory.dataStats()[5] = WRITTEN;
	memory.screen()[7] = MIPS_RED;
	memory.resetCode();
	memory.resetCodeStats();
	memory.resetData();
	memory.resetDataStats();
	memory.resetScreen();
	check(memory.code()[3] == 0, "resetCode debe limpiar code");
	check(memory.codeStats()[3] == 0, "resetCodeStats debe limpiar cstat");
	check(memory.data()[5] == 0, "resetData debe limpiar data");
	check(memory.dataStats()[5] == 0, "resetDataStats debe limpiar dstat");
	check(memory.screen()[7] == MIPS_WHITE, "resetScreen debe limpiar screen");
}

void testAssembler()
{
	Memory memory;
	memory.resize(0x100, 0x100);
	Assembler assembler(memory, 0x100, 0x100);

	const auto path = writeProgram("assemble", R"(
.data
val: .word 0x12345678
.text
    daddi r1, r0, 7
    halt
)");

	check(assembler.assemble(path) == 0, "Assembler debe aceptar un programa válido");
	check(assembler.parseError().empty(), "Assembler no debe reportar error");
	check(assembler.assembledCodeSize() == 8, "daddi + halt deben ocupar 8 bytes");
	check(pack32(&memory.data()[0]) == 0x12345678u,
	      "Assembler debe escribir la directiva .word");
	check(assembler.assembly().size() == 0x100 / 4,
	      "assembly debe dimensionarse según el código");
	check(!assembler.assembly()[0].empty(), "assembly debe describir la instrucción");
	std::filesystem::remove(path);

	const auto invalid = writeProgram("assemble_invalid", R"(
.text
    instruccion_invalida r1, r2, r3
)");
	check(assembler.assemble(invalid) == 2,
	      "Assembler debe fallar en la primera pasada ante una instrucción inválida");
	check(!assembler.parseError().empty(), "Assembler debe reportar el error de sintaxis");
	std::filesystem::remove(invalid);

	check(assembler.assemble(std::filesystem::path("/no/existe/archivo.s")) == 1,
	      "Assembler debe fallar si el archivo no existe");
}

void testTerminal()
{
	Terminal terminal;
	processor cpu{};

	cpu.mm[0] = 1;
	storeRaw<WORD64>(&cpu.mm[8], static_cast<WORD64>(42));
	check(terminal.update(cpu) == 0, "Terminal::update de impresión no debe esperar entrada");
	check(cpu.Terminal == "42\n", "Terminal debe imprimir un entero");

	cpu.mm[0] = 6;
	terminal.update(cpu);
	check(cpu.Terminal.empty(), "Terminal debe limpiar el texto");

	cpu.mm[0] = 8;
	check(terminal.update(cpu) == 1, "Terminal debe indicar espera de teclado");
	check(cpu.keyboard == 1, "Terminal debe activar modo teclado 1");

	check(!terminal.inputChar(cpu, '1', false).consumed, "el primer dígito no consume la entrada");
	check(!terminal.inputChar(cpu, '2', false).consumed, "el segundo dígito no consume la entrada");
	check(!terminal.inputChar(cpu, '3', false).consumed, "el tercer dígito no consume la entrada");
	const auto result = terminal.inputChar(cpu, 13, false);
	check(result.consumed, "Enter debe consumir la entrada");
	check(cpu.mm[8] == 123, "Terminal debe convertir la línea a número");
	check(cpu.keyboard == 0, "Terminal debe desactivar el modo teclado");

	cpu.keyboard = 2;
	const auto key = terminal.inputChar(cpu, 'A', true);
	check(key.consumed && key.resume, "teclado 2 debe consumir y devolver resume");

	cpu.Terminal = "ab\ncde";
	terminal.refreshMetrics(cpu);
	check(cpu.nlines == 1 && cpu.ncols == 3, "refreshMetrics debe recalcular líneas y columnas");
}

void testPipelineEngine()
{
	processor cpu{};
	pipeline pipe{};
	init_processor(&cpu, 0x100, 0x100);
	init_pipeline(&pipe, 4, 7, 24);

	std::vector<BYTE> code(0x100, 0);
	std::vector<BYTE> cstat(0x100, 0);
	std::vector<BYTE> data(0x100, 0);
	std::vector<BYTE> dstat(0x100, 0);
	std::vector<WORD32> screen(GBYTES, MIPS_WHITE);
	cpu.code = code;
	cpu.cstat = cstat;
	cpu.data = data;
	cpu.dstat = dstat;
	cpu.screen = screen;

	PipelineEngine engine(cpu, pipe);
	PipelineConfig config;
	config.forwarding = false;
	config.delay_slot = true;
	config.branch_target_buffer = true;
	engine.configure(config);
	check(!engine.config().forwarding, "PipelineEngine debe guardar forwarding");
	check(engine.config().delay_slot, "PipelineEngine debe guardar delay_slot");
	check(engine.config().branch_target_buffer, "PipelineEngine debe guardar BTB");

	RESULT result{};
	check(engine.tick(result) == OK, "el primer tick sobre memoria en cero debe ser válido");
}

} // namespace

int main()
{
	testMemory();
	testAssembler();
	testTerminal();
	testPipelineEngine();

	if (failures != 0)
	{
		std::cerr << failures << " prueba(s) fallaron.\n";
		return 1;
	}

	std::cout << "Todas las pruebas de componentes pasaron.\n";
	return 0;
}
