// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "test_common.h"

#include <iostream>

int main()
{
	qtmips64::tests::testArithmetic();
	qtmips64::tests::testBranchLoop();
	qtmips64::tests::testIo();
	qtmips64::tests::testDataDirectives();
	qtmips64::tests::testFloatingPoint();
	qtmips64::tests::testCrlfAndBom();
	qtmips64::tests::testExamples();
	qtmips64::tests::testGraphics();
	qtmips64::tests::testKeyboardInput();
	qtmips64::tests::testErrors();
	qtmips64::tests::testLoadText();
	qtmips64::tests::testBreakpoints();
	qtmips64::tests::testParserCharacterization();
	qtmips64::tests::testLocalLabels();
	qtmips64::tests::testEventLogIntegration();
	qtmips64::tests::testTimeMachine();
	qtmips64::tests::testCycleDisplayMapping();
	qtmips64::tests::testEventLogTimeTravel();
	qtmips64::tests::testRegisterProducer();
	qtmips64::tests::testArchitectureAndReset();
	qtmips64::tests::testStepOutcomeEvents();
	qtmips64::tests::testSimulatorAccessors();
	qtmips64::tests::testPipelineOptions();
	qtmips64::tests::testCallLinkDelaySlot();
	qtmips64::tests::testDelaySlotUnpredictable();
	qtmips64::tests::testFatalRuntimeErrors();
	qtmips64::tests::testStructuralStallAccounting();
	qtmips64::tests::testDmulLoadWaw();
	qtmips64::tests::testStallLocations();
	qtmips64::tests::testFpStructuralStall();
	qtmips64::tests::testFpStoreStageStalls();
	qtmips64::tests::testIdWbOverlap();
	qtmips64::tests::testMaxTwoRawLabelsPerInstruction();
	qtmips64::tests::testCycleCellLabels();
	qtmips64::tests::testMemoryModelConsistency();

	if (qtmips64::tests::failures != 0)
	{
		std::cerr << qtmips64::tests::failures << " prueba(s) fallaron.\n";
		return 1;
	}

	std::cout << "Todas las pruebas del simulador pasaron.\n";
	return 0;
}
