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

void Simulator::check_stalls(int status, const char* str, int rawreg, std::string& txt)
{
	std::string mess;
	if (status == RAW)
	{
		raw_stalls++;
		mess = "  Atasco RAW en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
	if (status == WAW)
	{
		waw_stalls++;
		mess = "  Atasco WAW en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
	if (status == WAR)
	{
		war_stalls++;
		mess = "  Atasco WAR en " + std::string(str) + " (";
		mess += rawreg < 32 ? "R" + std::to_string(rawreg)
		                    : "F" + std::to_string(rawreg - 32);
		mess += ")";
		txt += mess;
	}
}

void Simulator::process_result(RESULT* result, BOOL show)
{
	std::string txt;

	if (result->WB == OK || result->WB == HALTED) instructions++;
	if (!delay_slot && result->ID == BRANCH_TAKEN_STALL)
	{
		branch_taken_stalls++;
		txt += "  Atasco Branch Taken";
	}
	if (result->ID == BRANCH_MISPREDICTED_STALL)
	{
		branch_misprediction_stalls++;
		txt += "  Atasco Branch Misprediction";
	}

	if (result->MEM == LOADS || result->MEM == DATA_ERR) loads++;
	if (result->MEM == STORES) stores++;

	check_stalls(result->ID, "ID", result->idrr, txt);
	check_stalls(result->EX, "EX", result->exrr, txt);
	check_stalls(result->ADDER[0], "ADD", result->addrr, txt);
	check_stalls(result->MULTIPLIER[0], "MUL", result->mulrr, txt);
	check_stalls(result->DIVIDER, "DIV", result->divrr, txt);
	check_stalls(result->MEM, "MEM", result->memrr, txt);

	if (result->MEM != RAW)
	{
		// WinMIPS64 oficial no cuenta los STALLED de ID como estructurales:
		// son backpressure de un atasco de datos en EX/MEM.
		if (result->EX == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en EX";
		}
		if (result->DIVIDER == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-DIV";
		}
		if (result->MULTIPLIER[MUL_LATENCY - 1] == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-MUL";
		}
		if (result->ADDER[ADD_LATENCY - 1] == STALLED)
		{
			structural_stalls++;
			txt += "  Atasco Estructural en FP-ADD";
		}
	}
	if (result->IF == NO_SUCH_CODE_MEMORY)
	{
		txt += "  No existe esa dirección de código!";
		cpu.status = HALTED;
	}
	if (result->EX == INTEGER_OVERFLOW)
		txt += "  Desbordamiento de número entero!";
	if (result->DIVIDER == DIVIDE_BY_ZERO)
		txt += "  División por Cero en DIV!";
	if (result->MEM == DATA_ERR)
		txt += "  Memoria no inicializada en MEM!";
	if (result->MEM == NO_SUCH_DATA_MEMORY)
		txt += "  No existe esa dirección de datos!";
	if (result->MEM == DATA_MISALIGNED)
		txt += "  Error Fatal - LOAD/STORE de memoria mal alineado!";

	if (show)
		statusText = txt.empty() ? "Listo" : txt;
}

static bool isDataHazard(int status)
{
	return status == RAW || status == WAW || status == WAR;
}

// Un STALLED en ID suele ser backpressure de un atasco de datos en una etapa
// posterior.  Para el gráfico de ciclos conviene conservar el RAW/WAW/WAR real
// en lugar del STALLED genérico.
static int idHistoryCause(const RESULT* result)
{
	if (result->ID != STALLED) return result->ID;

	if (isDataHazard(result->EX)) return result->EX;
	if (isDataHazard(result->MEM)) return result->MEM;
	if (isDataHazard(result->DIVIDER)) return result->DIVIDER;

	for (int i = 0; i < 10; ++i)
	{
		if (isDataHazard(result->ADDER[i])) return result->ADDER[i];
		if (isDataHazard(result->MULTIPLIER[i])) return result->MULTIPLIER[i];
	}
	return STALLED;
}

void Simulator::update_history(pipeline* pipearg, processor* cpuarg, RESULT* result)
{
	int substage, stage;
	unsigned int i, cc;
	WORD32 previous;
	BOOL passed;
	const int idCause = idHistoryCause(result);

	if (result->MEM != RAW)
	{
		if (result->EX == STALLED) result->EX = STRUCTURAL;
		if (result->DIVIDER == STALLED) result->DIVIDER = STRUCTURAL;
		if (result->MULTIPLIER[MUL_LATENCY - 1] == STALLED)
			result->MULTIPLIER[MUL_LATENCY - 1] = STRUCTURAL;
		if (result->ADDER[ADD_LATENCY - 1] == STALLED)
			result->ADDER[ADD_LATENCY - 1] = STRUCTURAL;
	}

	for (i = 0; i < entries; i++)
	{
		previous = history[i].IR;
		cc = cycles - history[i].start_cycle;
		if (cc == 0 || cc >= 500) continue; // guard against history overflow
		stage = history[i].status[cc - 1].stage;
		substage = history[i].status[cc - 1].substage;

		switch (stage)
		{
		case IFETCH:
			if (pipearg->if_id.active)
			{
				if (pipearg->if_id.IR == previous)
				{
					history[i].status[cc].stage = IDECODE;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = IFETCH;
					history[i].status[cc].cause = static_cast<BYTE>(result->IF);
				}
			}
			else
			{
				history[i].status[cc].stage = 0;
				history[i].status[cc].cause = 0;
			}
			break;
		case IDECODE:
			passed = FALSE;
			if (pipearg->integer.active && pipearg->integer.IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = INTEX;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->m[0].active && pipearg->m[0].IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = MULEX;
				history[i].status[cc].substage = 0;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->a[0].active && pipearg->a[0].IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = ADDEX;
				history[i].status[cc].substage = 0;
				history[i].status[cc].cause = 0;
			}
			if (pipearg->div.active && pipearg->div.IR == previous &&
			    result->ID != STALLED)
			{
				passed = TRUE;
				history[i].status[cc].stage = DIVEX;
				history[i].status[cc].cause = 0;
			}
			if (!passed)
			{
				history[i].status[cc].stage = IDECODE;
				history[i].status[cc].cause = static_cast<BYTE>(idCause);
			}
			break;
		case INTEX:
			if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = INTEX;
				history[i].status[cc].cause = static_cast<BYTE>(result->EX);
			}
			break;

		case MULEX:
			if (substage == pipearg->MUL_LATENCY - 1)
			{
				if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
				{
					history[i].status[cc].stage = MEMORY;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->MULTIPLIER[MUL_LATENCY - 1]);
				}
			}
			else
			{
				if (pipearg->m[substage + 1].active &&
				    pipearg->m[substage + 1].IR == previous)
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = MULEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->MULTIPLIER[substage]);
				}
			}
			break;

		case ADDEX:
			if (substage == pipearg->ADD_LATENCY - 1)
			{
				if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
				{
					history[i].status[cc].stage = MEMORY;
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->ADDER[ADD_LATENCY - 1]);
				}
			}
			else
			{
				if (pipearg->a[substage + 1].active &&
				    pipearg->a[substage + 1].IR == previous)
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history[i].status[cc].cause = 0;
				}
				else
				{
					history[i].status[cc].stage = ADDEX;
					history[i].status[cc].substage = static_cast<BYTE>(substage);
					history[i].status[cc].cause =
						static_cast<BYTE>(result->ADDER[substage]);
				}
			}
			break;
		case DIVEX:
			if (pipearg->ex_mem.active && pipearg->ex_mem.IR == previous)
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = DIVEX;
				history[i].status[cc].cause = static_cast<BYTE>(result->DIVIDER);
			}
			break;

		case MEMORY:
			if (pipearg->mem_wb.active && pipearg->mem_wb.IR == previous)
			{
				history[i].status[cc].stage = WRITEB;
				history[i].status[cc].cause = 0;
			}
			else
			{
				history[i].status[cc].stage = MEMORY;
				history[i].status[cc].cause = static_cast<BYTE>(result->MEM);
			}
			break;

		case WRITEB:
			history[i].status[cc].stage = 0;
			history[i].status[cc].cause = 0;
			break;

		default:
			history[i].status[cc].stage = 0;
			history[i].status[cc].cause = 0;
		}
	}

	// make a new entry
	if ((result->ID == OK || result->ID == EMPTY ||
	     cpuarg->PC != history[entries - 1].IR) && pipearg->active &&
	    entries < 50)
	{
		history[entries].IR = cpuarg->PC;
		history[entries].status[0].stage = IFETCH;
		history[entries].status[0].cause = 0;
		history[entries].start_cycle = cycles;
		entries++;
	}
	if (entries == 50)
	{
		entries--;
		for (i = 0; i < entries; i++)
			history[i] = history[i + 1];
	}
}

} // namespace qtmips64
