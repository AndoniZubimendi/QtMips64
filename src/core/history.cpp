// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "history.h"

namespace qtmips64 {

namespace {

const char* causeName(const PipelineStatus cause)
{
	switch (cause)
	{
	case PipelineStatus::Raw: return "Raw";
	case PipelineStatus::Waw: return "Waw";
	case PipelineStatus::War: return "War";
	case PipelineStatus::Structural: return "Str";
	case PipelineStatus::BranchTakenStall: return "BTS";
	case PipelineStatus::BranchMispredictedStall: return "BMS";
	case PipelineStatus::UnpredictableDelaySlot: return "UNPRED";
	case PipelineStatus::UnpredictableDivision: return "UNPRED";
	default: return "";
	}
}

bool isVisibleCause(const PipelineStatus cause)
{
	const char* name = causeName(cause);
	return name[0] != '\0';
}

bool isDataCause(const PipelineStatus cause)
{
	return cause == PipelineStatus::Raw || cause == PipelineStatus::Waw || cause == PipelineStatus::War || cause == PipelineStatus::Structural;
}

bool isDataHazard(const PipelineStatus status)
{
	return status == PipelineStatus::Raw || status == PipelineStatus::Waw || status == PipelineStatus::War;
}

// Un STALLED en ID suele ser backpressure de un atasco de datos en una etapa
// posterior.  Para el gráfico de ciclos conviene conservar el RAW/WAW/WAR real
// en lugar del STALLED genérico.
PipelineStatus idHistoryCause(const RESULT& result)
{
	if (result.ID != PipelineStatus::Stalled) return result.ID;

	if (isDataHazard(result.EX)) return result.EX;
	if (isDataHazard(result.MEM)) return result.MEM;
	if (isDataHazard(result.DIVIDER)) return result.DIVIDER;

	for (int i = 0; i < static_cast<int>(result.ADDER.size()); ++i)
	{
		if (isDataHazard(result.ADDER[i])) return result.ADDER[i];
		if (isDataHazard(result.MULTIPLIER[i])) return result.MULTIPLIER[i];
	}
	return PipelineStatus::Stalled;
}

bool sameStageRun(const Stage stageA, const int substageA, const Stage stageB, const int substageB)
{
	if (stageA != stageB) return false;
	if (stageA == Stage::MulEx || stageA == Stage::AddEx)
		return substageA == substageB;
	return true;
}

std::string stageName(const Stage stage, const int substage)
{
	switch (stage)
	{
	case Stage::Fetch: return "IF";
	case Stage::Decode: return "ID";
	case Stage::IntEx: return "EX";
	case Stage::MulEx: return "M" + std::to_string(substage);
	case Stage::AddEx: return "A" + std::to_string(substage);
	case Stage::DivEx: return "DIV";
	case Stage::Memory: return "Mem";
	case Stage::WriteBack: return "WB";
	default: return "";
	}
}


} // namespace

void History::reset()
{
	for (auto& item : history_)
		item = record{};

	entries_ = 1;
	history_[0].IR = 0;
	history_[0].start_cycle = 0;
	history_[0].status[0].stage = Stage::Fetch;
	history_[0].status[0].substage = 0;
	history_[0].status[0].cause = PipelineStatus::Ok;
}

RESULT normalizeForHistory(const pipeline& pipe, const RESULT& result)
{
	RESULT normalized = result;
	if (normalized.MEM == PipelineStatus::Raw) return normalized;

	if (normalized.EX == PipelineStatus::Stalled) normalized.EX = PipelineStatus::Structural;
	if (normalized.DIVIDER == PipelineStatus::Stalled) normalized.DIVIDER = PipelineStatus::Structural;
	if (normalized.MULTIPLIER[pipe.MUL_LATENCY - 1] == PipelineStatus::Stalled)
		normalized.MULTIPLIER[pipe.MUL_LATENCY - 1] = PipelineStatus::Structural;
	if (normalized.ADDER[pipe.ADD_LATENCY - 1] == PipelineStatus::Stalled)
		normalized.ADDER[pipe.ADD_LATENCY - 1] = PipelineStatus::Structural;
	return normalized;
}

void History::update(const pipeline& pipe, const processor& cpu, const RESULT& result,
                     const unsigned cycles)
{
	int substage;
	Stage stage;
	unsigned int i, cc;
	WORD32 previous;
	bool passed;
	const RESULT normalized = normalizeForHistory(pipe, result);
	const PipelineStatus idCause = idHistoryCause(normalized);

	for (i = 0; i < entries_; i++)
	{
		previous = history_[i].IR;
		cc = cycles - history_[i].start_cycle;
		if (cc == 0 || cc >= MaxCycles) continue; // guard against history overflow
		stage = history_[i].status[cc - 1].stage;
		substage = history_[i].status[cc - 1].substage;

		switch (stage)
		{
		case Stage::Fetch:
			if (pipe.if_id.active)
			{
				if (pipe.if_id.IR == previous)
				{
					history_[i].status[cc].stage = Stage::Decode;
					history_[i].status[cc].cause = PipelineStatus::Ok;
				}
				else
				{
					history_[i].status[cc].stage = Stage::Fetch;
					history_[i].status[cc].cause = normalized.IF;
				}
			}
			else
			{
				history_[i].status[cc].stage = Stage::None;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			break;
		case Stage::Decode:
			passed = false;
			if (pipe.integer.active && pipe.integer.IR == previous &&
			    normalized.ID != PipelineStatus::Stalled)
			{
				passed = true;
				history_[i].status[cc].stage = Stage::IntEx;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			if (pipe.m[0].active && pipe.m[0].IR == previous &&
			    normalized.ID != PipelineStatus::Stalled)
			{
				passed = true;
				history_[i].status[cc].stage = Stage::MulEx;
				history_[i].status[cc].substage = 0;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			if (pipe.a[0].active && pipe.a[0].IR == previous &&
			    normalized.ID != PipelineStatus::Stalled)
			{
				passed = true;
				history_[i].status[cc].stage = Stage::AddEx;
				history_[i].status[cc].substage = 0;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			if (pipe.div.active && pipe.div.IR == previous &&
			    normalized.ID != PipelineStatus::Stalled)
			{
				passed = true;
				history_[i].status[cc].stage = Stage::DivEx;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			if (!passed)
			{
				history_[i].status[cc].stage = Stage::Decode;
				history_[i].status[cc].cause = idCause;
			}
			break;
		case Stage::IntEx:
			if (pipe.ex_mem.active && pipe.ex_mem.IR == previous)
			{
				history_[i].status[cc].stage = Stage::Memory;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			else
			{
				history_[i].status[cc].stage = Stage::IntEx;
				history_[i].status[cc].cause = normalized.EX;
			}
			break;

		case Stage::MulEx:
			if (substage == pipe.MUL_LATENCY - 1)
			{
				if (pipe.ex_mem.active && pipe.ex_mem.IR == previous)
				{
					history_[i].status[cc].stage = Stage::Memory;
					history_[i].status[cc].cause = PipelineStatus::Ok;
				}
				else
				{
					history_[i].status[cc].stage = Stage::MulEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage);
					history_[i].status[cc].cause =
						normalized.MULTIPLIER[pipe.MUL_LATENCY - 1];
				}
			}
			else
			{
				if (pipe.m[substage + 1].active &&
				    pipe.m[substage + 1].IR == previous)
				{
					history_[i].status[cc].stage = Stage::MulEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history_[i].status[cc].cause = PipelineStatus::Ok;
				}
				else
				{
					history_[i].status[cc].stage = Stage::MulEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage);
					history_[i].status[cc].cause =
						normalized.MULTIPLIER[substage];
				}
			}
			break;

		case Stage::AddEx:
			if (substage == pipe.ADD_LATENCY - 1)
			{
				if (pipe.ex_mem.active && pipe.ex_mem.IR == previous)
				{
					history_[i].status[cc].stage = Stage::Memory;
					history_[i].status[cc].cause = PipelineStatus::Ok;
				}
				else
				{
					history_[i].status[cc].stage = Stage::AddEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage);
					history_[i].status[cc].cause =
						normalized.ADDER[pipe.ADD_LATENCY - 1];
				}
			}
			else
			{
				if (pipe.a[substage + 1].active &&
				    pipe.a[substage + 1].IR == previous)
				{
					history_[i].status[cc].stage = Stage::AddEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage + 1);
					history_[i].status[cc].cause = PipelineStatus::Ok;
				}
				else
				{
					history_[i].status[cc].stage = Stage::AddEx;
					history_[i].status[cc].substage = static_cast<BYTE>(substage);
					history_[i].status[cc].cause =
						normalized.ADDER[substage];
				}
			}
			break;
		case Stage::DivEx:
			if (pipe.ex_mem.active && pipe.ex_mem.IR == previous)
			{
				history_[i].status[cc].stage = Stage::Memory;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			else
			{
				history_[i].status[cc].stage = Stage::DivEx;
				history_[i].status[cc].cause = normalized.DIVIDER;
			}
			break;

		case Stage::Memory:
			if (pipe.mem_wb.active && pipe.mem_wb.IR == previous)
			{
				history_[i].status[cc].stage = Stage::WriteBack;
				history_[i].status[cc].cause = PipelineStatus::Ok;
			}
			else
			{
				history_[i].status[cc].stage = Stage::Memory;
				history_[i].status[cc].cause = normalized.MEM;
			}
			break;

		case Stage::WriteBack:
			history_[i].status[cc].stage = Stage::None;
			history_[i].status[cc].cause = PipelineStatus::Ok;
			break;

		default:
			history_[i].status[cc].stage = Stage::None;
			history_[i].status[cc].cause = PipelineStatus::Ok;
		}
	}

	// make a new entry
	if ((normalized.ID == PipelineStatus::Ok || normalized.ID == PipelineStatus::Empty ||
	     cpu.PC != history_[entries_ - 1].IR) && pipe.active &&
	    entries_ < MaxEntries)
	{
		history_[entries_].IR = cpu.PC;
		history_[entries_].status[0].stage = Stage::Fetch;
		history_[entries_].status[0].cause = PipelineStatus::Ok;
		history_[entries_].start_cycle = cycles;
		entries_++;
	}
	if (entries_ == MaxEntries)
	{
		entries_--;
		for (i = 0; i < entries_; i++)
			history_[i] = history_[i + 1];
	}
}

unsigned historyVisibleEntries(const History& history, const unsigned cycles)
{
	unsigned count = 0;
	while (count < history.entries() &&
	       history[count].start_cycle + 1 <= cycles)
		++count;
	return count;
}

int historyIndexForDisplayCycle(const record& history, const unsigned cycle)
{
	if (cycle == 0) return -1;
	const int index = static_cast<int>(cycle) - 1 -
	                  static_cast<int>(history.start_cycle);
	if (index < 0 || index >= static_cast<int>(HistoryCycleLimit))
		return -1;
	return index;
}

std::string cycleCellLabel(const record& history, const int index)
{
	if (index < 0 || index >= static_cast<int>(std::size(history.status)))
		return std::string();

	const entry& cell = history.status[index];
	if (cell.stage == Stage::None) return std::string();

	const int maxIndex = static_cast<int>(std::size(history.status)) - 1;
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

	PipelineStatus firstDataCause = PipelineStatus::Ok;
	bool anyVisibleCause = false;
	for (int i = runStart; i <= runEnd; ++i)
	{
		const PipelineStatus c = history.status[i].cause;
		if (isVisibleCause(c)) anyVisibleCause = true;
		if (firstDataCause == PipelineStatus::Ok && isDataCause(c)) firstDataCause = c;
	}

	if (runEnd > runStart && anyVisibleCause)
	{
		const PipelineStatus lastCause = history.status[runEnd].cause;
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
		if (!stageChanged && (cell.stage == Stage::MulEx || cell.stage == Stage::AddEx))
			stageChanged = previous.substage != cell.substage;
	}
	return stageChanged ? stageName(cell.stage, cell.substage) : std::string();
}

} // namespace qtmips64
