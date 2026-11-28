// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <string>

namespace qtmips64 {

void Simulator::check_stalls(const int status, const char* str, const int rawreg, std::string& txt)
{
	if (!stats_.countDataHazard(status)) return;

	const char* hazard = status == RAW ? "RAW" : status == WAW ? "WAW" : "WAR";
	std::string mess = "  Atasco " + std::string(hazard) + " en " + std::string(str) + " (";
	mess += rawreg < 32 ? "R" + std::to_string(rawreg)
	                    : "F" + std::to_string(rawreg - 32);
	mess += ")";
	txt += mess;
}

void Simulator::process_result(const RESULT* result, const BOOL show)
{
	std::string txt;

	if (result->WB == OK || result->WB == HALTED) stats_.countInstruction();
	if (!delaySlot_ && result->ID == BRANCH_TAKEN_STALL)
	{
		stats_.countBranchTakenStall();
		txt += "  Atasco Branch Taken";
	}
	if (result->ID == BRANCH_MISPREDICTED_STALL)
	{
		stats_.countBranchMispredictionStall();
		txt += "  Atasco Branch Misprediction";
	}

	if (result->MEM == LOADS || result->MEM == DATA_ERR) stats_.countLoad();
	if (result->MEM == STORES) stats_.countStore();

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
			stats_.countStructuralStall();
			txt += "  Atasco Estructural en EX";
		}
		if (result->DIVIDER == STALLED)
		{
			stats_.countStructuralStall();
			txt += "  Atasco Estructural en FP-DIV";
		}
		if (result->MULTIPLIER[mulLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			txt += "  Atasco Estructural en FP-MUL";
		}
		if (result->ADDER[addLatency_ - 1] == STALLED)
		{
			stats_.countStructuralStall();
			txt += "  Atasco Estructural en FP-ADD";
		}
	}
	if (result->IF == NO_SUCH_CODE_MEMORY)
	{
		txt += "  No existe esa dirección de código!";
		cpu_.status = HALTED;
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
		statusText_ = txt.empty() ? "Listo" : txt;
}

} // namespace qtmips64
