// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "test_common.h"

#include "history.h"
#include "simulator.h"
#include "packing.h"

using namespace qtmips64;
using namespace qtmips64::tests;

namespace qtmips64::tests {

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
