// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"
#include "utils.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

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
	check(pack(&sim.cpu.data[0]) == 7, "dato inicial .word");
	runToHalt(sim);
	check(sim.halted(), "el programa aritmético debe terminar");
	check(sim.cpu.rreg[1].val == 7, "r1 debe valer 7");
	check(sim.cpu.rreg[2].val == 5, "r2 debe valer 5");
	check(sim.cpu.rreg[3].val == 12, "r3 debe valer 12");
	check(pack(&sim.cpu.data[0]) == 12, "sd debe escribir 12 en memoria");
	check(sim.cycles > 0 && sim.instructions > 0, "deben contarse ciclos e instrucciones");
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
	check(sim.cpu.rreg[1].val == 0, "el contador debe quedar en cero");
	check(sim.cpu.rreg[2].val == 15, "la suma 5+4+3+2+1 debe ser 15");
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
	check(sim.cpu.Terminal == "123\n",
	      "la salida del terminal debe ser '123\\n', obtenida: " + sim.cpu.Terminal);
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
	check(sim.cpu.data[0] == 'A' && sim.cpu.data[1] == 'B' &&
	      sim.cpu.data[2] == 'C' && sim.cpu.data[3] == 0,
	      ".asciiz debe escribir la cadena y el terminador");
	check(pack32(&sim.cpu.data[8]) == 0x1234, ".word debe escribir 0x1234");
	DOUBLE64 number;
	number.u = pack(&sim.cpu.data[16]);
	check(number.d == 2.5, ".double debe escribir 2.5");
	check(sim.cpu.data[24] == 1 && sim.cpu.data[25] == 2 &&
	      sim.cpu.data[26] == 255, ".byte debe escribir sus valores");
	check(sim.cpu.dstat[0] == WRITTEN, "la memoria de datos debe marcarse como escrita");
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
	result.u = pack(&sim.cpu.data[0]);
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
	check(sim.cpu.rreg[1].val == 5, "el programa CRLF debe calcular 5");
	std::filesystem::remove(path);
}

void testArchitectureAndReset()
{
	Simulator sim;
	sim.setArchitecture(9, 8, 3, 5, 12);
	check(sim.CODESIZE == 512, "CODESIZE debe ser 2^9");
	check(sim.DATASIZE == 256, "DATASIZE debe ser 2^8");
	check(sim.ADD_LATENCY == 3 && sim.MUL_LATENCY == 5 &&
	      sim.DIV_LATENCY == 12, "las latencias deben actualizarse");
	check(sim.forwarding && !sim.delay_slot && !sim.branch_target_buffer,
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
	check(pack(&sim.cpu.data[0]) == 7, "el dato debe cargarse antes del reset");
	const BYTE firstCode = sim.cpu.code[0];
	sim.fullReset();
	check(pack(&sim.cpu.data[0]) == 0, "fullReset debe borrar la memoria de datos");
	check(sim.cpu.code[0] == firstCode, "fullReset debe conservar el código");

	sim.toggleBreakpoint(4);
	check((sim.cpu.cstat[4] & 1) != 0, "toggleBreakpoint debe activar el breakpoint");
	sim.reset();
	check((sim.cpu.cstat[4] & 1) == 0, "reset debe borrar los breakpoints");
	std::filesystem::remove(path);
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
		sim.delay_slot = delaySlot;
		sim.branch_target_buffer = btb;
		sim.forwarding = forwardingEnabled;
		runToHalt(sim, 200000);
		check(sim.halted(), "el programa de opciones debe terminar");
		check(sim.cpu.rreg[2].val == 6, "la suma 3+2+1 debe ser 6");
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
		check(sim.cpu.Terminal.find("Hola desde QtMips64") != std::string::npos,
		      "hola.s debe imprimir el saludo");
	}
	{
		Simulator sim;
		std::string error;
		const auto path = std::filesystem::path(QTMIPS64_EXAMPLES_DIR) / "suma.s";
		check(sim.loadFile(path, &error) == 0, "carga de suma.s: " + error);
		runToHalt(sim);
		check(sim.halted(), "suma.s debe terminar");
		check(sim.cpu.Terminal == "55\n", "suma.s debe imprimir 55");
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
		check(sim.cpu.Terminal == "42\n42\n", "eco.s debe repetir el 42");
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
	check(sim.cpu.drawit == TRUE, "el programa gráfico debe activar el modo gráfico");
	check(sim.cpu.screen[GSXY * 2 + 1] == 0x00ff0000,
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
	check(sim.cpu.Terminal == "42\n42\n",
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
	check(sim.cpu.rreg[10].val == 11,
	      "la suma de los impares 1+3+7 debe ser 11");
	check(sim.raw_stalls > 0, "debe haber atascos RAW reales");
	check(sim.structural_stalls == 0,
	      "no debe contarse un atasco estructural derivado de un RAW: " +
	      std::to_string(sim.structural_stalls));
	std::filesystem::remove(path);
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
	testPipelineOptions();
	testExamples();
	testStructuralStallAccounting();
	testGraphics();
	testKeyboardInput();
	testErrors();

	if (failures != 0)
	{
		std::cerr << failures << " prueba(s) fallaron.\n";
		return 1;
	}

	std::cout << "Todas las pruebas del simulador pasaron.\n";
	return 0;
}
