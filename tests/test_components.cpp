// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "assembler.h"
#include "event_log.h"
#include "history.h"
#include "lexer.h"
#include "machine.h"
#include "memory.h"
#include "packing.h"
#include "parser.h"
#include "pipeline_engine.h"
#include "syntax.h"
#include "register_names.h"
#include "simulation_stats.h"
#include "terminal.h"
#include "types.h"

#include <algorithm>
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

void testMachineLifecycle()
{
	processor cpu{};
	cpu.PC = 4;
	cpu.status = ProcessorStatus::Halted;
	cpu.fp_cc = true;
	cpu.rreg[1].val = cpu.wreg[1].val = 7;
	cpu.rreg[1].source = cpu.wreg[1].source = RegisterSource::Mem;

	cpu.reset();
	check(cpu.PC == 0 && cpu.status == ProcessorStatus::Running && !cpu.fp_cc,
	      "processor::reset debe restaurar PC, estado y fp_cc");
	check(cpu.rreg[1].val == 0 && cpu.wreg[1].val == 0 &&
	      cpu.rreg[1].source == RegisterSource::Register &&
	      cpu.wreg[1].source == RegisterSource::Register,
	      "processor::reset debe limpiar registros");

	pipeline pipe{};
	pipe.reset(3, 5, 10);
	check(pipe.ADD_LATENCY == 3 && pipe.MUL_LATENCY == 5 &&
	      pipe.DIV_LATENCY == 10 && pipe.active && !pipe.halting,
	      "pipeline::reset debe restaurar latencias y estado");

	Memory memory;
	memory.resize(0x40, 0x20, cpu);
	check(cpu.code.size() == 0x40 && cpu.cstat.size() == 0x40 &&
	      cpu.data.size() == 0x20 && cpu.dstat.size() == 0x20,
	      "Memory::resize con processor debe enlazar todos los spans");
}

void testPackingAndParser()
{
	BYTE bytes[8]{};
	unpack32(0x12345678u, bytes);
	check(pack32(bytes) == 0x12345678u, "pack32/unpack32 deben ser inversos");

	unpack(0x0123456789abcdefull, bytes);
	check(pack(bytes) == 0x0123456789abcdefull,
	      "pack/unpack deben ser inversos");

	check(bits(0x400) == 10, "bits debe calcular la cantidad de bits");
	check(in_range(0xffffu, 0xffffu) && !in_range(0x10000u, 0xffffu),
	      "in_range debe validar el ancho del valor");
	check(strtoint64("0x10", nullptr, 0) == 16,
	      "strtoint64 debe interpretar hexadecimal");
	check(alignment(3, 4) == 4, "alignment debe redondear al siguiente múltiplo");

	char buffer[10]{};
	registerName(1, buffer, false);
	check(std::string(buffer) == "$at=  ",
	      "registerName debe usar el nombre convencional");
	registerName(1, buffer, true);
	check(std::string(buffer) == "R1=  ",
	      "registerName debe usar el número cuando se solicita");

	registerName(2, buffer, false);
	check(std::string(buffer) == "$v0=  ",
	      "registerName debe mantener nombres convencionales para v0");
	registerName(4, buffer, false);
	check(std::string(buffer) == "$a0=  ",
	      "registerName debe mantener nombres convencionales para a0");
	registerName(29, buffer, false);
	check(std::string(buffer) == "$sp=  ",
	      "registerName debe mantener nombres convencionales para sp");
}

void testMachine()
{
	Machine machine;
	check(machine.codeSize() == 0x400 && machine.dataSize() == 0x400,
	      "Machine debe exponer la arquitectura por defecto");
	check(machine.cpu().code.size() == machine.codeSize() &&
	      machine.cpu().data.size() == machine.dataSize(),
	      "Machine debe enlazar la memoria al processor");

	machine.setArchitecture(9, 8, 3, 5, 10);
	check(machine.codeSize() == 512 && machine.dataSize() == 256 &&
	      machine.addLatency() == 3 && machine.mulLatency() == 5 &&
	      machine.divLatency() == 10,
	      "Machine::setArchitecture debe actualizar la configuración");
	check(machine.cpu().code.size() == 512 && machine.cpu().data.size() == 256,
	      "Machine::setArchitecture debe redimensionar y enlazar memoria");

	machine.setForwarding(false);
	machine.setDelaySlot(true);
	machine.setBranchTargetBuffer(true);
	check(!machine.forwarding() && machine.delaySlot() &&
	      machine.branchTargetBuffer(),
	      "Machine debe conservar la configuración del pipeline");

	machine.cpu().PC = 8;
	machine.cpu().rreg[1].val = 9;
	machine.reset();
	check(machine.cpu().PC == 0 && machine.cpu().rreg[1].val == 0,
	      "Machine::reset debe reiniciar CPU y pipeline");
}

void testAssembler()
{
	Memory memory;
	memory.resize(0x100, 0x100);
	Assembler assembler(memory, 0x100, 0x100);

	const std::string source = R"(
.data
val: .word 0x12345678
.text
    daddi r1, r0, 7
    halt
)";
	const auto path = writeProgram("assemble", source);

	check(assembler.assemble(path) == LoadResult::Success, "Assembler debe aceptar un programa válido");
	check(assembler.parseError().empty(), "Assembler no debe reportar error");
	check(assembler.assembledCodeSize() == 8, "daddi + halt deben ocupar 8 bytes");
	check(pack32(&memory.data()[0]) == 0x12345678u,
	      "Assembler debe escribir la directiva .word");
	check(assembler.assembly().size() == 0x100 / 4,
	      "assembly debe dimensionarse según el código");
	check(!assembler.assembly()[0].empty(), "assembly debe describir la instrucción");

	Memory memory2;
	memory2.resize(0x100, 0x100);
	Assembler assembler2(memory2, 0x100, 0x100);
	const auto parsed = parseProgram(source);
	check(parsed.diagnostics.empty(), "el parser debe aceptar el programa de ensamblado");
	check(validateProgram(parsed.program).empty(), "el validador debe aceptar el programa de ensamblado");
	check(assembler2.assembleProgram(parsed.program) == LoadResult::Success,
	      "assembleProgram debe aceptar el AST del programa");
	check(std::equal(memory2.code().begin(), memory2.code().end(), memory.code().begin()),
	      "assembleProgram debe generar el mismo código");
	check(std::equal(memory2.data().begin(), memory2.data().end(), memory.data().begin()),
	      "assembleProgram debe generar los mismos datos");
	std::filesystem::remove(path);

	const auto invalid = writeProgram("assemble_invalid", R"(
.text
    instruccion_invalida r1, r2, r3
)");
	check(assembler.assemble(invalid) == LoadResult::FirstPassError,
	      "Assembler debe fallar en la primera pasada ante una instrucción inválida");
	check(!assembler.parseError().empty(), "Assembler debe reportar el error de sintaxis");
	std::filesystem::remove(invalid);

	check(assembler.assemble(std::filesystem::path("/no/existe/archivo.s")) == LoadResult::CannotOpen,
	      "Assembler debe fallar si el archivo no existe");
}

void testTerminal()
{
	Memory memory;
	memory.resize(0x100, 0x100);
	Terminal terminal(memory);
	auto mmio = terminal.mmio();

	mmio[0] = 1;
	storeRaw<WORD64>(&mmio[8], static_cast<WORD64>(42));
	check(terminal.update() == 0, "Terminal::update de impresión no debe esperar entrada");
	check(terminal.text() == "42\n", "Terminal debe imprimir un entero");

	mmio[0] = 6;
	terminal.update();
	check(terminal.text().empty(), "Terminal debe limpiar el texto");

	mmio[0] = 8;
	check(terminal.update() == 1, "Terminal debe indicar espera de teclado");
	check(terminal.keyboard() == 1, "Terminal debe activar modo teclado 1");

	check(!terminal.inputChar('1', false).consumed, "el primer dígito no consume la entrada");
	check(!terminal.inputChar('2', false).consumed, "el segundo dígito no consume la entrada");
	check(!terminal.inputChar('3', false).consumed, "el tercer dígito no consume la entrada");
	const auto result = terminal.inputChar(13, false);
	check(result.consumed, "Enter debe consumir la entrada");
	check(mmio[8] == 123, "Terminal debe convertir la línea a número");
	check(terminal.keyboard() == 0, "Terminal debe desactivar el modo teclado");

	mmio[0] = 9;
	check(terminal.update() == 1, "Terminal debe indicar espera de teclado 2");
	const auto key = terminal.inputChar('A', true);
	check(key.consumed && key.resume, "teclado 2 debe consumir y devolver resume");

	mmio[0] = 6;
	terminal.update();
	const char message[] = "ab\ncde";
	auto data = memory.data();
	for (std::size_t i = 0; i < sizeof(message); ++i)
		data[i] = static_cast<BYTE>(message[i]);
	mmio[0] = 4;
	storeRaw<WORD64>(&mmio[8], static_cast<WORD64>(0));
	terminal.update();
	check(terminal.text() == "ab\ncde", "Terminal debe imprimir una cadena de memoria");
	check(terminal.nlines() == 1 && terminal.ncols() == 3,
	      "refreshMetrics debe recalcular líneas y columnas");

	mmio[0] = 5;
	storeRaw<WORD64>(&mmio[8],
	                 (static_cast<WORD64>(2) << 40) |
	                 (static_cast<WORD64>(3) << 32) | 0x00ff0000u);
	terminal.update();
	check(terminal.drawit(), "Terminal debe activar el modo gráfico");
	check(terminal.screen()[GSXY * 3 + 2] == 0x00ff0000,
	      "Terminal debe escribir el píxel en la pantalla de Memory");

	mmio[0] = 7;
	terminal.update();
	check(!terminal.drawit(), "Terminal debe desactivar el modo gráfico");
	check(terminal.screen()[GSXY * 3 + 2] == MIPS_WHITE,
	      "Terminal debe limpiar la pantalla");

	terminal.reset();
	check(terminal.text().empty() && terminal.keyboard() == 0 &&
	      !terminal.drawit() && mmio[0] == 0,
	      "reset debe limpiar el estado del terminal");
}

void testSimulationStats()
{
	SimulationStats stats;
	check(stats.cycles == 0 && stats.instructions == 0 &&
	      stats.raw_stalls == 0 && stats.structural_stalls == 0,
	      "SimulationStats debe empezar en cero");

	stats.cycles = 7;
	stats.countInstruction();
	stats.countLoad();
	stats.countLoad();
	stats.countStore();
	stats.countBranchTakenStall();
	stats.countBranchMispredictionStall();
	stats.countStructuralStall();
	check(stats.countDataHazard(PipelineStatus::Raw), "countDataHazard debe reconocer RAW");
	check(stats.countDataHazard(PipelineStatus::Waw), "countDataHazard debe reconocer WAW");
	check(stats.countDataHazard(PipelineStatus::War), "countDataHazard debe reconocer WAR");
	check(!stats.countDataHazard(PipelineStatus::Stalled),
	      "countDataHazard no debe contar un STALLED genérico");

	check(stats.cycles == 7, "SimulationStats debe conservar los ciclos");
	check(stats.instructions == 1, "SimulationStats debe contar instrucciones");
	check(stats.loads == 2 && stats.stores == 1,
	      "SimulationStats debe contar loads y stores");
	check(stats.raw_stalls == 1 && stats.waw_stalls == 1 &&
	      stats.war_stalls == 1 && stats.structural_stalls == 1,
	      "SimulationStats debe acumular atascos por tipo");
	check(stats.branch_taken_stalls == 1 &&
	      stats.branch_misprediction_stalls == 1,
	      "SimulationStats debe contar atascos de branch");

	stats.reset();
	check(stats.cycles == 0 && stats.instructions == 0 && stats.loads == 0 &&
	      stats.stores == 0 && stats.raw_stalls == 0 && stats.waw_stalls == 0 &&
	      stats.war_stalls == 0 && stats.structural_stalls == 0 &&
	      stats.branch_taken_stalls == 0 &&
	      stats.branch_misprediction_stalls == 0,
	      "reset debe limpiar todos los contadores");
}

void testHistory()
{
	History history;
	check(history.entries() == 1, "History debe empezar con una entrada");
	check(history[0].IR == 0 && history[0].status[0].stage == Stage::Fetch,
	      "History debe sembrar la primera entrada en IF");

	processor cpu{};
	pipeline pipe{};
	pipe.reset(4, 7, 24);
	pipe.active = true;
	pipe.if_id.active = true;
	pipe.if_id.IR = 0;

	RESULT result{};
	result.ID = PipelineStatus::Ok;
	result.WB = PipelineStatus::Ok;

	history.update(pipe, cpu, result, 1);
	check(history.entries() == 2, "update debe agregar una entrada nueva");
	check(history[0].status[1].stage == Stage::Decode,
	      "la primera instrucción debe avanzar de IF a ID");
	check(history[1].IR == 0 && history[1].start_cycle == 1,
	      "la entrada nueva debe registrar el PC y el ciclo");

	cpu.PC = 4;
	RESULT stalled{};
	stalled.EX = PipelineStatus::Stalled;
	const RESULT normalized = normalizeForHistory(pipe, stalled);
	check(normalized.EX == PipelineStatus::Structural,
	      "normalizeForHistory debe convertir STALLED en STRUCTURAL");
	check(stalled.EX == PipelineStatus::Stalled,
	      "normalizeForHistory no debe modificar el resultado original");
	history.update(pipe, cpu, stalled, 2);
	check(stalled.EX == PipelineStatus::Stalled,
	      "History::update no debe modificar el resultado original");
	check(history.entries() == 3, "update debe seguir agregando entradas");

	RESULT rawResult{};
	rawResult.MEM = PipelineStatus::Raw;
	rawResult.EX = PipelineStatus::Stalled;
	check(normalizeForHistory(pipe, rawResult).EX == PipelineStatus::Stalled,
	      "normalizeForHistory debe preservar STALLED cuando MEM es RAW");

	history.reset();
	check(history.entries() == 1, "reset debe volver a una sola entrada");
	check(history[0].IR == 0 && history[0].status[0].stage == Stage::Fetch,
	      "reset debe restaurar la entrada inicial");
}

void testPipelineEngine()
{
	Memory memory;
	processor cpu{};
	pipeline pipe{};
	cpu.reset();
	memory.resize(0x100, 0x100, cpu);
	pipe.reset(4, 7, 24);

	Terminal terminal(memory);

	PipelineEngine engine(cpu, pipe, terminal);
	PipelineConfig config;
	config.forwarding = false;
	config.delay_slot = true;
	config.branch_target_buffer = true;
	engine.configure(config);
	check(!engine.config().forwarding, "PipelineEngine debe guardar forwarding");
	check(engine.config().delay_slot, "PipelineEngine debe guardar delay_slot");
	check(engine.config().branch_target_buffer, "PipelineEngine debe guardar BTB");

	RESULT result{};
	check(engine.tick(result) == PipelineStatus::Ok, "el primer tick sobre memoria en cero debe ser válido");
}

void testLexer()
{
	const auto tokens = tokenize(".text\n"
	                             "loop:\n"
	                             "    daddi $a0, $0, -7   # comentario\n"
	                             "    j loop\n");
	check(!tokens.empty(), "el lexer debe producir tokens");
	check(tokens[0].kind == TokenKind::Directive && tokens[0].text == ".text",
	      "el lexer debe reconocer .text");
	check(tokens[0].location.line == 1 && tokens[0].location.column == 1,
	      "la directiva debe estar en línea 1, columna 1");
	check(tokens[1].kind == TokenKind::EndOfLine, "debe haber fin de línea");

	check(tokens[2].kind == TokenKind::Identifier && tokens[2].text == "loop",
	      "el lexer debe reconocer la etiqueta");
	check(tokens[3].kind == TokenKind::Colon, "la etiqueta debe ir seguida de ':'");

	check(tokens[5].kind == TokenKind::Identifier && tokens[5].text == "daddi",
	      "el lexer debe reconocer el mnemónico");
	check(tokens[6].kind == TokenKind::Register && tokens[6].reg == 4,
	      "el lexer debe reconocer $a0 como registro 4");
	check(tokens[8].kind == TokenKind::Register && tokens[8].reg == 0,
	      "el lexer debe reconocer $0 como registro 0");
	check(tokens[10].kind == TokenKind::Number && tokens[10].value == static_cast<WORD64>(-7),
	      "el lexer debe reconocer el inmediato negativo");
	check(tokens[11].kind == TokenKind::Comment && tokens[11].text.find("comentario") != std::string::npos,
	      "el lexer debe reconocer el comentario");
	check(tokens[12].kind == TokenKind::EndOfLine, "debe cerrar la línea del comentario");
	check(tokens[13].kind == TokenKind::Identifier && tokens[13].text == "j",
	      "el lexer debe reconocer el salto");
	check(tokens[14].kind == TokenKind::Identifier && tokens[14].text == "loop",
	      "el lexer debe reconocer la etiqueta destino");
	check(tokens.back().kind == TokenKind::EndOfFile, "el lexer debe terminar con EOF");

	const auto registers = tokenize("$zero $at $v1 $t9 $s7 $k1 $gp $sp $fp $ra f0 f31 r1");
	check(registers[0].kind == TokenKind::Register && registers[0].reg == 0,
	      "$zero debe ser registro 0");
	check(registers[1].reg == 1 && registers[2].reg == 3 && registers[3].reg == 25,
	      "deben reconocerse registros con nombre");
	check(registers[4].reg == 23 && registers[5].reg == 27,
	      "deben reconocerse s7 y k1");
	check(registers[6].reg == 28 && registers[7].reg == 29 &&
	      registers[8].reg == 30 && registers[9].reg == 31,
	      "deben reconocerse gp, sp, fp y ra");
	check(registers[10].kind == TokenKind::FloatRegister && registers[10].reg == 0,
	      "f0 debe ser registro flotante 0");
	check(registers[11].kind == TokenKind::FloatRegister && registers[11].reg == 31,
	      "f31 debe ser registro flotante 31");
	check(registers[12].kind == TokenKind::Register && registers[12].reg == 1,
	      "r1 debe ser registro entero 1");

	const auto floating = tokenize(".double 1.5, -2.25\n");
	check(floating[1].kind == TokenKind::Floating && floating[1].floating == 1.5,
	      "el lexer debe reconocer 1.5 como flotante");
	check(floating[3].kind == TokenKind::Floating && floating[3].floating == -2.25,
	      "el lexer debe reconocer -2.25 como flotante");
}

void testRegisterValidation()
{
	auto parseRegister = [](const char* text) {
		const char* ptr = text;
		return getreg(ptr);
	};

	check(parseRegister("$0") == 0 && parseRegister("$31") == 31,
	      "los registros numéricos con $ deben ser válidos");
	check(parseRegister("r0") == 0 && parseRegister("R31") == 31,
	      "r0 y R31 deben ser válidos");
	check(parseRegister("$zero") == 0 && parseRegister("$at") == 1 &&
	      parseRegister("$v1") == 3 && parseRegister("$a3") == 7 &&
	      parseRegister("$t9") == 25 && parseRegister("$s7") == 23 &&
	      parseRegister("$k1") == 27 && parseRegister("$gp") == 28 &&
	      parseRegister("$sp") == 29 && parseRegister("$fp") == 30 &&
	      parseRegister("$ra") == 31,
	      "los pseudo-nombres válidos deben resolverse al registro correcto");

	check(parseRegister("$j0") == -1, "$j0 no es un registro válido");
	check(parseRegister("$j5") == -1, "$j5 no es un registro válido");
	check(parseRegister("$S0") == -1,
	      "los pseudo-nombres en mayúsculas deben rechazarse");
	check(parseRegister("$") == -1, "un $ solo debe rechazarse");
	check(parseRegister("$s") == -1, "$s sin número debe rechazarse");
	check(parseRegister("$s8") == -1, "$s8 está fuera de rango");
	check(parseRegister("$r1") == -1, "$r1 no es una forma válida");
	check(parseRegister("$32") == -1, "$32 está fuera de rango");
	check(parseRegister("$zero0") == -1,
	      "un nombre con caracteres extra debe rechazarse");
	check(parseRegister("r32") == -1, "r32 está fuera de rango");

	const auto tokens = tokenize("$j0 $S0 $ $s8");
	check(tokens[0].kind == TokenKind::InvalidRegister &&
	      tokens[0].text == "$j0",
	      "el lexer debe marcar $j0 como registro inválido");
	check(tokens[1].kind == TokenKind::InvalidRegister &&
	      tokens[1].text == "$S0",
	      "el lexer debe marcar $S0 como registro inválido");
	check(tokens[2].kind == TokenKind::InvalidRegister &&
	      tokens[2].text == "$",
	      "el lexer debe marcar $ solo como registro inválido");
	check(tokens[3].kind == TokenKind::InvalidRegister &&
	      tokens[3].text == "$s8",
	      "el lexer debe marcar $s8 como registro inválido");

	const auto registerDiagnostics = validateSource("daddi $j0, $0, 10\n");
	check(!registerDiagnostics.empty() &&
	      registerDiagnostics[0].message.find("invalid register") != std::string::npos,
	      "el parser debe reportar el registro inválido");

	const auto memoryDiagnostics = validateSource("ld r1, 0($S0)\n");
	check(!memoryDiagnostics.empty() &&
	      memoryDiagnostics[0].message.find("invalid register") != std::string::npos,
	      "el parser debe reportar un registro inválido como base de memoria");
}

void testSyntax()
{
	const auto parsed = parseProgram(R"(
.data
mensaje: .asciiz "hola"
.text
main:
    daddi $a0, $0, -7
    j main
)");
	check(parsed.diagnostics.empty(), "el parser no debe reportar errores en un programa válido");
	check(parsed.program.lines.size() == 8, "el parser debe conservar una entrada por línea");
	check(parsed.program.lines[2].directive.has_value(),
	      "la línea 3 debe tener una directiva");
	check(parsed.program.lines[2].label == "mensaje",
	      "la línea 3 debe tener la etiqueta mensaje");
	check(parsed.program.lines[2].directive->name == ".asciiz",
	      "la directiva debe ser .asciiz");
	check(parsed.program.lines[2].directive->operands.size() == 1 &&
	      parsed.program.lines[2].directive->operands[0].kind == OperandKind::String &&
	      parsed.program.lines[2].directive->operands[0].text == "hola",
	      "el string de .asciiz debe parsearse como operando");

	const auto& instruction = parsed.program.lines[5].instruction;
	check(instruction.has_value() && instruction->mnemonic == "daddi",
	      "la línea 6 debe ser daddi");
	check(instruction->operands.size() == 3, "daddi debe tener tres operandos");
	check(instruction->operands[0].kind == OperandKind::Register &&
	      instruction->operands[0].reg == 4,
	      "el primer operando debe ser $a0");
	check(instruction->operands[1].kind == OperandKind::Register &&
	      instruction->operands[1].reg == 0,
	      "el segundo operando debe ser $0");
	check(instruction->operands[2].kind == OperandKind::Immediate &&
	      instruction->operands[2].value == static_cast<WORD64>(-7),
	      "el tercer operando debe ser el inmediato -7");

	const auto& jump = parsed.program.lines[6].instruction;
	check(jump.has_value() && jump->mnemonic == "j" &&
	      jump->operands.size() == 1 &&
	      jump->operands[0].kind == OperandKind::Symbol &&
	      jump->operands[0].text == "main",
	      "el destino de j debe ser un símbolo");

	const auto memory = parseProgram("lw r1, 8(r3)\nsw r4, (r3)\n");
	check(memory.diagnostics.empty(), "los operandos de memoria no deben generar errores");
	check(memory.program.lines[0].instruction->operands.size() == 2,
	      "lw debe tener dos operandos");
	const auto& loadOperand = memory.program.lines[0].instruction->operands[1];
	check(loadOperand.kind == OperandKind::Memory &&
	      loadOperand.value == 8 && loadOperand.reg == 3,
	      "8(r3) debe parsearse como memoria");
	const auto& storeOperand = memory.program.lines[1].instruction->operands[1];
	check(storeOperand.kind == OperandKind::Memory &&
	      storeOperand.value == 0 && storeOperand.reg == 3,
	      "(r3) debe parsearse como memoria con desplazamiento 0");

	const auto invalid = parseProgram("@\n");
	check(!invalid.diagnostics.empty(),
	      "un token inválido debe generar un diagnóstico");

	const auto valid = parseProgram("daddi $a0, $0, -7\nj etiqueta\n");
	check(validateProgram(valid.program).empty(),
	      "el validador no debe rechazar un programa válido");

	const auto badOperand = parseProgram("daddi $a0, $0, $0\n");
	const auto badOperandDiagnostics = validateProgram(badOperand.program);
	check(badOperandDiagnostics.size() == 1,
	      "daddi con registro como tercer operando debe generar un diagnóstico");
	check(badOperandDiagnostics[0].location.line == 1 &&
	      badOperandDiagnostics[0].location.column == 16,
	      "el diagnóstico debe apuntar al tercer operando");
	check(badOperandDiagnostics[0].message.find("immediate") != std::string::npos,
	      "el mensaje debe indicar que se esperaba un inmediato");

	const auto unknown = parseProgram("instruccion_inexistente r1, r2, r3\n");
	const auto unknownDiagnostics = validateProgram(unknown.program);
	check(unknownDiagnostics.size() == 1 &&
	      unknownDiagnostics[0].message.find("unknown") != std::string::npos,
	      "el validador debe rechazar instrucciones desconocidas");

	const auto badDirective = parseProgram(".asciiz 7\n");
	const auto directiveDiagnostics = validateProgram(badDirective.program);
	check(directiveDiagnostics.size() == 1 &&
	      directiveDiagnostics[0].message.find("string") != std::string::npos,
	      ".asciiz debe exigir una cadena");

	const auto sourceDiagnostics = validateSource("daddi $a0, $0, $0\n");
	check(sourceDiagnostics.size() == 1 &&
	      sourceDiagnostics[0].location.line == 1,
	      "validateSource debe combinar parseo y validación");
	check(validateSource("daddi $a0, $0, -7\n").empty(),
	      "validateSource debe aceptar un programa válido");
	check(validateSource(".double 1.5, -2.25\n").empty(),
	      "validateSource debe aceptar valores .double");

	const auto localLabel = parseProgram(".loop: daddi $a0, $0, 1\n");
	check(localLabel.diagnostics.empty() &&
	      localLabel.program.lines[0].label == ".loop" &&
	      localLabel.program.lines[0].instruction.has_value(),
	      "el parser debe aceptar una etiqueta local con punto");
	check(validateProgram(localLabel.program).empty(),
	      "una etiqueta local no debe generar errores");

	const auto repeatedLocal = parseProgram(
		"uno:\n.loop:\n    nop\ndos:\n.loop:\n    nop\n");
	check(validateProgram(repeatedLocal.program).empty(),
	      "las etiquetas locales repetidas no deben dar error");

	const auto duplicateGlobal = parseProgram(
		"loop:\n    nop\nloop:\n    nop\n");
	const auto duplicateDiagnostics = validateProgram(duplicateGlobal.program);
	check(duplicateDiagnostics.size() == 1 &&
	      duplicateDiagnostics[0].message.find("duplicate") != std::string::npos,
	      "una etiqueta global repetida debe dar error");

	const auto globalDirective = parseProgram(".global main\n.text\nmain:\n    halt\n");
	check(globalDirective.diagnostics.empty() &&
	      validateProgram(globalDirective.program).empty(),
	      ".global debe aceptar un símbolo");
}

void testEventLog()
{
	EventLog log;
	check(log.empty(), "EventLog debe empezar vacío");
	log.add(3, SimulationEvent{SimulationEventKind::DataHazard,
	                           PipelineUnit::Id, PipelineStatus::Raw, 4});
	log.add(5, SimulationEvent{SimulationEventKind::BranchTakenStall});
	check(log.size() == 2, "EventLog debe acumular eventos");
	check(log.entries()[0].cycle == 3 && log.entries()[0].event.reg == 4,
	      "EventLog debe conservar ciclo y datos del evento");
	log.truncateAfter(3);
	check(log.size() == 1 && log.entries()[0].cycle == 3,
	      "truncateAfter debe descartar eventos posteriores");
	log.reset();
	check(log.empty(), "reset debe vaciar el EventLog");

	for (int i = 0; i < 5005; ++i)
		log.add(static_cast<unsigned>(i), SimulationEvent{});
	check(log.size() == EventLog::MaxEntries,
	      "EventLog debe respetar el límite de entradas");
	check(log.entries().front().cycle == 5,
	      "EventLog debe descartar los eventos más viejos");
}

}

int main()
{
	testMemory();
	testMachineLifecycle();
	testMachine();
	testPackingAndParser();
	testLexer();
	testRegisterValidation();
	testEventLog();
	testSyntax();
	testAssembler();
	testTerminal();
	testSimulationStats();
	testHistory();
	testPipelineEngine();

	if (failures != 0)
	{
		std::cerr << failures << " prueba(s) fallaron.\n";
		return 1;
	}

	std::cout << "Todas las pruebas de componentes pasaron.\n";
	return 0;
}
