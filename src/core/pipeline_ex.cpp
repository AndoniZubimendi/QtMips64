// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "pipeline_internal.h"
#include "types.h"

namespace qtmips64 {

PipelineStatus PipelineEngine::ex_div(int& rawreg) const {
	int rA, rB;
	instruction ins;
	DOUBLE64 fpR;
	PipelineStatus status = PipelineStatus::Empty;

	fpR.d = 0.0;

	/*
	   if the division unit is active, count it down by one
	   if cycles = 0 and active is true, then result is available
	*/

	ins = pipe_.div.ins;
	rA = pipe_.div.rA;
	rB = pipe_.div.rB;
	if (pipe_.div.active)
	{ /* Have I got a result ?? */

		if (pipe_.div.cycles == pipe_.DIV_LATENCY)
		{
			DOUBLE64 fpA;
			DOUBLE64 fpB;
			// Trying to start a new one...
			if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
			if (!available(&cpu_, rB)) { rawreg = rB; return PipelineStatus::Raw; }
			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; } //new

			unavail(&cpu_, BOTH, ins.rd);
			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;

			status = PipelineStatus::Ok;
			switch (ins.function)
			{
			case F_DIV_D:
				// La división FP por cero sigue IEEE: da ±infinito o NaN.
				// Se informa como evento, pero no es un trap por defecto.
				fpR.d = fpA.d / fpB.d;
				if (fpB.d == 0.0) status = PipelineStatus::DivideByZero;
				break;
			case R_DDIV:
				if (fpB.s != 0)
					fpR.s = fpA.s / fpB.s;
				else
					status = PipelineStatus::UnpredictableDivision;
				break;
			case R_DDIVU:
				if (fpB.u != 0)
					fpR.u = fpA.u / fpB.u;
				else
					status = PipelineStatus::UnpredictableDivision;
				break;
			default:
				break;
			}

			if (isFatalStatus(status))
			{
				pipe_.div.active = false;
				return status;
			}

			pipe_.div.ALUOutput = fpR.u;
			pipe_.div.cycles--;
		}
		else
			if (pipe_.div.cycles > 0)
			{
				pipe_.div.cycles--;
				status = PipelineStatus::Ok;
			}
		if (pipe_.div.cycles == 0)
		{
			if (!pipe_.ex_mem.active)
			{ /*  finish divide  */

				pipe_.ex_mem.ins = ins;
				pipe_.ex_mem.IR = pipe_.div.IR;

				pipe_.ex_mem.ALUOutput = pipe_.div.ALUOutput;
				if (config_.forwarding)
				{
					cpu_.wreg[ins.rd].val = pipe_.div.ALUOutput;
					cpu_.wreg[ins.rd].source = RegisterSource::Div;
				}
				pipe_.ex_mem.active = true;
				pipe_.ex_mem.NPC = pipe_.div.NPC;
				pipe_.ex_mem.rB = pipe_.div.rB;
				pipe_.div.active = false;
				return status;
			}
			else return PipelineStatus::Stalled;
		}
	}

	return status;
}


// Note that both the instruction at the front AND the instruction at the back
// can suffer stalls... so seperate status for each

void PipelineEngine::ex_mul(int& rawreg, const std::span<PipelineStatus> status) const {
	int i, rA, rB, MULS;
	instruction ins;
	DOUBLE64 fpA, fpB, fpR;
	fpR.d = 0.0;

	id_ex_reg idle;

	MULS = pipe_.MUL_LATENCY;
	for (i = 0; i < MULS; i++) status[i] = PipelineStatus::Ok;
	ins = pipe_.m[MULS - 1].ins;
	idle.active = false;
	if (pipe_.m[MULS - 1].active)   // last one active
	{
		if (!pipe_.ex_mem.active)
		{ /* execute multiply */

			pipe_.ex_mem.ins = ins;
			pipe_.ex_mem.IR = pipe_.m[MULS - 1].IR;

			pipe_.ex_mem.ALUOutput = pipe_.m[MULS - 1].ALUOutput;
			if (config_.forwarding)
			{
				cpu_.wreg[ins.rd].val = pipe_.m[MULS - 1].ALUOutput;
				cpu_.wreg[ins.rd].source = RegisterSource::Mul;
			}

			pipe_.m[MULS - 1].active = false;
			pipe_.ex_mem.active = true;
			pipe_.ex_mem.NPC = pipe_.m[MULS - 1].NPC;
			pipe_.ex_mem.rB = pipe_.m[MULS - 1].rB;
		}
		else status[MULS - 1] = PipelineStatus::Stalled;
	}
	else status[MULS - 1] = PipelineStatus::Empty;

	// shift them over if possible
	for (i = MULS - 1; i > 1; i--)
	{
		if (!pipe_.m[i].active)
		{
			pipe_.m[i] = pipe_.m[i - 1];
			pipe_.m[i - 1].active = false;
		}
		else if (pipe_.m[i - 1].active) status[i - 1] = PipelineStatus::Stalled;
	}

	if (!pipe_.m[1].active)
	{

		if (pipe_.m[0].active)
		{ // Trying to start a new one...
			rA = pipe_.m[0].rA;
			rB = pipe_.m[0].rB;
			ins = pipe_.m[0].ins;

			if (!available(&cpu_, rA)) { rawreg = rA; status[0] = PipelineStatus::Raw; return; }
			if (!available(&cpu_, rB)) { rawreg = rB; status[0] = PipelineStatus::Raw; return; }

			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { rawreg = ins.rd; status[0] = PipelineStatus::Waw; return; } // new

			unavail(&cpu_, BOTH, ins.rd);

			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;
			switch (ins.function)
			{
			case F_MUL_D:
				fpR.d = fpA.d * fpB.d;
				break;
			case R_DMUL:
				fpR.s = fpA.s * fpB.s;
				break;
			case R_DMULU:
				fpR.u = fpA.u * fpB.u;
				break;
			default:
				break;
			}

			pipe_.m[0].ALUOutput = fpR.u;

		}
		pipe_.m[1] = pipe_.m[0];
		pipe_.m[0] = idle;
	}
	else if (pipe_.m[0].active) status[0] = PipelineStatus::Stalled;

}

void PipelineEngine::ex_add(int& rawreg, const std::span<PipelineStatus> status) const {
	int i, rA, rB, ADDS;
	instruction ins;
	DOUBLE64 fpA, fpB, fpR;
	id_ex_reg idle;
	fpR.d = 0.0;

	ADDS = pipe_.ADD_LATENCY;
	for (i = 0; i < ADDS; i++) status[i] = PipelineStatus::Ok;
	ins = pipe_.a[ADDS - 1].ins;
	idle.active = false;
	if (pipe_.a[ADDS - 1].active)
	{
		if (!pipe_.ex_mem.active)
		{ /* execute addition */

			pipe_.ex_mem.ins = ins;
			pipe_.ex_mem.IR = pipe_.a[ADDS - 1].IR;

			pipe_.ex_mem.ALUOutput = pipe_.a[ADDS - 1].ALUOutput;
			if (config_.forwarding)
			{
				cpu_.wreg[ins.rd].val = pipe_.a[ADDS - 1].ALUOutput;
				cpu_.wreg[ins.rd].source = RegisterSource::Add;
			}

			pipe_.a[ADDS - 1].active = false;
			pipe_.ex_mem.active = true;
			pipe_.ex_mem.NPC = pipe_.a[ADDS - 1].NPC;
			pipe_.ex_mem.rB = pipe_.a[ADDS - 1].rB;
		}
		else status[ADDS - 1] = PipelineStatus::Stalled;
	}
	else status[ADDS - 1] = PipelineStatus::Empty;

	/* shift forward by one and put NOP in the start */
	for (i = ADDS - 1; i > 1; i--)
	{
		if (!pipe_.a[i].active)
		{
			pipe_.a[i] = pipe_.a[i - 1];
			pipe_.a[i - 1].active = false;
		}
		else if (pipe_.a[i - 1].active) status[i - 1] = PipelineStatus::Stalled;
	}

	if (!pipe_.a[1].active)
	{
		if (pipe_.a[0].active)
		{ // Trying to start a new one...
			rA = pipe_.a[0].rA;
			rB = pipe_.a[0].rB;
			ins = pipe_.a[0].ins;

			if (!available(&cpu_, rA)) { rawreg = rA; status[0] = PipelineStatus::Raw; return; }
			if (!available(&cpu_, rB)) { rawreg = rB; status[0] = PipelineStatus::Raw; return; }
			if (waw(&pipe_, ins.type, ins.function, ins.rd)) { rawreg = ins.rd; status[0] = PipelineStatus::Waw; return; }

			unavail(&cpu_, BOTH, ins.rd);

			fpA.u = cpu_.rreg[rA].val;
			fpB.u = cpu_.rreg[rB].val;
			switch (ins.function)
			{
			case F_ADD_D:
				fpR.d = fpA.d + fpB.d;
				break;
			case F_SUB_D:
				fpR.d = fpA.d - fpB.d;
			default:
				break;
			}
			pipe_.a[0].ALUOutput = fpR.u;

		}
		pipe_.a[1] = pipe_.a[0];
		pipe_.a[0] = idle;
	}
	else if (pipe_.a[0].active) status[0] = PipelineStatus::Stalled;

}

PipelineStatus PipelineEngine::ex_int(int& rawreg) const {
	InstructionType type;
	int rA, rB, opcode, function;
	instruction ins;
	bool condition = true;
	PipelineStatus status = PipelineStatus::Ok;

	DOUBLE64 fpA, fpB, fpR;

	if (pipe_.integer.active)
	{
		if (pipe_.ex_mem.active) return PipelineStatus::Stalled;
	}
	else return PipelineStatus::Empty;

	ins = pipe_.integer.ins;
	type = ins.type;
	function = ins.function;
	opcode = ins.opcode;

	/* All systems go. Get instruction, and pass to appropriate unit
	   Mark destination register as not available for earlier stages...
	*/
	rA = pipe_.integer.rA;
	rB = pipe_.integer.rB;

	switch (type)
	{
	case InstructionType::FLoad:
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Waw; }
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		unavail(&cpu_, READ, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case InstructionType::Load:
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Waw; }
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		unavail(&cpu_, READ, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case InstructionType::FStore:
	case InstructionType::Store:
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Raw; }
		/* bodge */

/* calculate address for memory access - same for all flavours */
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
		break;
	case InstructionType::Reg1I:
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Waw; } //new
		unavail(&cpu_, BOTH, ins.rt);
		switch (opcode)
		{
		case I_LUI:
			pipe_.ex_mem.ALUOutput = (static_cast<SIGNED64>(ins.Imm) << 16); /* thanks Katia */
		default:
			break;
		}
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::Reg2I:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Waw; } //new
		unavail(&cpu_, BOTH, ins.rt);

		fpA.u = cpu_.rreg[rA].val;
		switch (opcode)
		{
		case I_DADDI:
		{
			const WORD64 sum = fpA.u + static_cast<WORD64>(ins.Imm);
			pipe_.ex_mem.ALUOutput = sum;
			const WORD64 signA = fpA.u >> 63;
			const WORD64 signImm = static_cast<WORD64>(ins.Imm) >> 63;
			const WORD64 signResult = sum >> 63;
			if (signA == signImm && signResult != signA)
				status = PipelineStatus::IntegerOverflow;
			break;
		}
		case I_DADDIU:
			pipe_.ex_mem.ALUOutput = fpA.u + ins.Imm;
			break;
		case I_ANDI:
			pipe_.ex_mem.ALUOutput = fpA.u & (ins.Imm & 0xffff);
			break;
		case I_ORI:
			pipe_.ex_mem.ALUOutput = fpA.u | (ins.Imm & 0xffff);
			break;
		case I_XORI:
			pipe_.ex_mem.ALUOutput = fpA.u ^ (ins.Imm & 0xffff);
			break;
		case I_SLTI:
			if (fpA.s < ins.Imm) pipe_.ex_mem.ALUOutput = 1;
			else                 pipe_.ex_mem.ALUOutput = 0;
			break;
		case I_SLTIU:
			if (fpA.u < static_cast<WORD64>(static_cast<SIGNED64>(ins.Imm))) pipe_.ex_mem.ALUOutput = 1;
			else                 pipe_.ex_mem.ALUOutput = 0;
			break;
		}
		if (!isFatalStatus(status) && config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::Reg2S:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; } //new
		unavail(&cpu_, BOTH, ins.rd);
		fpA.u = cpu_.rreg[rA].val;
		switch (function)
		{
		case R_DSLL:
			pipe_.ex_mem.ALUOutput = fpA.u << ins.Imm;
			break;
		case R_DSRL:
			pipe_.ex_mem.ALUOutput = fpA.u >> ins.Imm;
			break;
		case R_DSRA:
			pipe_.ex_mem.ALUOutput = fpA.s >> ins.Imm;
			break;
		default:
			break;
		}
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::Jump:
	case InstructionType::JReg:
		if (ins.opcode == I_JAL || (ins.opcode == I_SPECIAL && ins.function == R_JALR))
		{
			// MIPS: con delay slot, el link apunta a la instrucción posterior
			// al slot (PC+8); sin delay slot, a la inmediatamente siguiente
			// (PC+4). Se guarda en NPC porque WB también lo usa cuando no hay
			// forwarding.
			pipe_.integer.NPC = pipe_.integer.IR + (config_.delay_slot ? 8u : 4u);
			unavail(&cpu_, BOTH, 31);
			if (config_.forwarding)
			{
				cpu_.wreg[31].val = pipe_.integer.NPC;
				cpu_.wreg[31].source = RegisterSource::Ex;
			}
		}
		//  if (config_.forwarding && opcode==I_JAL || (opcode==I_SPECIAL && function==R_JALR))
		//      cpu_.wreg[31].source = RegisterSource::Ex;
		break;
	case InstructionType::Halt:
		break;

	case InstructionType::Reg3:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (!available(&cpu_, rB)) { rawreg = rB; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; } //new
		fpA.u = cpu_.rreg[rA].val;
		fpB.u = cpu_.rreg[rB].val;

		switch (function)
		{
		case R_AND:
			pipe_.ex_mem.ALUOutput = fpA.u & fpB.u;
			break;
		case R_OR:
			pipe_.ex_mem.ALUOutput = fpA.u | fpB.u;
			break;
		case R_NOR:
			pipe_.ex_mem.ALUOutput = ~(fpA.u | fpB.u);
			break;
		case R_XOR:
			pipe_.ex_mem.ALUOutput = fpA.u ^ fpB.u;
			break;
		case R_SLT:
			if (fpA.s < fpB.s) pipe_.ex_mem.ALUOutput = 1;
			else               pipe_.ex_mem.ALUOutput = 0;
			break;
		case R_SLTU:
			if (fpA.u < fpB.u) pipe_.ex_mem.ALUOutput = 1;
			else               pipe_.ex_mem.ALUOutput = 0;
			break;
		case R_DADD:
		{
			const WORD64 sum = fpA.u + fpB.u;
			pipe_.ex_mem.ALUOutput = sum;
			const WORD64 signA = fpA.u >> 63;
			const WORD64 signB = fpB.u >> 63;
			const WORD64 signResult = sum >> 63;
			if (signA == signB && signResult != signA)
				status = PipelineStatus::IntegerOverflow;
			break;
		}
		case R_DADDU:
			pipe_.ex_mem.ALUOutput = fpA.u + fpB.u;
			break;
		case R_DSUB:
		{
			const WORD64 diff = fpA.u - fpB.u;
			pipe_.ex_mem.ALUOutput = diff;
			const WORD64 signA = fpA.u >> 63;
			const WORD64 signB = fpB.u >> 63;
			const WORD64 signResult = diff >> 63;
			if (signA != signB && signResult != signA)
				status = PipelineStatus::IntegerOverflow;
			break;
		}
		case R_DSUBU:
			pipe_.ex_mem.ALUOutput = fpA.u - fpB.u;
			break;

		case R_DSLLV:
			pipe_.ex_mem.ALUOutput = fpA.u << (fpB.u & 0x3F);
			break;
		case R_DSRLV:
			pipe_.ex_mem.ALUOutput = fpA.u >> (fpB.u & 0x3F);
			break;
		case R_DSRAV:
			pipe_.ex_mem.ALUOutput = fpA.s >> (fpB.u & 0x3F);
			break;
		case R_MOVZ:
			if (fpB.u == 0) pipe_.ex_mem.ALUOutput = fpA.u;
			else condition = false;
			break;
		case R_MOVN:
			if (fpB.u != 0) pipe_.ex_mem.ALUOutput = fpA.u;
			else condition = false;
			break;
		default:
			break;
		}
		if (condition)
		{
			unavail(&cpu_, BOTH, ins.rd);
		}
		if (condition && !isFatalStatus(status) && config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::RegId:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; }
		unavail(&cpu_, BOTH, ins.rd);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.s;
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::RegDI:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rt)) { rawreg = ins.rt; return PipelineStatus::Waw; }
		unavail(&cpu_, BOTH, ins.rt);
		fpA.u = cpu_.rreg[rA].val;
		pipe_.ex_mem.ALUOutput = fpA.s;
		if (config_.forwarding && ins.rt != 0)
		{
			cpu_.wreg[ins.rt].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rt].source = RegisterSource::Ex;
		}
		break;
	case InstructionType::JRegN:
		break;

	case InstructionType::Reg2C:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (!available(&cpu_, rB)) { rawreg = rB; return PipelineStatus::Raw; }
		fpA.u = cpu_.rreg[rA].val;
		fpB.u = cpu_.rreg[rB].val;
		cpu_.fp_cc = false;
		switch (function)
		{
		case F_C_LT_D:
			if (fpA.d < fpB.d) cpu_.fp_cc = true;
			break;
		case F_C_LE_D:
			if (fpA.d <= fpB.d) cpu_.fp_cc = true;
			break;
		case F_C_EQ_D:
			if (fpA.d == fpB.d) cpu_.fp_cc = true;
			break;

		}
		break;

	case InstructionType::Reg2F:
		if (!available(&cpu_, rA)) { rawreg = rA; return PipelineStatus::Raw; }
		if (waw(&pipe_, type, function, ins.rd)) { rawreg = ins.rd; return PipelineStatus::Waw; } //new

		unavail(&cpu_, BOTH, ins.rd);

		fpA.u = cpu_.rreg[rA].val;
		switch (function)
		{
		case F_CVT_D_L:
			fpR.d = static_cast<double>(fpA.s);
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		case F_CVT_L_D:
			fpR.s = static_cast<SIGNED64>(fpA.d);
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		case F_MOV_D:
			fpR.u = fpA.u;
			pipe_.ex_mem.ALUOutput = fpR.u;
			break;
		default:
			break;
		}
		if (config_.forwarding && ins.rd != 0)
		{
			cpu_.wreg[ins.rd].val = pipe_.ex_mem.ALUOutput;
			cpu_.wreg[ins.rd].source = RegisterSource::Ex;
		}
		break;

	case InstructionType::Nop:
	default:
		break;
	}
	if (isFatalStatus(status))
	{
		pipe_.integer.active = false;
		return status;
	}

	pipe_.ex_mem.IR = pipe_.integer.IR;
	pipe_.ex_mem.ins = ins;
	pipe_.ex_mem.NPC = pipe_.integer.NPC;
	pipe_.ex_mem.rB = pipe_.integer.rB;
	pipe_.ex_mem.active = true;
	pipe_.ex_mem.condition = condition;
	pipe_.integer.active = false;

	return status;
}


} // namespace qtmips64
