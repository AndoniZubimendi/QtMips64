// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

class Terminal;

struct PipelineConfig
{
	bool forwarding = true;
	bool delay_slot = false;
	bool branch_target_buffer = false;
};

// Thin controller around the existing pipeline stages.  It owns no state:
// processor and pipeline are owned by Simulator; the terminal owns the MMIO
// registers used by the MEM stage.
class PipelineEngine
{
public:
	PipelineEngine(processor& cpu, pipeline& pipe, Terminal& terminal);

	void configure(const PipelineConfig& config) { config_ = config; }
	const PipelineConfig& config() const { return config_; }

	int tick(RESULT& result);

private:
	int if_stage();
	int id_stage(int* rawreg);
	int ex_div(int* rawreg);
	void ex_mul(int* rawreg, int* status);
	void ex_add(int* rawreg, int* status);
	int ex_int(int* rawreg);
	int mem_stage(int* rawreg);
	int wb_stage();

	processor& cpu_;
	pipeline& pipe_;
	Terminal& terminal_;
	PipelineConfig config_;
};

} // namespace qtmips64
