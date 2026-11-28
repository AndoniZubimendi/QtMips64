// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "history.h"
#include "simulator.h"
#include "utils.h"

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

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
		("qtmips64_test_" + name + "_" +
		 std::to_string(reinterpret_cast<std::uintptr_t>(&text)) + ".s");
	std::ofstream out(path, std::ios::binary);
	out << text;
	out.close();
	return path;
}

void runToHalt(Simulator& sim, int maxCycles = 100000)
{
	for (int i = 0; i < maxCycles && !sim.halted(); ++i)
	{
		const int status = sim.step(false);
		if (status == WAITING_FOR_INPUT) break;
	}
}

void testArithmetic()
{
	Simulator sim;
	const auto path = writeProgram("aritmetica", R"(
.data
val: .word 7
.text
    ld r1, val(r0)
    daddi r2, r0, 5
    dadd r3, r1, r2
    sd r3, val(r0)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa aritmético: " + error);
	check(pack(&sim.cpu().data[0]) == 7, "dato inicial .word");
	runToHalt(sim);
	check(sim.halted(), "el programa aritmético debe terminar");
	check(sim.cpu().rreg[1].val == 7, "r1 debe valer 7");
	check(sim.cpu().rreg[2].val == 5, "r2 debe valer 5");
	check(sim.cpu().rreg[3].val == 12, "r3 debe valer 12");
	check(pack(&sim.cpu().data[0]) == 12, "sd debe escribir 12 en memoria");
	check(sim.stats().cycles > 0 && sim.stats().instructions > 0, "deben contarse ciclos e instrucciones");
	std::filesystem::remove(path);
}

void testBranchLoop()
{
	Simulator sim;
	const auto path = writeProgram("bucle", R"(
.data
n: .word 5
.text
    ld r1, n(r0)
    daddi r2, r0, 0
loop:
    beq r1, r0, done
    dadd r2, r2, r1
    daddi r1, r1, -1
    j loop
done:
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa de bucle: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa de bucle debe terminar");
	check(sim.cpu().rreg[1].val == 0, "el contador debe quedar en cero");
	check(sim.cpu().rreg[2].val == 15, "la suma 5+4+3+2+1 debe ser 15");
	std::filesystem::remove(path);
}

void testIo()
{
	Simulator sim;
	const auto path = writeProgram("io", R"(
.text
    lui r3, 1
    daddi r1, r0, 123
    sd r1, 8(r3)
    daddi r2, r0, 2
    sw r2, 0(r3)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa de E/S: " + error);
	runToHalt(sim);
	check(sim.terminal().text() == "123\n",
	      "la salida del terminal debe ser '123\\n', obtenida: " + sim.terminal().text());
	std::filesystem::remove(path);
}


void testDataDirectives()
{
	Simulator sim;
	const auto path = writeProgram("datos", R"(
.data
msg: .asciiz "ABC"
val: .word 0x1234
dbl: .double 2.5
bytes: .byte 1, 2, 255
.text
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga de directivas de datos: " + error);
	check(sim.cpu().data[0] == 'A' && sim.cpu().data[1] == 'B' &&
	      sim.cpu().data[2] == 'C' && sim.cpu().data[3] == 0,
	      ".asciiz debe escribir la cadena y el terminador");
	check(pack32(&sim.cpu().data[8]) == 0x1234, ".word debe escribir 0x1234");
	DOUBLE64 number;
	number.u = pack(&sim.cpu().data[16]);
	check(number.d == 2.5, ".double debe escribir 2.5");
	check(sim.cpu().data[24] == 1 && sim.cpu().data[25] == 2 &&
	      sim.cpu().data[26] == 255, ".byte debe escribir sus valores");
	check(sim.cpu().dstat[0] == WRITTEN, "la memoria de datos debe marcarse como escrita");
	std::filesystem::remove(path);
}

void testFloatingPoint()
{
	Simulator sim;
	const auto path = writeProgram("fp", R"(
.data
a: .double 1.5
b: .double 2.25
.text
    l.d f0, a(r0)
    l.d f2, b(r0)
    add.d f4, f0, f2
    s.d f4, a(r0)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa de punto flotante: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa de punto flotante debe terminar");
	DOUBLE64 result;
	result.u = pack(&sim.cpu().data[0]);
	check(result.d == 3.75, "1.5 + 2.25 debe dar 3.75");
	std::filesystem::remove(path);
}

void testCrlfAndBom()
{
	Simulator sim;
	std::string source = "\xEF\xBB\xBF.data\r\nn: .word 3\r\n.text\r\n"
		"    ld r1, n(r0)\r\n"
		"    daddi r1, r1, 2\r\n"
		"    halt\r\n";
	const auto path = writeProgram("crlf", source);
	std::string error;
	check(sim.loadFile(path, &error) == 0, "archivo CRLF con BOM: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa CRLF debe terminar");
	check(sim.cpu().rreg[1].val == 5, "el programa CRLF debe calcular 5");
	std::filesystem::remove(path);
}

void testArchitectureAndReset()
{
	Simulator sim;
	sim.setArchitecture(9, 8, 3, 5, 12);
	check(sim.codeSize() == 512, "CODESIZE debe ser 2^9");
	check(sim.dataSize() == 256, "DATASIZE debe ser 2^8");
	check(sim.addLatency() == 3 && sim.mulLatency() == 5 &&
	      sim.divLatency() == 12, "las latencias deben actualizarse");
	check(sim.forwarding() && !sim.delaySlot() && !sim.branchTargetBuffer(),
	      "la arquitectura debe volver a los valores por defecto");

	const auto path = writeProgram("reset", R"(
.data
val: .word 7
.text
    ld r1, val(r0)
    daddi r1, r1, 1
    halt
)");
	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa de reset: " + error);
	check(pack(&sim.cpu().data[0]) == 7, "el dato debe cargarse antes del reset");
	const BYTE firstCode = sim.cpu().code[0];
	sim.fullReset();
	check(pack(&sim.cpu().data[0]) == 0, "fullReset debe borrar la memoria de datos");
	check(sim.cpu().code[0] == firstCode, "fullReset debe conservar el código");

	sim.toggleBreakpoint(4);
	check((sim.cpu().cstat[4] & 1) != 0, "toggleBreakpoint debe activar el breakpoint");
	sim.reset();
	check((sim.cpu().cstat[4] & 1) == 0, "reset debe borrar los breakpoints");
	std::filesystem::remove(path);
}


void testSimulatorAccessors()
{
	Simulator sim;
	check(sim.codeSize() == 0x400 && sim.dataSize() == 0x400,
	      "los accessors deben exponer la arquitectura por defecto");
	check(sim.addLatency() == 4 && sim.mulLatency() == 7 &&
	      sim.divLatency() == 24,
	      "los accessors deben exponer las latencias por defecto");
	check(sim.forwarding() && !sim.delaySlot() && !sim.branchTargetBuffer() &&
	      !sim.registersAsNumbers(),
	      "los accessors deben exponer la configuración por defecto");

	sim.setForwarding(false);
	sim.setDelaySlot(true);
	sim.setBranchTargetBuffer(true);
	sim.setRegistersAsNumbers(true);
	check(!sim.forwarding() && sim.delaySlot() && sim.branchTargetBuffer() &&
	      sim.registersAsNumbers(),
	      "los setters deben actualizar la configuración");

	sim.setMultiSteps(42);
	sim.setRestart(true);
	sim.setSimulationRunning(true);
	sim.setStatusText("Listo");
	check(sim.multiSteps() == 42 && sim.restart() &&
	      sim.simulationRunning() && sim.statusText() == "Listo",
	      "los accessors deben exponer el estado de ejecución");

	check(sim.cpu().PC == 0 && sim.pipe().active && sim.lastFile().empty(),
	      "cpu(), pipe() y lastFile() deben exponer el estado inicial");
}

void testPipelineOptions()
{
	const std::string source = R"(
.data
n: .word 3
.text
    ld r1, n(r0)
    daddi r2, r0, 0
loop:
    beq r1, r0, done
    nop
    dadd r2, r2, r1
    daddi r1, r1, -1
    j loop
    nop
done:
    halt
)";

	auto runWith = [&](bool delaySlot, bool btb, bool forwardingEnabled) {
		Simulator sim;
		const auto path = writeProgram("opciones", source);
		std::string error;
		check(sim.loadFile(path, &error) == 0, "carga del programa de opciones: " + error);
		sim.setDelaySlot(delaySlot);
		sim.setBranchTargetBuffer(btb);
		sim.setForwarding(forwardingEnabled);
		runToHalt(sim, 200000);
		check(sim.halted(), "el programa de opciones debe terminar");
		check(sim.cpu().rreg[2].val == 6, "la suma 3+2+1 debe ser 6");
		std::filesystem::remove(path);
	};

	runWith(false, false, true);
	runWith(true, false, true);
	runWith(false, true, true);
	runWith(false, false, false);
}


void testExamples()
{
#ifdef QTMIPS64_EXAMPLES_DIR
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "hola.s";
		check(sim.loadFile(path, &error) == 0, "carga de hola.s: " + error);
		runToHalt(sim);
		check(sim.halted(), "hola.s debe terminar");
		check(sim.terminal().text().find("Hola desde QtMips64") != std::string::npos,
		      "hola.s debe imprimir el saludo");
	}
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "suma.s";
		check(sim.loadFile(path, &error) == 0, "carga de suma.s: " + error);
		runToHalt(sim);
		check(sim.halted(), "suma.s debe terminar");
		check(sim.terminal().text() == "55\n", "suma.s debe imprimir 55");
	}
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "eco.s";
		check(sim.loadFile(path, &error) == 0, "carga de eco.s: " + error);
		int status = 0;
		for (int i = 0; i < 1000; ++i)
		{
			status = sim.step(false);
			if (status == WAITING_FOR_INPUT) break;
		}
		check(status == WAITING_FOR_INPUT, "eco.s debe esperar entrada");
		sim.inputChar('4');
		sim.inputChar('2');
		sim.inputChar(13);
		runToHalt(sim);
		check(sim.terminal().text() == "42\n42\n", "eco.s debe repetir el 42");
	}
#endif
}


void testGraphics()
{
	Simulator sim;
	const auto path = writeProgram("grafico", R"(
.text
    lui r3, 1
    daddi r5, r0, 1
    dsll r5, r5, 20
    dsll r5, r5, 20       ; x = 1 << 40
    daddi r6, r0, 2
    dsll r6, r6, 16
    dsll r6, r6, 16       ; y = 2 << 32
    or r5, r5, r6
    lui r6, 255           ; color = 0x00ff0000
    or r5, r5, r6
    sd r5, 8(r3)
    daddi r1, r0, 5       ; función 5: dibujar píxel
    sw r1, 0(r3)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa gráfico: " + error);
	runToHalt(sim);
	check(sim.terminal().drawit() == TRUE, "el programa gráfico debe activar el modo gráfico");
	check(sim.terminal().screen()[GSXY * 2 + 1] == 0x00ff0000,
	      "el píxel (1,2) debe quedar en rojo");
	std::filesystem::remove(path);
}


void testKeyboardInput()
{
	Simulator sim;
	const auto path = writeProgram("entrada", R"(
.text
    lui r3, 1
    daddi r1, r0, 8
    sw r1, 0(r3)
    ld r4, 8(r3)
    daddi r1, r0, 2
    sd r4, 8(r3)
    sw r1, 0(r3)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga del programa de entrada: " + error);
	int status = 0;
	for (int i = 0; i < 1000; ++i)
	{
		status = sim.step(false);
		if (status == WAITING_FOR_INPUT) break;
	}
	check(status == WAITING_FOR_INPUT, "el programa debe esperar entrada");
	check(sim.waitingForInput(), "el simulador debe quedar en modo teclado");
	sim.inputChar('4');
	sim.inputChar('2');
	sim.inputChar(13);
	runToHalt(sim);
	check(sim.halted(), "el programa de entrada debe terminar");
	check(sim.terminal().text() == "42\n42\n",
	      "la terminal debe reflejar el eco y la salida 42");
	std::filesystem::remove(path);
}


void testStructuralStallAccounting()
{
	// Regresión: un RAW en EX no debe contarse además como atasco
	// estructural en ID.  El programa suma los números impares de nums.
	Simulator sim;
	const auto path = writeProgram("stalls", R"(
.data
nums: .word 1, 6, 3, 4, 7
cant: .word 5

.code
    daddi $t0, $0, nums
    ld $t1, cant($0)
    dadd $t2, $0, $0
loop:
    ld $t3, 0($t0)
    andi $t4, $t3, 1
    beqz $t4, es_par
    dadd $t2, $t2, $t3
es_par:
    daddi $t0, $t0, 8
    daddi $t1, $t1, -1
    bnez $t1, loop
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0,
	      "carga del programa de atascos: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa de atascos debe terminar");
	check(sim.cpu().rreg[10].val == 11,
	      "la suma de los impares 1+3+7 debe ser 11");
	check(sim.stats().raw_stalls > 0, "debe haber atascos RAW reales");
	check(sim.stats().structural_stalls == 0,
	      "no debe contarse un atasco estructural derivado de un RAW: " +
	      std::to_string(sim.stats().structural_stalls));
	std::filesystem::remove(path);
}



bool historyHasStageCause(const Simulator& sim, WORD32 ir, int stage, int cause)
{
	for (unsigned i = 0; i < sim.history().entries(); ++i)
	{
		if (sim.history()[i].IR != ir) continue;
		const unsigned count = sim.stats().cycles - sim.history()[i].start_cycle + 1;
		for (unsigned j = 0; j < count && j < 500; ++j)
		{
			if (sim.history()[i].status[j].stage == stage &&
			    sim.history()[i].status[j].cause == cause)
				return true;
		}
	}
	return false;
}

void testStallLocations()
{
	const std::string source = R"(
.data
val: .word 7
.text
    ld r1, val(r0)
    dadd r2, r1, r1
    halt
)";

	// Sin forwarding el RAW se resuelve en ID.
	{
		Simulator sim;
		const auto path = writeProgram("stall_id", source);
		std::string error;
		check(sim.loadFile(path, &error) == 0, "carga de stall en ID: " + error);
		sim.setForwarding(false);
		runToHalt(sim);
		check(sim.halted(), "el programa de stall en ID debe terminar");
		check(historyHasStageCause(sim, 4, IDECODE, RAW),
		      "sin forwarding el RAW debe aparecer en ID");
		check(!historyHasStageCause(sim, 4, INTEX, RAW),
		      "sin forwarding el RAW no debe aparecer en EX");
		check(sim.stats().structural_stalls == 0,
		      "sin forwarding no debe haber atascos estructurales derivados");
		std::filesystem::remove(path);
	}

	// Con forwarding el RAW se resuelve en EX.
	{
		Simulator sim;
		const auto path = writeProgram("stall_ex", source);
		std::string error;
		check(sim.loadFile(path, &error) == 0, "carga de stall en EX: " + error);
		sim.setForwarding(true);
		runToHalt(sim);
		check(sim.halted(), "el programa de stall en EX debe terminar");
		check(historyHasStageCause(sim, 4, INTEX, RAW),
		      "con forwarding el RAW debe aparecer en EX");
		check(!historyHasStageCause(sim, 4, IDECODE, RAW),
		      "con forwarding el RAW no debe aparecer en ID");
		check(sim.stats().structural_stalls == 0,
		      "con forwarding no debe haber atascos estructurales derivados");
		std::filesystem::remove(path);
	}
}


void testFpStructuralStall()
{
	// Un store que interactúa con una unidad FP puede sufrir un atasco
	// estructural real (adelantamiento entre unidades), a diferencia de la
	// espera de IF por ID.
	Simulator sim;
	const auto path = writeProgram("stall_structural", R"(
.data
val: .double 1.5
.text
    l.d f0, val(r0)
    l.d f1, val(r0)
    add.d f2, f0, f1
    s.d f2, val(r0)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0,
	      "carga del programa con atasco estructural FP: " + error);
	sim.setForwarding(true);
	runToHalt(sim);
	check(sim.halted(), "el programa FP debe terminar");
	check(sim.stats().structural_stalls > 0,
	      "el cruce con la unidad FP debe producir un atasco estructural real");
	check(historyHasStageCause(sim, 0x0c, INTEX, STRUCTURAL),
	      "el atasco estructural debe quedar registrado como STRUCTURAL en EX");
	std::filesystem::remove(path);
}


void testIdWbOverlap()
{
	// WB escribe en la primera mitad del ciclo e ID lee en la segunda.
	// Con dos instrucciones de separación no debe quedar ningún RAW.
	Simulator sim;
	const auto path = writeProgram("id_wb_overlap", R"(
.data
val: .word 7
.text
    ld r1, val(r0)
    nop
    nop
    dadd r2, r1, r1
    halt
)");

	for (int forwarding = 0; forwarding <= 1; ++forwarding)
	{
		std::string error;
		check(sim.loadFile(path, &error) == 0,
		      "carga del programa ID/WB: " + error);
		sim.setForwarding(forwarding != 0);
		runToHalt(sim);
		check(sim.halted(), "el programa ID/WB debe terminar");
		check(sim.stats().raw_stalls == 0,
		      "ID debe leer el valor escrito por WB sin RAW");
		check(sim.cpu().rreg[2].val == 14,
		      "el valor leído por ID después de WB debe ser 14");
	}
	std::filesystem::remove(path);
}

void testMaxTwoRawLabelsPerInstruction()
{
	const std::string source = R"(
.data
nums: .word 1, 6, 3, 4, 7
cant: .word 5
.code
    daddi $t0, $0, nums
    ld $t1, cant($0)
    dadd $t2, $0, $0
loop:
    ld $t3, 0($t0)
    andi $t4, $t3, 1
    beqz $t4, es_par
    dadd $t2, $t2, $t3
es_par:
    daddi $t0, $t0, 8
    daddi $t1, $t1, -1
    bnez $t1, loop
    halt
)";

	for (int forwarding = 0; forwarding <= 1; ++forwarding)
	{
		Simulator sim;
		const auto path = writeProgram("max_raw", source);
		std::string error;
		check(sim.loadFile(path, &error) == 0,
		      "carga del programa de RAW máximo: " + error);
		sim.setForwarding(forwarding != 0);
		runToHalt(sim);

		for (unsigned i = 0; i < sim.history().entries(); ++i)
		{
			const unsigned count = sim.stats().cycles - sim.history()[i].start_cycle + 1;
			int raws = 0;
			for (unsigned j = 0; j < count && j < 500; ++j)
			{
				if (cycleCellLabel(sim.history()[i], static_cast<int>(j)) == "Raw")
					raws++;
			}
			check(raws <= 2, "una instrucción no debe mostrar más de 2 RAW");
		}
		std::filesystem::remove(path);
	}
}

void testCycleCellLabels()
{
	record history{};
	auto cell = [&history](int index, int stage, int cause = 0, int substage = 0) {
		history.status[index].stage = static_cast<BYTE>(stage);
		history.status[index].substage = static_cast<BYTE>(substage);
		history.status[index].cause = static_cast<BYTE>(cause);
	};

	// Sin atascos: una etiqueta por etapa.
	cell(0, IFETCH); cell(1, IDECODE); cell(2, INTEX);
	cell(3, MEMORY); cell(4, WRITEB);
	check(cycleCellLabel(history, 0) == "IF", "etiqueta IF");
	check(cycleCellLabel(history, 1) == "ID", "etiqueta ID");
	check(cycleCellLabel(history, 2) == "EX", "etiqueta EX");
	check(cycleCellLabel(history, 3) == "Mem", "etiqueta Mem");
	check(cycleCellLabel(history, 4) == "WB", "etiqueta WB");

	// Atasco en ID: los RAW van antes y la etiqueta ID al final.
	record idStall{};
	history = idStall;
	cell(0, IFETCH); cell(1, IDECODE); cell(2, IDECODE, RAW);
	cell(3, IDECODE, RAW); cell(4, INTEX); cell(5, MEMORY); cell(6, WRITEB);
	check(cycleCellLabel(history, 0) == "IF", "ID: IF");
	check(cycleCellLabel(history, 1) == "Raw", "ID: primer RAW");
	check(cycleCellLabel(history, 2) == "Raw", "ID: segundo RAW");
	check(cycleCellLabel(history, 3) == "ID", "ID: etiqueta al final");
	check(cycleCellLabel(history, 4) == "EX", "ID: EX");

	// Atasco en EX: mismo criterio.
	record exStall{};
	history = exStall;
	cell(0, IFETCH); cell(1, IDECODE); cell(2, INTEX);
	cell(3, INTEX, RAW); cell(4, MEMORY); cell(5, WRITEB);
	check(cycleCellLabel(history, 2) == "Raw", "EX: RAW antes");
	check(cycleCellLabel(history, 3) == "EX", "EX: etiqueta al final");

	// Atasco en MEM: mismo criterio.
	record memStall{};
	history = memStall;
	cell(0, IDECODE); cell(1, MEMORY); cell(2, MEMORY, RAW);
	cell(3, WRITEB);
	check(cycleCellLabel(history, 1) == "Raw", "MEM: RAW antes");
	check(cycleCellLabel(history, 2) == "Mem", "MEM: etiqueta al final");

	// IF esperando a ID no es un atasco visible: no debe mostrar Stl.
	record ifWait{};
	history = ifWait;
	cell(0, IFETCH); cell(1, IFETCH, STALLED); cell(2, IFETCH, STALLED);
	cell(3, IDECODE);
	check(cycleCellLabel(history, 0) == "IF", "IF: etiqueta de etapa");
	check(cycleCellLabel(history, 1).empty(), "IF: espera sin Stl");
	check(cycleCellLabel(history, 2).empty(), "IF: espera sin Stl");

	// Subetapas FP: se conserva M0/M1 y el RAW queda antes de M0.
	record fpStall{};
	history = fpStall;
	cell(0, MULEX, 0, 0); cell(1, MULEX, RAW, 0);
	cell(2, MULEX, 0, 1); cell(3, MEMORY);
	check(cycleCellLabel(history, 0) == "Raw", "MUL: RAW antes de M0");
	check(cycleCellLabel(history, 1) == "M0", "MUL: M0 al final");
	check(cycleCellLabel(history, 2) == "M1", "MUL: siguiente subetapa");

	// Dos RAW reales más un stall de branch no deben mostrar tres RAW.
	record mixedStall{};
	history = mixedStall;
	cell(0, IFETCH); cell(1, IDECODE); cell(2, IDECODE, RAW);
	cell(3, IDECODE, RAW); cell(4, IDECODE, BRANCH_TAKEN_STALL);
	cell(5, INTEX);
	check(cycleCellLabel(history, 1) == "ID", "mixto: ID al inicio del tramo");
	check(cycleCellLabel(history, 2) == "Raw", "mixto: primer RAW real");
	check(cycleCellLabel(history, 3) == "Raw", "mixto: segundo RAW real");
	check(cycleCellLabel(history, 4) == "BTS", "mixto: BTS al final");

	// Un atasco estructural real sí se muestra como Str.
	record structuralStall{};
	history = structuralStall;
	cell(0, INTEX); cell(1, INTEX, STRUCTURAL); cell(2, MEMORY);
	check(cycleCellLabel(history, 0) == "Str", "EX: Str antes");
	check(cycleCellLabel(history, 1) == "EX", "EX: etiqueta después de Str");
}

void testErrors()
{
	Simulator sim;
	std::string error;
	const auto missing = std::filesystem::temp_directory_path() /
		"qtmips64_test_archivo_que_no_existe.s";
	std::filesystem::remove(missing);
	check(sim.loadFile(missing, &error) == 1,
	      "un archivo inexistente debe devolver 1");
	check(!error.empty(), "debe informarse el error de archivo");

	const auto path = writeProgram("error", R"(
.text
    instruccion_inexistente r1, r2, r3
)");
	check(sim.loadFile(path, &error) == 2,
	      "una instrucción inválida debe fallar en la primera pasada");
	check(!error.empty(), "debe informarse el error de sintaxis");
	std::filesystem::remove(path);
}

void testMemoryModelConsistency()
{
	Simulator sim;
	const auto path = writeProgram("mem_model", R"(
.data
val: .byte 0, 0, 0, 0, 0, 0, 0, 0
.text
    daddi r1, r0, 0x34
    sb r1, val(r0)
    lb r2, val(r0)
    sd r1, val(r0)
    ld r3, val(r0)
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == 0, "carga mem_model: " + error);
	runToHalt(sim);
	check(sim.halted(), "mem_model debe terminar");
	check(sim.cpu().rreg[2].val == 0x34, "lb debe leer el byte escrito");
	check(sim.cpu().rreg[3].val == 0x34, "ld debe leer el doubleword escrito");
	check(sim.cpu().data.size() == sim.cpu().datasize, "data span debe cubrir toda la memoria de datos");
	check(sim.terminal().screen().size() == static_cast<std::size_t>(GBYTES), "screen span debe cubrir la terminal gráfica");
	std::filesystem::remove(path);
}

} // namespace

int main()
{
	testArithmetic();
	testBranchLoop();
	testIo();
	testDataDirectives();
	testFloatingPoint();
	testCrlfAndBom();
	testArchitectureAndReset();
	testSimulatorAccessors();
	testPipelineOptions();
	testExamples();
	testStructuralStallAccounting();
	testStallLocations();
	testIdWbOverlap();
	testMaxTwoRawLabelsPerInstruction();
	testFpStructuralStall();
	testCycleCellLabels();
	testGraphics();
	testKeyboardInput();
	testMemoryModelConsistency();
	testErrors();

	if (failures != 0)
	{
		std::cerr << failures << " prueba(s) fallaron.\n";
		return 1;
	}

	std::cout << "Todas las pruebas del simulador pasaron.\n";
	return 0;
}
