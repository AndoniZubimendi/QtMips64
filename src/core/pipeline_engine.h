// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

namespace qtmips64 {

struct PipelineConfig
{
	bool forwarding = true;
	bool delay_slot = false;
	bool branch_target_buffer = false;
};

// Thin controller around the existing pipeline stages.  It owns no state:
// processor and pipeline are owned by Simulator.  The first iteration only
// moves configuration and tick orchestration out of Simulator; the stage
// functions in pipeline.cpp remain unchanged.
class PipelineEngine
{
public:
	PipelineEngine(processor& cpu, pipeline& pipe);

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
	PipelineConfig config_;
};

} // namespace qtmips64
