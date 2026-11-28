// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "history.h"

namespace qtmips64 {

namespace {

const char* causeName(int cause)
{
	switch (cause)
	{
	case RAW: return "Raw";
	case WAW: return "Waw";
	case WAR: return "War";
	case STRUCTURAL: return "Str";
	case BRANCH_TAKEN_STALL: return "BTS";
	case BRANCH_MISPREDICTED_STALL: return "BMS";
	default: return "";
	}
}

bool isVisibleCause(int cause)
{
	const char* name = causeName(cause);
	return name[0] != '\0';
}

bool isDataCause(int cause)
{
	return cause == RAW || cause == WAW || cause == WAR || cause == STRUCTURAL;
}

bool sameStageRun(int stageA, int substageA, int stageB, int substageB)
{
	if (stageA != stageB) return false;
	if (stageA == MULEX || stageA == ADDEX)
		return substageA == substageB;
	return true;
}

std::string stageName(int stage, int substage)
{
	switch (stage)
	{
	case IFETCH: return "IF";
	case IDECODE: return "ID";
	case INTEX: return "EX";
	case MULEX: return "M" + std::to_string(substage);
	case ADDEX: return "A" + std::to_string(substage);
	case DIVEX: return "DIV";
	case MEMORY: return "Mem";
	case WRITEB: return "WB";
	default: return "";
	}
}


} // namespace

std::string cycleCellLabel(const record& history, int index)
{
	if (index < 0 || index >= static_cast<int>(sizeof(history.status) / sizeof(history.status[0])))
		return std::string();

	const entry& cell = history.status[index];
	if (cell.stage == 0) return std::string();

	const int maxIndex = static_cast<int>(sizeof(history.status) / sizeof(history.status[0])) - 1;
	int runStart = index;
	int runEnd = index;
	while (runStart > 0)
	{
		const entry& previous = history.status[runStart - 1];
		if (!sameStageRun(cell.stage, cell.substage, previous.stage, previous.substage))
			break;
		runStart--;
	}
	while (runEnd < maxIndex)
	{
		const entry& next = history.status[runEnd + 1];
		if (!sameStageRun(cell.stage, cell.substage, next.stage, next.substage))
			break;
		runEnd++;
	}

	int firstDataCause = 0;
	bool anyVisibleCause = false;
	for (int i = runStart; i <= runEnd; ++i)
	{
		const int c = history.status[i].cause;
		if (isVisibleCause(c)) anyVisibleCause = true;
		if (firstDataCause == 0 && isDataCause(c)) firstDataCause = c;
	}

	if (runEnd > runStart && anyVisibleCause)
	{
		const int lastCause = history.status[runEnd].cause;
		if (isDataCause(lastCause))
		{
			// La referencia mueve la etapa al final del bloque de RAW/WAW/WAR/
			// estructural.  Se rellena como mucho una celda vacía para no
			// inventar atascos adicionales.
			if (index == runEnd)
				return stageName(cell.stage, cell.substage);

			const char* ownCause = causeName(cell.cause);
			if (ownCause[0] != '\0')
				return ownCause;

			for (int i = runStart; i < runEnd; ++i)
			{
				if (!isVisibleCause(history.status[i].cause))
					return i == index ? causeName(firstDataCause) : std::string();
			}
			return std::string();
		}

		// Si el tramo termina en un stall de branch (o en una causa no
		// visible), la etapa queda al inicio y los stalls se marcan después.
		if (index == runStart)
			return stageName(cell.stage, cell.substage);
		const char* ownCause = causeName(cell.cause);
		return ownCause[0] != '\0' ? ownCause : std::string();
	}

	const char* cause = causeName(cell.cause);
	if (cause[0] != '\0')
		return cause;

	bool stageChanged = index == 0;
	if (!stageChanged)
	{
		const entry& previous = history.status[index - 1];
		stageChanged = previous.stage != cell.stage;
		if (!stageChanged && (cell.stage == MULEX || cell.stage == ADDEX))
			stageChanged = previous.substage != cell.substage;
	}
	return stageChanged ? stageName(cell.stage, cell.substage) : std::string();
}

} // namespace qtmips64
