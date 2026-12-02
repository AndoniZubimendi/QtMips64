// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

InstructionType get_type(WORD32 instruct);
InstructionType parse(WORD32 instruct, instruction* ins);
bool is_control_transfer(InstructionType type);
bool available(const processor* cpu, int r);
void unavail(processor* cpu, int type, int r);
void make_available(processor* cpu, int r, WORD64 lmd);
bool waw(const pipeline* pipe, InstructionType type, int function, int r);
bool already_target(const pipeline* pipe, int reg);
bool already_waitedfor(const pipeline* pipe, int reg);

} // namespace qtmips64
