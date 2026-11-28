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

	PipelineStatus tick(RESULT& result);

private:
	PipelineStatus if_stage() const;
	PipelineStatus id_stage(int& rawreg) const;
	PipelineStatus ex_div(int& rawreg) const;
	void ex_mul(int& rawreg, std::span<PipelineStatus> status) const;
	void ex_add(int& rawreg, std::span<PipelineStatus> status) const;
	PipelineStatus ex_int(int& rawreg) const;
	PipelineStatus mem_stage(int& rawreg) const;
	PipelineStatus wb_stage() const;

	processor& cpu_;
	pipeline& pipe_;
	Terminal& terminal_;
	PipelineConfig config_;
};

} // namespace qtmips64
