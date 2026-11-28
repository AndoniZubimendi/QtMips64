// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "history.h"

namespace {

const char* causeName(int cause)
{
	switch (cause)
	{
	case RAW: return "Raw";
	case WAW: return "Waw";
	case WAR: return "War";
	case STRUCTURAL: return "Str";
	default: return "";
	}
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
