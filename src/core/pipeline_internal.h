// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

inline constexpr WORD32 MMIO = 0x10000;

int get_type(WORD32 instruct);
int parse(WORD32 instruct, instruction* ins);
BOOL available(const processor* cpu, int r);
void unavail(processor* cpu, int type, int r);
void make_available(processor* cpu, int r, WORD64 lmd);
BOOL waw(const pipeline* pipe, int type, int function, int r);
BOOL already_target(const pipeline* pipe, int reg);
BOOL already_waitedfor(const pipeline* pipe, int reg);

} // namespace qtmips64
