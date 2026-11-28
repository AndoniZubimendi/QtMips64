// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <string>

namespace qtmips64 {

Simulator::Simulator()
{
	init_processor(&cpu, static_cast<int>(CODESIZE), static_cast<int>(DATASIZE));
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));

	allocateMemory();

	cpu.status = RUNNING;
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;

	clear();
	statusText = "Listo";
}

Simulator::~Simulator() = default;

void Simulator::allocateMemory()
{
	codeMem_.assign(CODESIZE, 0);
	cstatMem_.assign(CODESIZE, 0);
	dataMem_.assign(DATASIZE, 0);
	dstatMem_.assign(DATASIZE, 0);
	screenMem_.assign(GBYTES, MIPS_WHITE);

	codelines.assign(CODESIZE / 4, std::string());
	assembly.assign(CODESIZE / 4, std::string());
	mnemonic.assign(CODESIZE / 4, std::string());
	datalines.assign(DATASIZE / STEP, std::string());

	cpu.codesize = CODESIZE;
	cpu.datasize = DATASIZE;
	bindProcessorPointers();
}

void Simulator::bindProcessorPointers()
{
	cpu.code = codeMem_;
	cpu.cstat = cstatMem_;
	cpu.data = dataMem_;
	cpu.dstat = dstatMem_;
	cpu.screen = screenMem_;
}

void Simulator::clear()
{
	cycles = instructions = loads = stores = 0;
	branch_taken_stalls = branch_misprediction_stalls = 0;
	raw_stalls = waw_stalls = war_stalls = structural_stalls = 0;
	cpu.PC = 0;
	entries = 1;
	offset = 0;
	history[0].IR = 0;
	history[0].start_cycle = 0;
	history[0].status[0].stage = IFETCH;
	history[0].status[0].substage = 0;
	history[0].status[0].cause = 0;
	multi = 5;
	stall_type = stalls = amount = 0;
}

void Simulator::resetState()
{
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));

	cpu.PC = 0;
	for (unsigned i = 0; i < 64; i++)
	{
		cpu.rreg[i].val = cpu.wreg[i].val = 0;
		cpu.rreg[i].source = cpu.wreg[i].source = FROM_REGISTER;
	}
	std::fill(cstatMem_.begin(), cstatMem_.end(), BYTE(0));
	cpu.status = RUNNING;
	clear();
	for (unsigned i = 0; i < 16; i++) cpu.mm[i] = 0;
	std::fill(screenMem_.begin(), screenMem_.end(), MIPS_WHITE);
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;
	inputLine_.clear();
	statusText = "Listo";
	errorText_.clear();
}

void Simulator::reset()
{
	resetState();
}

void Simulator::fullReset()
{
	std::fill(dataMem_.begin(), dataMem_.end(), BYTE(0));
	std::fill(dstatMem_.begin(), dstatMem_.end(), BYTE(0));
	for (auto& line : datalines) line.clear();
	resetState();
}

void Simulator::setArchitecture(unsigned codeBits, unsigned dataBits,
                                 unsigned addLatency, unsigned mulLatency,
                                 unsigned divLatency)
{
	CODESIZE = 1u << std::clamp(codeBits, 8u, 13u);
	DATASIZE = 1u << std::clamp(dataBits, 4u, 11u);
	ADD_LATENCY = std::clamp(addLatency, 2u, 8u);
	MUL_LATENCY = std::clamp(mulLatency, 2u, 8u);
	DIV_LATENCY = std::clamp(divLatency, 10u, 30u);

	forwarding = true;
	delay_slot = false;
	branch_target_buffer = false;

	init_processor(&cpu, static_cast<int>(CODESIZE), static_cast<int>(DATASIZE));
	init_pipeline(&pipe, static_cast<int>(ADD_LATENCY),
	              static_cast<int>(MUL_LATENCY), static_cast<int>(DIV_LATENCY));
	allocateMemory();
	clear();
	codeptr = dataptr = code_symptr = data_symptr = 0;
	CODEORDATA = 0;
	cpu.status = RUNNING;
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;
	cpu.fp_cc = FALSE;
	for (unsigned i = 0; i < 16; i++) cpu.mm[i] = 0;
	inputLine_.clear();
	statusText = "Arquitectura actualizada";
}

void Simulator::toggleBreakpoint(WORD32 address)
{
	if (address >= CODESIZE) return;
	if ((cpu.cstat[address] & 1) == 0)
	{
		statusText = "Asignando Break-Point";
		cpu.cstat[address] |= 1;
	}
	else
	{
		statusText = "Eliminando Break-Point";
		cpu.cstat[address] &= 0xfe;
	}
}

int Simulator::one_cycle(pipeline* pipearg, processor* cpuarg, BOOL show)
{
	int status = 0;
	RESULT result{};

	if (cpuarg->status == HALTED) return HALTED;

	status = clock_tick(pipearg, cpuarg, forwarding, delay_slot,
	                    branch_target_buffer, &result);

	cycles++;
	process_result(&result, show);
	update_history(pipearg, cpuarg, &result);
	if (update_io(cpuarg)) return WAITING_FOR_INPUT;
	if (status == HALTED)
	{
		cpuarg->status = HALTED;
		return HALTED;
	}

	return status;
}

int Simulator::step(bool showStatus)
{
	if (cpu.status == HALTED)
	{
		if (showStatus) statusText = "Simulación finalizada";
		return HALTED;
	}

	int status = one_cycle(&pipe, &cpu, showStatus ? TRUE : FALSE);
	if (status == WAITING_FOR_INPUT)
		statusText = "Esperando Entrada";
	return status;
}

int Simulator::stepMulti(int count, bool showStatus)
{
	int status = 0;
	simulation_running = true;
	for (int i = 0; i < count - 1; i++)
	{
		status = one_cycle(&pipe, &cpu, FALSE);
		if (status) break;
	}
	if (status == 0)
		status = one_cycle(&pipe, &cpu, showStatus ? TRUE : FALSE);

	if (status == WAITING_FOR_INPUT)
		statusText = "Esperando Entrada";

	simulation_running = false;
	return status;
}

} // namespace qtmips64
