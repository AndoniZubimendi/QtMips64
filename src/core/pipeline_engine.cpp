// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "pipeline_engine.h"

namespace qtmips64 {

PipelineEngine::PipelineEngine(processor& cpu, pipeline& pipe, Terminal& terminal)
	: cpu_(cpu), pipe_(pipe), terminal_(terminal)
{
}

} // namespace qtmips64
