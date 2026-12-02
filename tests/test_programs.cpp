// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "test_common.h"

#include "history.h"
#include "simulator.h"
#include "packing.h"

using namespace qtmips64;
using namespace qtmips64::tests;

namespace qtmips64::tests {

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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa aritmético: " + error);
	check(pack(&sim.cpu().data[0]) == 7, "dato inicial .word");
	runToHalt(sim);
	check(sim.halted(), "el programa aritmético debe terminar");
	check(sim.cpu().rreg[1].val == 7, "r1 debe valer 7");
	check(sim.cpu().rreg[2].val == 5, "r2 debe valer 5");
	check(sim.cpu().rreg[3].val == 12, "r3 debe valer 12");
	check(pack(&sim.cpu().data[0]) == 12, "sd debe escribir 12 en memoria");
	check(sim.stats().cycles > 0 && sim.stats().instructions > 0, "deben contarse ciclos e instrucciones");
	std::filesystem::remove(path);

	Simulator norSim;
	const auto norPath = writeProgram("nor", R"(
.text
    daddi r1, r0, 0x0F0F
    daddi r2, r0, 0x00FF
    nor r3, r1, r2
    halt
)");
	check(norSim.loadFile(norPath, &error) == LoadResult::Success,
	      "carga del programa NOR: " + error);
	runToHalt(norSim);
	check(norSim.halted(), "el programa NOR debe terminar");
	check(norSim.cpu().rreg[3].val == ~static_cast<WORD64>(0x0FFF),
	      "nor debe calcular el complemento del OR lógico");
	std::filesystem::remove(norPath);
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de bucle: " + error);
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de E/S: " + error);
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga de directivas de datos: " + error);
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de punto flotante: " + error);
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "archivo CRLF con BOM: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa CRLF debe terminar");
	check(sim.cpu().rreg[1].val == 5, "el programa CRLF debe calcular 5");
	std::filesystem::remove(path);
}

void testExamples()
{
#ifdef QTMIPS64_EXAMPLES_DIR
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "hola.s";
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga de hola.s: " + error);
		runToHalt(sim);
		check(sim.halted(), "hola.s debe terminar");
		check(sim.terminal().text().find("Hola desde QtMips64") != std::string::npos,
		      "hola.s debe imprimir el saludo");
	}
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "suma.s";
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga de suma.s: " + error);
		runToHalt(sim);
		check(sim.halted(), "suma.s debe terminar");
		check(sim.terminal().text() == "55\n", "suma.s debe imprimir 55");
	}
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "eco.s";
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga de eco.s: " + error);
		StepOutcome outcome;
		for (int i = 0; i < 1000; ++i)
		{
			outcome = sim.step();
			if (outcome.state == StepState::WaitingForInput) break;
		}
		check(outcome.state == StepState::WaitingForInput, "eco.s debe esperar entrada");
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa gráfico: " + error);
	runToHalt(sim);
	check(sim.terminal().drawit() == true, "el programa gráfico debe activar el modo gráfico");
	check(sim.terminal().screen()[GSXY * 2 + 1] == 0x00ff0000,
	      "el píxel (1,2) debe almacenar el color 0x00ff0000");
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de entrada: " + error);
	StepOutcome outcome;
	for (int i = 0; i < 1000; ++i)
	{
		outcome = sim.step();
		if (outcome.state == StepState::WaitingForInput) break;
	}
	check(outcome.state == StepState::WaitingForInput, "el programa debe esperar entrada");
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

void testLoadText()
{
	Simulator sim;
	std::string error;
	const std::string text = R"(
.text
    daddi r1, r0, 7
    halt
)";
	check(sim.loadText(text, {}, &error) == LoadResult::Success,
	      "loadText debe ensamblar texto en memoria: " + error);
	check(sim.cpu().rreg[1].val == 0, "antes de ejecutar r1 debe valer 0");
	runToHalt(sim);
	check(sim.halted(), "el programa cargado desde texto debe terminar");
	check(sim.cpu().rreg[1].val == 7, "r1 debe valer 7 tras ejecutar");

	Simulator bad;
	check(bad.loadText("instruccion_inexistente r1, r2, r3\n", {}, &error) == LoadResult::FirstPassError,
	      "loadText debe reportar error de sintaxis");
	check(!error.empty(), "loadText debe informar el error");
}

void testBreakpoints()
{
	Simulator sim;
	std::string error;
	const std::string text = R"(
.text
    daddi r1, r0, 7
    halt
)";
	check(sim.loadText(text, {}, &error) == LoadResult::Success,
	      "loadText para breakpoints: " + error);
	check(!sim.codeLineNumbers().empty(), "codeLineNumbers no debe estar vacío");
	check(sim.codeLineNumbers()[0] == 3, "la primera instrucción debe provenir de la línea 3");

	const WORD32 firstInstr = 0;
	check(!(sim.cpu().cstat[firstInstr] & BreakpointFlag), "inicialmente sin breakpoint");
	sim.toggleBreakpoint(firstInstr);
	check((sim.cpu().cstat[firstInstr] & BreakpointFlag), "toggle debe activar el breakpoint");
	sim.toggleBreakpoint(firstInstr);
	check(!(sim.cpu().cstat[firstInstr] & BreakpointFlag), "toggle debe desactivar el breakpoint");
}

void testParserCharacterization()
{
	// Programa válido con etiquetas, datos, salto y directivas.
	{
		Simulator sim;
		const auto path = writeProgram("parser_valido", R"(
.data
mensaje: .asciiz "hola"
valor:   .word 7
.text
main:
    ld r1, valor(r0)
    beq r1, r0, fin
    daddi r2, r0, 1
    j fin
fin:
    halt
)");
		std::string error;
		check(sim.loadFile(path, &error) == LoadResult::Success,
		      "caracterización: programa válido debe ensamblar: " + error);
		std::filesystem::remove(path);
	}

	// Instrucción inexistente: error de primera pasada.
	{
		Simulator sim;
		const auto path = writeProgram("parser_mnemonic", R"(
.text
    instruccion_inexistente r1, r2, r3
)");
		std::string error;
		check(sim.loadFile(path, &error) == LoadResult::FirstPassError,
		      "caracterización: mnemónico inválido debe fallar en 1ra pasada");
		check(!error.empty(), "caracterización: debe informarse el error");
		std::filesystem::remove(path);
	}

	// Tercer operando de daddi debe ser inmediato: error de segunda pasada.
	{
		Simulator sim;
		const auto path = writeProgram("parser_operando", R"(
.text
    daddi r1, r0, r2
)");
		std::string error;
		check(sim.loadFile(path, &error) == LoadResult::SecondPassError,
		      "caracterización: daddi con registro como inmediato debe fallar en 2da pasada");
		check(error.find("line 3") != std::string::npos,
		      "characterization: the error must indicate line 3");
		std::filesystem::remove(path);
	}

	// Etiqueta inexistente en un salto: error de segunda pasada.
	{
		Simulator sim;
		const auto path = writeProgram("parser_etiqueta", R"(
.text
    j etiqueta_inexistente
)");
		std::string error;
		check(sim.loadFile(path, &error) == LoadResult::SecondPassError,
		      "caracterización: salto a etiqueta inexistente debe fallar en 2da pasada");
		std::filesystem::remove(path);
	}
}

void testLocalLabels()
{
	Simulator sim;
	std::string error;
	const std::string source = R"(
.text
main:
    daddi r1, r0, 2
    j func1
func1:
.loop:
    daddi r1, r1, -1
    bnez r1, .loop
    j func2
func2:
    daddi r2, r0, 3
.loop:
    daddi r2, r2, -1
    bnez r2, .loop
    halt
)";
	check(sim.loadText(source, {}, &error) == LoadResult::Success,
	      "las etiquetas locales repetidas deben ensamblar: " + error);
	runToHalt(sim);
	check(sim.halted(), "el programa con etiquetas locales debe terminar");
	check(sim.cpu().rreg[1].val == 0 && sim.cpu().rreg[2].val == 0,
	      "ambos bucles locales deben ejecutarse");

	Simulator duplicate;
	check(duplicate.loadText("loop:\n    nop\nloop:\n    nop\n", {}, &error) ==
	      LoadResult::FirstPassError,
	      "una etiqueta global repetida debe fallar");
	check(error.find("duplicate") != std::string::npos,
	      "el error debe indicar etiqueta duplicada");

	Simulator global;
	check(global.loadText(".global main\n.text\nmain:\n    halt\n", {}, &error) ==
	      LoadResult::Success,
	      ".global no debe cambiar la sección: " + error);

	Simulator missingGlobal;
	check(missingGlobal.loadText(".global inexistente\n.text\n    halt\n", {}, &error) ==
	      LoadResult::FirstPassError,
	      ".global debe verificar que el símbolo exista");
}

void testEventLogIntegration()
{
	Simulator sim;
	std::string error;
	check(sim.loadText(R"(
.text
    ld r1, 0(r0)
    dadd r2, r1, r1
    halt
)", {}, &error) == LoadResult::Success, "programa para EventLog: " + error);
	runToHalt(sim);
	check(!sim.eventLog().empty(),
	      "la ejecución debe registrar eventos de hazard en el EventLog");
	check(sim.eventLog().entries().back().cycle <= sim.stats().cycles,
	      "los eventos no pueden pertenecer a ciclos futuros");
}

void testTimeMachine()
{
	Simulator sim;
	std::string error;
	check(sim.loadText(R"(
.text
    daddi r1, r0, 11
    daddi r2, r0, 22
    daddi r3, r0, 33
    halt
)", {}, &error) == LoadResult::Success, "programa para máquina del tiempo: " + error);
	check(!sim.canStepBack(), "no se puede retroceder antes del primer ciclo");
	check(!sim.canStepForward(), "no se puede avanzar sin historial");

	for (int i = 0; i < 10 && !sim.halted(); ++i)
		sim.step();

	const unsigned finalCycles = sim.stats().cycles;
	const WORD32 finalPc = sim.cpu().PC;
	const WORD64 finalR1 = sim.cpu().rreg[1].val;
	check(finalCycles > 0, "el programa debe haber ejecutado ciclos");
	check(sim.canStepBack(), "después de ejecutar debe poder retrocederse");
	check(sim.timeTravelSize() == finalCycles + 1,
	      "el historial debe incluir el estado inicial y cada ciclo");
	check(sim.timeTravelPosition() == finalCycles,
	      "la posición debe quedar en el último ciclo");
	check(sim.timeTravelLastCycle() == finalCycles,
	      "el último ciclo del historial debe coincidir con stats");

	check(sim.goToCycle(0), "goToCycle debe encontrar el ciclo inicial");
	check(sim.stats().cycles == 0, "goToCycle(0) debe restaurar el inicio");
	check(sim.goToCycle(finalCycles), "goToCycle debe encontrar el ciclo final");
	check(sim.stats().cycles == finalCycles,
	      "goToCycle debe restaurar el ciclo pedido");

	sim.stepBack();
	check(sim.stats().cycles < finalCycles, "retroceder debe reducir el ciclo");
	check(sim.canStepForward(), "después de retroceder debe poder avanzarse");

	sim.stepForward();
	check(sim.stats().cycles == finalCycles, "avanzar debe volver al ciclo original");
	check(sim.cpu().PC == finalPc, "avanzar debe restaurar el PC");
	check(sim.cpu().rreg[1].val == finalR1, "avanzar debe restaurar los registros");

	while (sim.canStepBack())
		sim.stepBack();
	check(sim.stats().cycles == 0, "retroceder hasta el inicio debe dejar ciclo 0");
	check(!sim.canStepBack(), "en el inicio no se puede retroceder más");

	sim.step();
	check(!sim.canStepForward(), "un paso nuevo debe descartar el futuro");

	sim.goToSnapshot(0);
	check(sim.stats().cycles == 0 && sim.timeTravelPosition() == 0,
	      "goToSnapshot(0) debe volver al estado inicial");
	sim.goToSnapshot(sim.timeTravelSize() - 1);
	check(sim.stats().cycles == 1 && !sim.canStepForward(),
	      "goToSnapshot debe restaurar el último estado disponible");
}

void testCycleDisplayMapping()
{
	Simulator sim;
	std::string error;
	check(sim.loadText(R"(
.text
    daddi r1, r1, 3
    halt
)", {}, &error) == LoadResult::Success,
	      "programa para mapeo de ciclos: " + error);
	while (!sim.halted())
		sim.step();

	const History& history = sim.history();
	check(history.entries() >= 2, "deben existir ambas instrucciones en el historial");

	const record& first = history[0];
	check(historyIndexForDisplayCycle(first, 0) == -1,
	      "el ciclo 0 no debe mapear a una celda del gráfico");
	check(historyIndexForDisplayCycle(first, 1) == 0,
	      "el ciclo 1 debe mapear a la primera celda de la primera instrucción");
	check(cycleCellLabel(first, 0) == "IF",
	      "el primer ciclo mostrado de la primera instrucción debe ser IF");
	check(historyVisibleEntries(history, sim.stats().cycles) == history.entries(),
	      "al final todas las filas del historial deben ser visibles");

	Simulator fresh;
	check(fresh.loadText(R"(
.text
    daddi r1, r1, 3
    halt
)", {}, &error) == LoadResult::Success,
	      "programa para filas visibles: " + error);
	check(historyVisibleEntries(fresh.history(), fresh.stats().cycles) == 0,
	      "sin ciclos no debe mostrarse ninguna fila");
	fresh.step();
	check(historyVisibleEntries(fresh.history(), fresh.stats().cycles) == 1,
	      "en el ciclo 1 solo debe mostrarse la primera instrucción");
	fresh.step();
	check(historyVisibleEntries(fresh.history(), fresh.stats().cycles) == 2,
	      "en el ciclo 2 deben mostrarse las dos primeras instrucciones");

	bool foundHalt = false;
	for (unsigned i = 0; i < history.entries(); ++i)
	{
		const record& row = history[i];
		if (row.IR != 4) continue;
		foundHalt = true;
		const int index = historyIndexForDisplayCycle(row, sim.stats().cycles);
		check(index >= 0, "el último ciclo debe existir para la instrucción halt");
		check(!cycleCellLabel(row, index).empty(),
		      "el último ciclo mostrado no debe quedar vacío");
		break;
	}
	check(foundHalt, "debe encontrarse la instrucción halt en el historial");
}

void testEventLogTimeTravel()
{
#ifdef QTMIPS64_EXAMPLES_DIR
	Simulator sim;
	std::string error;
	const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "war.s";
	check(sim.loadFile(path, &error) == LoadResult::Success,
	      "carga de war.s para EventLog: " + error);
	while (!sim.halted())
		sim.step();
	check(sim.eventLog().size() == 6,
	      "war.s debe generar seis eventos en la ejecución completa");

	check(sim.goToCycle(4), "debe poder volver al ciclo 4");
	sim.step();
	check(sim.eventLog().size() == 4,
	      "un paso nuevo desde el ciclo 4 debe conservar los dos eventos previos");
	const auto& entries = sim.eventLog().entries();
	check(entries.size() >= 4 &&
	      entries[0].cycle == 4 && entries[1].cycle == 4 &&
	      entries[2].cycle == 5 && entries[3].cycle == 5,
	      "el EventLog debe conservar los ciclos 4 y 5 tras ejecutar un paso");

	while (!sim.halted())
		sim.step();
	check(sim.eventLog().size() == 6,
	      "al continuar hasta el final deben recuperarse los seis eventos");
#endif
}

void testRegisterProducer()
{
	Simulator sim;
	std::string error;
	check(sim.loadText(R"(
.text
    daddi r1, r0, 7
    daddi r2, r0, 3
    dadd r3, r1, r2
    halt
)", {}, &error) == LoadResult::Success,
	      "programa para productor de registro: " + error);
	while (!sim.halted())
		sim.step();

	const Simulator::ProducerInfo r1 = sim.lastProducer(1);
	check(r1.found && r1.address == 0,
	      "r1 debe tener como productor a la primera instrucción");
	check(r1.cycle > 0 && r1.cycle <= sim.stats().cycles,
	      "el ciclo del productor debe estar dentro de la ejecución");

	const Simulator::ProducerInfo r3 = sim.lastProducer(3);
	check(r3.found && r3.address == 8,
	      "r3 debe tener como productor a dadd r3, r1, r2");

	const Simulator::ProducerInfo unused = sim.lastProducer(20);
	check(!unused.found, "un registro sin productor no debe devolver instrucción");
}

void testErrors()
{
	Simulator sim;
	std::string error;
	const auto missing = std::filesystem::temp_directory_path() /
		"qtmips64_test_archivo_que_no_existe.s";
	std::filesystem::remove(missing);
	check(sim.loadFile(missing, &error) == LoadResult::CannotOpen,
	      "un archivo inexistente debe devolver 1");
	check(!error.empty(), "debe informarse el error de archivo");

	const auto path = writeProgram("error", R"(
.text
    instruccion_inexistente r1, r2, r3
)");
	check(sim.loadFile(path, &error) == LoadResult::FirstPassError,
	      "una instrucción inválida debe fallar en la primera pasada");
	check(!error.empty(), "debe informarse el error de sintaxis");
	std::filesystem::remove(path);

	check(sim.loadText("daddi $j0, $0, 10\nhalt\n", {}, &error) ==
	      LoadResult::FirstPassError,
	      "un registro inválido debe fallar en la primera pasada");
	check(error.find("invalid register") != std::string::npos,
	      "el error debe indicar el registro inválido: " + error);
}

} // namespace qtmips64::tests
