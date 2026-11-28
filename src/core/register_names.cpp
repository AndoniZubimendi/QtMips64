// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "register_names.h"

#include <array>
#include <cstdio>

namespace qtmips64 {

namespace {

constexpr std::array<const char*, 32> ConventionalRegisterName = {
	"0 ", "at", "v0", "v1", "a0", "a1", "a2", "a3",
	"t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
	"s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
	"t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"
};

} // namespace

char* registerName(const int regnum, char* buffer, const bool registerAsNumber)
{
	if (registerAsNumber)
		snprintf(buffer, 10, "R%d=  ", regnum);
	else
		snprintf(buffer, 10, "$%s=  ", ConventionalRegisterName[regnum]);

	return buffer;
}

} // namespace qtmips64
