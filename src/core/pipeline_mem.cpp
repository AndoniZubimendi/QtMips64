// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "terminal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::mem_stage(int& rawreg) const {
	PipelineStatus status;
	InstructionType type;
	int i, opcode, function, rB;
	instruction ins;
	BYTE   b;
	WORD16 h;
	WORD32 w, ptr;
	bool condition, mmio;
	BYTE* mmioBytes = terminal_.mmio().data();

	pipe_.mem_wb.active = false;
	if (!pipe_.ex_mem.active) return PipelineStatus::Empty;

	condition = pipe_.ex_mem.condition;
	ins = pipe_.ex_mem.ins;
	pipe_.mem_wb.ins = ins;

	type = ins.type;
	status = PipelineStatus::Ok;
	opcode = ins.opcode;
	function = ins.function;
	ptr = static_cast<WORD32>(pipe_.ex_mem.ALUOutput);

	switch (type)
	{
	case InstructionType::Load:
	case InstructionType::FLoad:
		status = PipelineStatus::Loads;
		unavail(&cpu_, BOTH, ins.rt);

		if (ptr >= cpu_.data.size() && (ptr < MmioBase || ptr >= MmioBase + MmioSize))
		{
			pipe_.mem_wb.LMD = 0;
			status = PipelineStatus::NoSuchDataMemory;
		}
		else
		{
			SIGNED64 s;
			WORD64 u;
			if (ptr >= MmioBase && ptr < (MmioBase + MmioSize)) mmio = true;
			else mmio = false;

			switch (opcode)
			{
			case I_LB:
				if (mmio)
					b = loadRaw<BYTE>(&mmioBytes[ptr - MmioBase]);
				else
				{
					if (cpu_.dstat[ptr] == VACANT) status = PipelineStatus::DataError;
					b = loadRaw<BYTE>(&cpu_.data[ptr]);
				}
				s = b;
				pipe_.mem_wb.LMD = (s << 56) >> 56;
				break;
			case I_LBU:
				if (mmio)
					b = loadRaw<BYTE>(&mmioBytes[ptr - MmioBase]);
				else
				{
					if (cpu_.dstat[ptr] == VACANT) status = PipelineStatus::DataError;
					b = loadRaw<BYTE>(&cpu_.data[ptr]);
				}
				u = b;
				pipe_.mem_wb.LMD = (u << 56) >> 56;
				break;
			case I_LH:
				if (ptr % 2 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					h = loadRaw<WORD16>(&mmioBytes[ptr - MmioBase]);
				else
				{
					for (i = 0; i < 2; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = PipelineStatus::DataError;
					h = loadRaw<WORD16>(&cpu_.data[ptr]);
				}
				s = h;
				pipe_.mem_wb.LMD = (s << 48) >> 48;
				break;
			case I_LHU:
				if (ptr % 2 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					h = loadRaw<WORD16>(&mmioBytes[ptr - MmioBase]);
				else
				{
					for (i = 0; i < 2; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = PipelineStatus::DataError;
					h = loadRaw<WORD16>(&cpu_.data[ptr]);
				}
				u = h;
				pipe_.mem_wb.LMD = (u << 48) >> 48;
				break;
			case I_LW:
				if (ptr % 4 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					w = loadRaw<WORD32>(&mmioBytes[ptr - MmioBase]);
				else
				{
					for (i = 0; i < 4; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = PipelineStatus::DataError;
					w = loadRaw<WORD32>(&cpu_.data[ptr]);
				}
				s = w;
				pipe_.mem_wb.LMD = (s << 32) >> 32;
				break;
			case I_LWU:
				if (ptr % 4 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					w = loadRaw<WORD32>(&mmioBytes[ptr - MmioBase]);
				else
				{
					for (i = 0; i < 4; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = PipelineStatus::DataError;
					w = loadRaw<WORD32>(&cpu_.data[ptr]);
				}
				//AfxMessageBox("Hello");
				u = w;
				pipe_.mem_wb.LMD = (u << 32) >> 32;
				break;
			case I_LD:
			case I_L_D:
				if (ptr % 8 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					pipe_.mem_wb.LMD = 0;
					break;
				}
				if (mmio)
					pipe_.mem_wb.LMD = loadRaw<WORD64>(&mmioBytes[ptr - MmioBase]);
				else
				{
					for (i = 0; i < 8; i++)
						if (cpu_.dstat[ptr + i] == VACANT) status = PipelineStatus::DataError;
					pipe_.mem_wb.LMD = loadRaw<WORD64>(&cpu_.data[ptr]);
				}
				break;
			default:
				break;
			}
		}
		if (!isFatalStatus(status) && config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.mem_wb.LMD;
			cpu_.wreg[ins.rt].source = RegisterSource::Mem;
		}
		break;
	case InstructionType::Store:
	case InstructionType::FStore:
		rB = pipe_.ex_mem.rB;
		if (!available(&cpu_, rB)) { rawreg = rB; return PipelineStatus::Raw; }
		status = PipelineStatus::Stores;

		if (ptr >= cpu_.data.size() && (ptr < MmioBase || ptr >= MmioBase + MmioSize))
		{
			status = PipelineStatus::NoSuchDataMemory;
		}
		else
		{
			if (ptr >= MmioBase && ptr < (MmioBase + MmioSize)) mmio = true;
			else mmio = false;

			switch (opcode)
			{
			case I_SB:
				if (!mmio) cpu_.dstat[ptr] = WRITTEN;
				b = static_cast<BYTE>(cpu_.rreg[rB].val);
				if (!mmio) storeRaw<BYTE>(&cpu_.data[ptr], b);
				else storeRaw<BYTE>(&mmioBytes[ptr - MmioBase], b);
				break;
			case I_SH:
				if (ptr % 2 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					break;
				}

				if (!mmio) for (i = 0; i < 2; i++) cpu_.dstat[ptr + i] = WRITTEN;
				h = static_cast<WORD16>(cpu_.rreg[rB].val);
				if (!mmio) storeRaw<WORD16>(&cpu_.data[ptr], h);
				else storeRaw<WORD16>(&mmioBytes[ptr - MmioBase], h);
				break;
			case I_SW:
				if (ptr % 4 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					break;
				}
				if (!mmio) for (i = 0; i < 4; i++) cpu_.dstat[ptr + i] = WRITTEN;
				w = static_cast<WORD32>(cpu_.rreg[rB].val);
				if (!mmio) storeRaw<WORD32>(&cpu_.data[ptr], w);
				else storeRaw<WORD32>(&mmioBytes[ptr - MmioBase], w);
				break;
			case I_SD:
			case I_S_D:
				if (ptr % 8 != 0)
				{
					status = PipelineStatus::DataMisaligned;
					break;
				}
				if (!mmio) for (i = 0; i < 8; i++) cpu_.dstat[ptr + i] = WRITTEN;
				if (!mmio) storeRaw<WORD64>(&cpu_.data[ptr], cpu_.rreg[rB].val);
				else storeRaw<WORD64>(&mmioBytes[ptr - MmioBase], cpu_.rreg[rB].val);
				break;
			default:
				break;
			}
		}
		break;
	case InstructionType::Reg3:
	case InstructionType::Reg3X:
	case InstructionType::Reg3F:
	case InstructionType::Reg2S:
		if (condition && config_.forwarding && ins.rd != 0) cpu_.wreg[ins.rd].source = RegisterSource::Mem;
		break;
	case InstructionType::Reg1I:
	case InstructionType::Reg2I:
	case InstructionType::RegDI:
		if (config_.forwarding && ins.rt != 0) cpu_.wreg[ins.rt].source = RegisterSource::Mem;
		break;
	case InstructionType::RegId:
	case InstructionType::Reg2F:
		if (config_.forwarding && ins.rd != 0) cpu_.wreg[ins.rd].source = RegisterSource::Mem;
		break;
	case InstructionType::Jump:
	case InstructionType::JReg:
		if (config_.forwarding && (opcode == I_JAL || (opcode == I_SPECIAL && function == R_JALR)))
			cpu_.wreg[31].source = RegisterSource::Mem;
		break;
	default:
		break;
	}

	pipe_.ex_mem.active = false;
	if (isFatalStatus(status))
	{
		pipe_.mem_wb.active = false;
		return status;
	}

	pipe_.mem_wb.active = true;
	pipe_.mem_wb.ALUOutput = pipe_.ex_mem.ALUOutput;
	pipe_.mem_wb.IR = pipe_.ex_mem.IR;
	pipe_.mem_wb.ins = ins;
	pipe_.mem_wb.NPC = pipe_.ex_mem.NPC;
	pipe_.mem_wb.condition = pipe_.ex_mem.condition;
	return status;
}

/*
   Write Back. Since writing takes place on the leading edge, update both the
   read and write registers
*/


} // namespace qtmips64
