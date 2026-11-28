// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::wb_stage() const {
	PipelineStatus status;
	InstructionType type;
	bool condition;
	const instruction ins = pipe_.mem_wb.ins;

	if (!pipe_.mem_wb.active) return PipelineStatus::Empty;

	condition = pipe_.mem_wb.condition;
	type = ins.type;
	status = PipelineStatus::Ok;
	switch (type)
	{
	case InstructionType::Load:
	case InstructionType::FLoad:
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
	case InstructionType::Reg1I:
	case InstructionType::Reg2I:
	case InstructionType::RegDI:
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
	case InstructionType::RegId:
	case InstructionType::Reg2F:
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
	case InstructionType::Reg3:
	case InstructionType::Reg3X:
	case InstructionType::Reg2S:
	case InstructionType::Reg3F:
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
	case InstructionType::Jump:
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
	case InstructionType::JReg:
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
	case InstructionType::Halt:
		status = PipelineStatus::Halted;
		break;
	default:
		break;
	}
	pipe_.mem_wb.active = false;
	return status;
}


} // namespace qtmips64
