// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

#include "utils.h"

namespace qtmips64 {

PipelineEngine::PipelineEngine(processor& cpu, pipeline& pipe)
	: cpu_(cpu), pipe_(pipe)
{
}

int PipelineEngine::tick(RESULT& result)
{
	return clock_tick(&pipe_, &cpu_, config_.forwarding, config_.delay_slot,
	                  config_.branch_target_buffer, &result);
}

} // namespace qtmips64
