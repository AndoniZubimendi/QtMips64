// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "simulator.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace qtmips64::tests {

inline int failures = 0;

inline void check(bool condition, const std::string& message)
{
	if (!condition)
	{
		std::cerr << "FALLO: " << message << "\n";
		failures++;
	}
}

inline std::filesystem::path writeProgram(const std::string& name, const std::string& text)
{
	const auto path = std::filesystem::temp_directory_path() /
		("qtmips64_test_" + name + "_" +
		 std::to_string(reinterpret_cast<std::uintptr_t>(&text)) + ".s");
	std::ofstream out(path, std::ios::binary);
	out << text;
	out.close();
	return path;
}

inline void runToHalt(Simulator& sim, int maxCycles = 100000)
{
	for (int i = 0; i < maxCycles && !sim.halted(); ++i)
	{
		const StepOutcome outcome = sim.step();
		if (outcome.state == StepState::WaitingForInput) break;
	}
}

void testArithmetic();
void testBranchLoop();
void testIo();
void testDataDirectives();
void testFloatingPoint();
void testCrlfAndBom();
void testExamples();
void testGraphics();
void testKeyboardInput();
void testErrors();
void testLoadText();
void testBreakpoints();
void testArchitectureAndReset();
void testStepOutcomeEvents();
void testSimulatorAccessors();
void testPipelineOptions();
void testCallLinkDelaySlot();
void testDelaySlotUnpredictable();
void testFatalRuntimeErrors();
void testStructuralStallAccounting();
void testDmulLoadWaw();
void testStallLocations();
void testFpStructuralStall();
void testFpStoreStageStalls();
void testIdWbOverlap();
void testMaxTwoRawLabelsPerInstruction();
void testCycleCellLabels();
void testMemoryModelConsistency();
void testParserCharacterization();
void testLocalLabels();
void testEventLogIntegration();
void testTimeMachine();
void testCycleDisplayMapping();
void testEventLogTimeTravel();
void testRegisterProducer();

} // namespace qtmips64::tests
