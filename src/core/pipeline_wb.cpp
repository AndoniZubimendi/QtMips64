// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::wb_stage() const {
	PipelineStatus status;
	int type;
	bool condition;
	const instruction ins = pipe_.mem_wb.ins;

	if (!pipe_.mem_wb.active) return PipelineStatus::Empty;

	condition = pipe_.mem_wb.condition;
	type = ins.type;
	status = PipelineStatus::Ok;
	switch (type)
	{
	case LOAD:
	case FLOAD:
		if (ins.rt == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rt, pipe_.mem_wb.LMD);
		}
		else
		{ /* be careful in case a new value is now being forwarded */
		  /* from further back... */
			if (cpu_.rreg[ins.rt].source == RegisterSource::Mem)
				cpu_.rreg[ins.rt].source = cpu_.wreg[ins.rt].source = RegisterSource::Register;
		}
		break;
	case REG1I:
	case REG2I:
	case REGDI:
		if (ins.rt == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rt, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rt].source == RegisterSource::Mem)
				cpu_.rreg[ins.rt].source = cpu_.wreg[ins.rt].source = RegisterSource::Register;
		}
		break;
	case REGID:
	case REG2F:
		if (ins.rd == 0) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rd, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rd].source == RegisterSource::Mem)
				cpu_.rreg[ins.rd].source = cpu_.wreg[ins.rd].source = RegisterSource::Register;
		}
		break;
	case REG3:
	case REG3X:
	case REG2S:
	case REG3F:
		if (ins.rd == 0 || !condition) break;
		if (!config_.forwarding)
		{
			make_available(&cpu_, ins.rd, pipe_.mem_wb.ALUOutput);
		}
		else
		{
			if (cpu_.rreg[ins.rd].source == RegisterSource::Mem)
				cpu_.rreg[ins.rd].source = cpu_.wreg[ins.rd].source = RegisterSource::Register;
		}
		break;
	case JUMP:
		if (ins.opcode == I_JAL)
		{
			if (!config_.forwarding)
			{
				make_available(&cpu_, 31, pipe_.mem_wb.NPC);
			}
			else
			{
				if (cpu_.rreg[31].source == RegisterSource::Mem)
					cpu_.rreg[31].source = cpu_.wreg[31].source = RegisterSource::Register;
			}
		}
		break;
	case JREG:
		if (ins.opcode == I_SPECIAL && ins.function == R_JALR)
		{
			if (!config_.forwarding)
			{
				make_available(&cpu_, 31, pipe_.mem_wb.NPC);
			}
			else
			{
				if (cpu_.rreg[31].source == RegisterSource::Mem)
					cpu_.rreg[31].source = cpu_.wreg[31].source = RegisterSource::Register;
			}
		}
		break;
	case HALT:
		status = PipelineStatus::Halted;
		break;
	default:
		break;
	}
	pipe_.mem_wb.active = false;
	return status;
}


} // namespace qtmips64
