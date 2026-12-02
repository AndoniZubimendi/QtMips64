// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "test_common.h"

#include "history.h"
#include "simulator.h"
#include "packing.h"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace qtmips64;
using namespace qtmips64::tests;

namespace qtmips64::tests {

namespace {

struct CallRun
{
	bool loaded = false;
	bool halted = false;
	WORD32 ra = 0;
	WORD64 v0 = 0;
	WORD64 r5 = 0;
	WORD64 r6 = 0;
	WORD64 r8 = 0;
	WORD64 r9 = 0;
	WORD64 r10 = 0;
	WORD64 r11 = 0;
	std::string error;
};

CallRun runCallProgram(const std::string& source, const bool delaySlot,
                       const bool btb, const bool forwarding)
{
	CallRun result;
	Simulator sim;
	result.loaded = sim.loadText(source, {}, &result.error) == LoadResult::Success;
	if (!result.loaded) return result;
	sim.setDelaySlot(delaySlot);
	sim.setBranchTargetBuffer(btb);
	sim.setForwarding(forwarding);
	runToHalt(sim);
	result.halted = sim.halted();
	result.ra = sim.cpu().rreg[31].val;
	result.v0 = sim.cpu().rreg[2].val;
	result.r5 = sim.cpu().rreg[5].val;
	result.r6 = sim.cpu().rreg[6].val;
	result.r8 = sim.cpu().rreg[8].val;
	result.r9 = sim.cpu().rreg[9].val;
	result.r10 = sim.cpu().rreg[10].val;
	result.r11 = sim.cpu().rreg[11].val;
	return result;
}

struct DelaySlotRun
{
	bool loaded = false;
	bool halted = false;
	bool sawUnpredictable = false;
	WORD32 eventAddress = 0;
	WORD64 r4 = 0;
	WORD64 r5 = 0;
	std::string error;
};

DelaySlotRun runDelaySlotProgram(const std::string& source, const bool delaySlot)
{
	DelaySlotRun result;
	Simulator sim;
	result.loaded = sim.loadText(source, {}, &result.error) == LoadResult::Success;
	if (!result.loaded) return result;
	sim.setDelaySlot(delaySlot);
	sim.setBranchTargetBuffer(false);
	sim.setForwarding(true);

	for (int i = 0; i < 10000 && !sim.halted(); ++i)
	{
		const StepOutcome outcome = sim.step();
		for (const SimulationEvent& event : outcome.events)
		{
			if (event.kind == SimulationEventKind::UnpredictableDelaySlot)
				result.sawUnpredictable = true;
		}
		if (outcome.state == StepState::WaitingForInput) break;
	}

	result.halted = sim.halted();
	result.r4 = sim.cpu().rreg[4].val;
	result.r5 = sim.cpu().rreg[5].val;
	for (const LoggedEvent& entry : sim.eventLog().entries())
	{
		if (entry.event.kind == SimulationEventKind::UnpredictableDelaySlot)
			result.eventAddress = entry.address;
	}
	return result;
}

struct RuntimeErrorRun
{
	bool loaded = false;
	bool halted = false;
	std::vector<SimulationEventKind> events;
	std::array<WORD64, RegisterCount> regs{};
	std::string error;
};

RuntimeErrorRun runRuntimeErrorProgram(const std::string& source)
{
	RuntimeErrorRun result;
	Simulator sim;
	result.loaded = sim.loadText(source, {}, &result.error) == LoadResult::Success;
	if (!result.loaded) return result;
	sim.setDelaySlot(false);
	sim.setBranchTargetBuffer(false);
	sim.setForwarding(true);

	for (int i = 0; i < 1000 && !sim.halted(); ++i)
	{
		const StepOutcome outcome = sim.step();
		for (const SimulationEvent& event : outcome.events)
			result.events.push_back(event.kind);
		if (outcome.state == StepState::WaitingForInput) break;
	}

	result.halted = sim.halted();
	for (std::size_t i = 0; i < result.regs.size(); ++i)
		result.regs[i] = sim.cpu().rreg[i].val;
	return result;
}

bool hasEvent(const RuntimeErrorRun& run, const SimulationEventKind kind)
{
	return std::find(run.events.begin(), run.events.end(), kind) != run.events.end();
}

} // namespace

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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de reset: " + error);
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

void testStepOutcomeEvents()
{
	Simulator sim;
	const auto path = writeProgram("step_outcome", R"(
.data
val: .word 7
.text
    ld r1, val(r0)
    dadd r2, r1, r1
    halt
)");

	std::string error;
	check(sim.loadFile(path, &error) == LoadResult::Success,
	      "carga del programa de StepOutcome: " + error);
	sim.setForwarding(false);

	bool sawRaw = false;
	for (int i = 0; i < 100 && !sim.halted(); ++i)
	{
		const StepOutcome outcome = sim.step();
		for (const SimulationEvent& event : outcome.events)
		{
			if (event.kind == SimulationEventKind::DataHazard &&
			    event.status == PipelineStatus::Raw &&
			    event.unit == PipelineUnit::Id &&
			    event.reg == 1)
				sawRaw = true;
		}
	}

	check(sawRaw, "StepOutcome debe reportar el RAW de ID en eventos");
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

	sim.setRegisterValue(3, 0x1122334455667788ull);
	check(sim.cpu().rreg[3].val == 0x1122334455667788ull &&
	      sim.cpu().wreg[3].val == 0x1122334455667788ull,
	      "setRegisterValue debe actualizar rreg y wreg");

	sim.writeData64(8, 0x0123456789abcdefull);
	check(pack(&sim.cpu().data[8]) == 0x0123456789abcdefull,
	      "writeData64 debe escribir en memoria");
	check(sim.cpu().dstat[8] == WRITTEN && sim.cpu().dstat[15] == WRITTEN,
	      "writeData64 debe marcar los bytes escritos");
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
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga del programa de opciones: " + error);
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

void testCallLinkDelaySlot()
{
	const std::string jalSource = R"(
.code
jal sub
daddi r5, r5, 1
halt
sub:
    daddi $v0, $0, 5
    jr $ra
    daddi r6, r6, 1
)";

	const std::string jalrSource = R"(
.code
daddi $t0, $0, 16
jalr $t0
daddi r5, r5, 1
halt
sub:
    daddi $v0, $0, 5
    jr $ra
    daddi r6, r6, 1
)";

	const std::string nestedSource = R"(
.code
daddi $sp, $0, 0x100
jal outer
daddi r8, r8, 1
halt
outer:
    sd $ra, 0($sp)
    daddi $sp, $sp, 8
    jal inner
    daddi r9, r9, 1
    daddi $sp, $sp, -8
    ld $ra, 0($sp)
    jr $ra
    daddi r10, r10, 1
inner:
    daddi $v0, $v0, 3
    jr $ra
    daddi r11, r11, 1
)";

	for (int delay = 0; delay <= 1; ++delay)
	{
		for (int btb = 0; btb <= 1; ++btb)
		{
			for (int forwarding = 0; forwarding <= 1; ++forwarding)
			{
				const bool delaySlot = delay != 0;
				const bool useBtb = btb != 0;
				const bool useForwarding = forwarding != 0;
				const std::string config =
					" (delay=" + std::to_string(delaySlot) +
					", btb=" + std::to_string(useBtb) +
					", forwarding=" + std::to_string(useForwarding) + ")";

				const CallRun jal = runCallProgram(jalSource, delaySlot, useBtb,
				                                   useForwarding);
				check(jal.loaded, "carga de jal" + config + ": " + jal.error);
				if (jal.loaded)
				{
					check(jal.halted, "jal debe terminar" + config);
					check(jal.ra == (delaySlot ? 8u : 4u),
					      "jal debe enlazar al retorno correcto" + config +
					      ", obtenido " + std::to_string(jal.ra));
					check(jal.r5 == 1,
					      "el delay slot de jal debe ejecutarse una vez" + config +
					      ", obtenido r5=" + std::to_string(jal.r5));
					check(jal.r6 == (delaySlot ? 1u : 0u),
					      "el delay slot de jr debe ejecutarse según el modo" + config +
					      ", obtenido r6=" + std::to_string(jal.r6));
					check(jal.v0 == 5,
					      "la subrutina de jal debe ejecutarse" + config);
				}

				const CallRun jalr = runCallProgram(jalrSource, delaySlot, useBtb,
				                                    useForwarding);
				check(jalr.loaded, "carga de jalr" + config + ": " + jalr.error);
				if (jalr.loaded)
				{
					check(jalr.halted, "jalr debe terminar" + config);
					check(jalr.ra == (delaySlot ? 12u : 8u),
					      "jalr debe enlazar al retorno correcto" + config +
					      ", obtenido " + std::to_string(jalr.ra));
					check(jalr.r5 == 1,
					      "el delay slot de jalr debe ejecutarse una vez" + config +
					      ", obtenido r5=" + std::to_string(jalr.r5));
					check(jalr.r6 == (delaySlot ? 1u : 0u),
					      "el delay slot de jr debe ejecutarse según el modo" + config +
					      ", obtenido r6=" + std::to_string(jalr.r6));
					check(jalr.v0 == 5,
					      "la subrutina de jalr debe ejecutarse" + config);
				}

				const CallRun nested = runCallProgram(nestedSource, delaySlot,
				                                      useBtb, useForwarding);
				check(nested.loaded,
				      "carga de llamadas anidadas" + config + ": " + nested.error);
				if (nested.loaded)
				{
					check(nested.halted,
					      "las llamadas anidadas deben terminar" + config);
					check(nested.ra == (delaySlot ? 12u : 8u),
					      "las llamadas anidadas deben restaurar el retorno" + config +
					      ", obtenido " + std::to_string(nested.ra));
					check(nested.r8 == 1 && nested.r9 == 1,
					      "los delay slots de llamada deben ejecutarse una vez" + config +
					      ", obtenido r8=" + std::to_string(nested.r8) +
					      " r9=" + std::to_string(nested.r9));
					check(nested.r10 == (delaySlot ? 1u : 0u) &&
					      nested.r11 == (delaySlot ? 1u : 0u),
					      "los delay slots de retorno deben ejecutarse según el modo" +
					      config + ", obtenido r10=" + std::to_string(nested.r10) +
					      " r11=" + std::to_string(nested.r11));
					check(nested.v0 == 3,
					      "la llamada anidada debe producir 3" + config);
				}
			}
		}
	}
}

void testDelaySlotUnpredictable()
{
	struct Case
	{
		const char* name;
		const char* source;
		WORD32 eventAddress;
		WORD64 r4WithoutDelaySlot;
		WORD64 r5WithoutDelaySlot;
	};

	const Case cases[] = {
		{"branch en slot de branch", R"(
.code
daddi r1, r0, 1
daddi r2, r0, 1
beq r1, r2, target
beq r0, r0, other
daddi r3, r0, 99
other:
daddi r4, r0, 77
halt
target:
daddi r5, r0, 5
halt
)", 12, 0, 5},
		{"branch no tomado en slot de branch", R"(
.code
daddi r1, r0, 1
daddi r2, r0, 2
beq r1, r2, target
beq r0, r0, other
daddi r3, r0, 99
other:
daddi r4, r0, 77
halt
target:
daddi r5, r0, 5
halt
)", 12, 77, 0},
		{"jump en slot de jump", R"(
.code
j target
j other
other:
daddi r4, r0, 77
halt
target:
daddi r5, r0, 5
halt
)", 4, 0, 5},
		{"jr en slot de jal", R"(
.code
daddi r1, r0, 28
jal sub
jr r1
halt
sub:
daddi r5, r0, 5
jr $ra
nop
target:
daddi r4, r0, 77
halt
)", 8, 77, 5},
		{"branch en slot de jal", R"(
.code
jal sub
beq r0, r0, target
halt
sub:
daddi r5, r0, 5
jr $ra
nop
target:
daddi r4, r0, 77
halt
)", 4, 77, 5},
	};

	for (const Case& item : cases)
	{
		const std::string name = item.name;

		const DelaySlotRun on = runDelaySlotProgram(item.source, true);
		check(on.loaded, "carga de " + name + ": " + on.error);
		if (on.loaded)
		{
			check(on.halted, "debe detenerse con delay slot: " + name);
			check(on.sawUnpredictable,
			      "debe reportar UNPREDICTABLE con delay slot: " + name);
			check(on.eventAddress == item.eventAddress,
			      "el evento debe apuntar al delay slot: " + name +
			      ", obtenido " + std::to_string(on.eventAddress));
			check(on.r4 == 0 && on.r5 == 0,
			      "el delay slot ilegal no debe ejecutar el destino: " + name +
			      ", r4=" + std::to_string(on.r4) +
			      " r5=" + std::to_string(on.r5));
		}

		const DelaySlotRun off = runDelaySlotProgram(item.source, false);
		check(off.loaded, "carga sin delay slot de " + name + ": " + off.error);
		if (off.loaded)
		{
			check(off.halted, "debe terminar sin delay slot: " + name);
			check(!off.sawUnpredictable,
			      "no debe reportar UNPREDICTABLE sin delay slot: " + name);
			check(off.r4 == item.r4WithoutDelaySlot &&
			      off.r5 == item.r5WithoutDelaySlot,
			      "sin delay slot debe continuar normalmente: " + name +
			      ", r4=" + std::to_string(off.r4) +
			      " r5=" + std::to_string(off.r5));
		}
	}

	// halt en el delay slot sigue siendo legal: se ejecuta y termina antes
	// de entrar a la subrutina.  Es el caso que se usa en las prácticas para
	// comparar el comportamiento con y sin delay slot.
	const std::string haltSource = R"(
.code
jal sub
halt
sub:
daddi r5, r0, 5
jr $ra
nop
)";

	const DelaySlotRun haltOn = runDelaySlotProgram(haltSource, true);
	check(haltOn.loaded, "carga de halt en delay slot: " + haltOn.error);
	if (haltOn.loaded)
	{
		check(haltOn.halted, "halt en el delay slot debe terminar");
		check(!haltOn.sawUnpredictable,
		      "halt en el delay slot no debe ser UNPREDICTABLE");
		check(haltOn.r5 == 0,
		      "halt en el delay slot no debe entrar a la subrutina");
	}

	const DelaySlotRun haltOff = runDelaySlotProgram(haltSource, false);
	check(haltOff.loaded, "carga de halt sin delay slot: " + haltOff.error);
	if (haltOff.loaded)
	{
		check(haltOff.halted, "halt sin delay slot debe terminar");
		check(!haltOff.sawUnpredictable,
		      "halt sin delay slot no debe ser UNPREDICTABLE");
		check(haltOff.r5 == 5,
		      "sin delay slot la subrutina debe ejecutarse antes del retorno");
	}
}

void testFatalRuntimeErrors()
{
	// Overflow: la instrucción que trapea no debe escribir su destino.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
daddi r1, r0, -1
dsrl r1, r1, 1
daddi r2, r0, 9
dadd r2, r1, r1
daddi r3, r0, 7
halt
)");
		check(run.loaded, "carga del programa con overflow: " + run.error);
		check(run.halted, "el overflow debe detener la simulación");
		check(hasEvent(run, SimulationEventKind::IntegerOverflow),
		      "el overflow debe emitir IntegerOverflow");
		check(run.regs[2] == 9,
		      "el destino del dadd con overflow no debe modificarse, obtenido " +
		      std::to_string(run.regs[2]));
	}

	// División entera por cero: UNPREDICTABLE, se detiene y no escribe rd.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
daddi r1, r0, 1
daddi r2, r0, 0
daddi r3, r0, 9
ddiv r3, r1, r2
halt
)");
		check(run.loaded, "carga del programa con ddiv por cero: " + run.error);
		check(run.halted, "la división entera por cero debe detener la simulación");
		check(hasEvent(run, SimulationEventKind::UnpredictableDivision),
		      "la división entera por cero debe emitir UNPREDICTABLE");
		check(run.regs[3] == 9,
		      "el destino del ddiv por cero no debe modificarse, obtenido " +
		      std::to_string(run.regs[3]));
	}

	// Load desalineado: Address Error fatal y sin escritura del destino.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
daddi r2, r0, 9
ld r2, 1(r0)
halt
)");
		check(run.loaded, "carga del programa con load desalineado: " + run.error);
		check(run.halted, "el acceso desalineado debe detener la simulación");
		check(hasEvent(run, SimulationEventKind::MisalignedMemory),
		      "el acceso desalineado debe emitir MisalignedMemory");
		check(run.regs[2] == 9,
		      "el destino del load desalineado no debe modificarse, obtenido " +
		      std::to_string(run.regs[2]));
	}

	// Dirección de datos inexistente: fatal y sin escritura del destino.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
daddi r2, r0, 9
ld r2, 16384(r0)
halt
)");
		check(run.loaded, "carga del programa con dirección inválida: " + run.error);
		check(run.halted, "una dirección de datos inválida debe detener la simulación");
		check(hasEvent(run, SimulationEventKind::NoSuchDataMemory),
		      "la dirección inválida debe emitir NoSuchDataMemory");
		check(run.regs[2] == 9,
		      "el destino del load inválido no debe modificarse, obtenido " +
		      std::to_string(run.regs[2]));
	}

	// Dirección de código inexistente: fatal.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
daddi r1, r0, 16384
jr r1
halt
)");
		check(run.loaded, "carga del programa con dirección de código inválida: " + run.error);
		check(run.halted, "una dirección de código inválida debe detener la simulación");
		check(hasEvent(run, SimulationEventKind::NoSuchCodeMemory),
		      "la dirección de código inválida debe emitir NoSuchCodeMemory");
	}

	// Memoria no inicializada: es un evento, pero la CPU sigue ejecutando.
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.code
ld r1, 0(r0)
daddi r2, r0, 7
halt
)");
		check(run.loaded, "carga del programa con memoria no inicializada: " + run.error);
		check(run.halted, "el programa con memoria no inicializada debe terminar");
		check(hasEvent(run, SimulationEventKind::UninitializedMemory),
		      "leer memoria no inicializada debe emitir el evento");
		check(run.regs[2] == 7,
		      "la ejecución debe continuar después de memoria no inicializada");
	}

	// División FP por cero: evento no fatal y resultado IEEE (±infinito/NaN).
	{
		const RuntimeErrorRun run = runRuntimeErrorProgram(R"(
.data
zero: .double 0.0
one: .double 1.0
.text
l.d f0, zero(r0)
l.d f1, one(r0)
div.d f2, f1, f0
daddi r2, r0, 7
halt
)");
		check(run.loaded, "carga del programa con división FP por cero: " + run.error);
		check(run.halted, "el programa con división FP por cero debe terminar");
		check(hasEvent(run, SimulationEventKind::DivideByZero),
		      "la división FP por cero debe emitir el evento DivideByZero");
		check(run.regs[2] == 7,
		      "la división FP por cero no debe detener la ejecución");
		DOUBLE64 fpResult;
		fpResult.u = run.regs[FpRegisterOffset + 2];
		check(std::isinf(fpResult.d),
		      "la división FP por cero debe producir infinito según IEEE");
	}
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
	check(sim.loadFile(path, &error) == LoadResult::Success,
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

void testDmulLoadWaw()
{
	// Regresión: un load que escribe el mismo registro que un dmul todavía
	// en vuelo debe esperar.  Si no se detecta el WAW, el dmul pisa el valor
	// cargado desde memoria.
	const std::string source = R"(
.data
val: .word 7
.text
    dmul r1, r2, r3
    ld r1, val(r0)
    halt
)";

	for (int forwarding = 0; forwarding <= 1; ++forwarding)
	{
		Simulator sim;
		const auto path = writeProgram("dmul_load_waw", source);
		std::string error;
		check(sim.loadFile(path, &error) == LoadResult::Success,
		      "carga del programa dmul/load: " + error);
		sim.setForwarding(forwarding != 0);
		runToHalt(sim);
		check(sim.halted(), "el programa dmul/load debe terminar");
		check(sim.stats().waw_stalls > 0,
		      "dmul seguido de load al mismo registro debe producir un WAW");
		check(sim.cpu().rreg[1].val == 7,
		      "el load debe ser el último escritor de r1, obtenido " +
		      std::to_string(sim.cpu().rreg[1].val));
		std::filesystem::remove(path);
	}
}



bool historyHasStageCause(const Simulator& sim, WORD32 ir, Stage stage, PipelineStatus cause)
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

void testFpStoreStageStalls()
{
	// Caracterización del caso del issue #5: el store espera al productor
	// primero en ID y después en EX.  El dato se consume en MEM, pero los
	// interlocks tempranos evitan que el store ocupe EX/MEM mientras espera.
	const std::string source = R"(
.data
n1: .double 9.13
n2: .double 6.58
res1: .double 0.0
res2: .double 0.0
.code
l.d f1, n1(r0)
l.d f2, n2(r0)
add.d f3, f2, f1
mul.d f1, f2, f1
mul.d f4, f2, f1
s.d f3, res1(r0)
s.d f4, res2(r0)
halt
)";

	Simulator sim;
	std::string error;
	check(sim.loadText(source, {}, &error) == LoadResult::Success,
	      "carga del programa de store FP: " + error);
	sim.setForwarding(true);
	runToHalt(sim);
	check(sim.halted(), "el programa de store FP debe terminar");
	check(sim.stats().raw_stalls > 0,
	      "el store FP debe mostrar atascos RAW");

	check(historyHasStageCause(sim, 0x18, Stage::Decode, PipelineStatus::Raw),
	      "s.d f4 debe mostrar RAW en ID");
	check(historyHasStageCause(sim, 0x18, Stage::IntEx, PipelineStatus::Raw),
	      "s.d f4 debe mostrar RAW en EX");

	DOUBLE64 res1;
	DOUBLE64 res2;
	res1.u = pack(&sim.cpu().data[16]);
	res2.u = pack(&sim.cpu().data[24]);
	check(std::abs(res1.d - 15.71) < 1e-6,
	      "res1 debe ser 15.71, obtenido " + std::to_string(res1.d));
	check(std::abs(res2.d - 395.296132) < 1e-6,
	      "res2 debe ser 395.296132, obtenido " + std::to_string(res2.d));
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
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga de stall en ID: " + error);
		sim.setForwarding(false);
		runToHalt(sim);
		check(sim.halted(), "el programa de stall en ID debe terminar");
		check(historyHasStageCause(sim, 4, Stage::Decode, PipelineStatus::Raw),
		      "sin forwarding el RAW debe aparecer en ID");
		check(!historyHasStageCause(sim, 4, Stage::IntEx, PipelineStatus::Raw),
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
		check(sim.loadFile(path, &error) == LoadResult::Success, "carga de stall en EX: " + error);
		sim.setForwarding(true);
		runToHalt(sim);
		check(sim.halted(), "el programa de stall en EX debe terminar");
		check(historyHasStageCause(sim, 4, Stage::IntEx, PipelineStatus::Raw),
		      "con forwarding el RAW debe aparecer en EX");
		check(!historyHasStageCause(sim, 4, Stage::Decode, PipelineStatus::Raw),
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
	check(sim.loadFile(path, &error) == LoadResult::Success,
	      "carga del programa con atasco estructural FP: " + error);
	sim.setForwarding(true);
	runToHalt(sim);
	check(sim.halted(), "el programa FP debe terminar");
	check(sim.stats().structural_stalls > 0,
	      "el cruce con la unidad FP debe producir un atasco estructural real");
	check(historyHasStageCause(sim, 0x0c, Stage::IntEx, PipelineStatus::Structural),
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
		check(sim.loadFile(path, &error) == LoadResult::Success,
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
		check(sim.loadFile(path, &error) == LoadResult::Success,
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
	auto cell = [&history](int index, Stage stage, PipelineStatus cause = PipelineStatus::Ok, int substage = 0) {
		history.status[index].stage = stage;
		history.status[index].substage = static_cast<BYTE>(substage);
		history.status[index].cause = cause;
	};

	// Sin atascos: una etiqueta por etapa.
	cell(0, Stage::Fetch); cell(1, Stage::Decode); cell(2, Stage::IntEx);
	cell(3, Stage::Memory); cell(4, Stage::WriteBack);
	check(cycleCellLabel(history, 0) == "IF", "etiqueta IF");
	check(cycleCellLabel(history, 1) == "ID", "etiqueta ID");
	check(cycleCellLabel(history, 2) == "EX", "etiqueta EX");
	check(cycleCellLabel(history, 3) == "Mem", "etiqueta Mem");
	check(cycleCellLabel(history, 4) == "WB", "etiqueta WB");

	// Atasco en ID: los RAW van antes y la etiqueta ID al final.
	record idStall{};
	history = idStall;
	cell(0, Stage::Fetch); cell(1, Stage::Decode); cell(2, Stage::Decode, PipelineStatus::Raw);
	cell(3, Stage::Decode, PipelineStatus::Raw); cell(4, Stage::IntEx); cell(5, Stage::Memory); cell(6, Stage::WriteBack);
	check(cycleCellLabel(history, 0) == "IF", "ID: IF");
	check(cycleCellLabel(history, 1) == "Raw", "ID: primer RAW");
	check(cycleCellLabel(history, 2) == "Raw", "ID: segundo RAW");
	check(cycleCellLabel(history, 3) == "ID", "ID: etiqueta al final");
	check(cycleCellLabel(history, 4) == "EX", "ID: EX");

	// Atasco en EX: mismo criterio.
	record exStall{};
	history = exStall;
	cell(0, Stage::Fetch); cell(1, Stage::Decode); cell(2, Stage::IntEx);
	cell(3, Stage::IntEx, PipelineStatus::Raw); cell(4, Stage::Memory); cell(5, Stage::WriteBack);
	check(cycleCellLabel(history, 2) == "Raw", "EX: RAW antes");
	check(cycleCellLabel(history, 3) == "EX", "EX: etiqueta al final");

	// Atasco en MEM: mismo criterio.
	record memStall{};
	history = memStall;
	cell(0, Stage::Decode); cell(1, Stage::Memory); cell(2, Stage::Memory, PipelineStatus::Raw);
	cell(3, Stage::WriteBack);
	check(cycleCellLabel(history, 1) == "Raw", "MEM: RAW antes");
	check(cycleCellLabel(history, 2) == "Mem", "MEM: etiqueta al final");

	// IF esperando a ID no es un atasco visible: no debe mostrar Stl.
	record ifWait{};
	history = ifWait;
	cell(0, Stage::Fetch); cell(1, Stage::Fetch, PipelineStatus::Stalled); cell(2, Stage::Fetch, PipelineStatus::Stalled);
	cell(3, Stage::Decode);
	check(cycleCellLabel(history, 0) == "IF", "IF: etiqueta de etapa");
	check(cycleCellLabel(history, 1).empty(), "IF: espera sin Stl");
	check(cycleCellLabel(history, 2).empty(), "IF: espera sin Stl");

	// Subetapas FP: se conserva M0/M1 y el RAW queda antes de M0.
	record fpStall{};
	history = fpStall;
	cell(0, Stage::MulEx, PipelineStatus::Ok, 0); cell(1, Stage::MulEx, PipelineStatus::Raw, 0);
	cell(2, Stage::MulEx, PipelineStatus::Ok, 1); cell(3, Stage::Memory);
	check(cycleCellLabel(history, 0) == "Raw", "MUL: RAW antes de M0");
	check(cycleCellLabel(history, 1) == "M0", "MUL: M0 al final");
	check(cycleCellLabel(history, 2) == "M1", "MUL: siguiente subetapa");

	// Dos RAW reales más un stall de branch no deben mostrar tres RAW.
	record mixedStall{};
	history = mixedStall;
	cell(0, Stage::Fetch); cell(1, Stage::Decode); cell(2, Stage::Decode, PipelineStatus::Raw);
	cell(3, Stage::Decode, PipelineStatus::Raw); cell(4, Stage::Decode, PipelineStatus::BranchTakenStall);
	cell(5, Stage::IntEx);
	check(cycleCellLabel(history, 1) == "ID", "mixto: ID al inicio del tramo");
	check(cycleCellLabel(history, 2) == "Raw", "mixto: primer RAW real");
	check(cycleCellLabel(history, 3) == "Raw", "mixto: segundo RAW real");
	check(cycleCellLabel(history, 4) == "BTS", "mixto: BTS al final");

	// Un atasco estructural real sí se muestra como Str.
	record structuralStall{};
	history = structuralStall;
	cell(0, Stage::IntEx); cell(1, Stage::IntEx, PipelineStatus::Structural); cell(2, Stage::Memory);
	check(cycleCellLabel(history, 0) == "Str", "EX: Str antes");
	check(cycleCellLabel(history, 1) == "EX", "EX: etiqueta después de Str");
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
	check(sim.loadFile(path, &error) == LoadResult::Success, "carga mem_model: " + error);
	runToHalt(sim);
	check(sim.halted(), "mem_model debe terminar");
	check(sim.cpu().rreg[2].val == 0x34, "lb debe leer el byte escrito");
	check(sim.cpu().rreg[3].val == 0x34, "ld debe leer el doubleword escrito");
	check(sim.cpu().data.size() == sim.dataSize(), "data span debe cubrir toda la memoria de datos");
	check(sim.terminal().screen().size() == static_cast<std::size_t>(GBYTES), "screen span debe cubrir la terminal gráfica");
	std::filesystem::remove(path);
}

} // namespace qtmips64::tests
