#pragma once

//
// Portable QtMips64 simulation engine.
//
// This class is the Qt port of WinMIPS64's CWinMIPS64Doc minus every MFC dependency:
// assembler, loader, breakpoints, pipeline ticking and the memory-mapped I/O
// state live here.  The Qt views only read this state and call the public
// operations below.
//

#include "types.h"
#include "utils.h"

#include <filesystem>
#include <iosfwd>
#include <string>
#include <vector>

namespace qtmips64 {

class Simulator
{
public:
	static constexpr unsigned SYMTABSIZE = 1000;

	// Architecture defaults (same as the original application).
	unsigned CODESIZE = 0x400;
	unsigned DATASIZE = 0x400;
	unsigned ADD_LATENCY = 4;
	unsigned MUL_LATENCY = 7;
	unsigned DIV_LATENCY = 24;

	bool forwarding = true;
	bool delay_slot = false;
	bool branch_target_buffer = false;
	bool registers_as_numbers = false;

	processor cpu{};
	pipeline pipe{};

	std::vector<std::string> codelines;
	std::vector<std::string> datalines;
	std::vector<std::string> assembly;
	std::vector<std::string> mnemonic;

	// Last loaded file.  It is used by reload() and shown in the title bar.
	std::filesystem::path lastFile;

	symbol_table code_table[SYMTABSIZE]{};
	symbol_table data_table[SYMTABSIZE]{};
	unsigned codeptr = 0;
	unsigned dataptr = 0;
	unsigned code_symptr = 0;
	unsigned data_symptr = 0;
	int CODEORDATA = 0;

	unsigned cycles = 0;
	unsigned instructions = 0;
	unsigned loads = 0;
	unsigned stores = 0;
	unsigned branch_taken_stalls = 0;
	unsigned branch_misprediction_stalls = 0;
	unsigned raw_stalls = 0;
	unsigned waw_stalls = 0;
	unsigned war_stalls = 0;
	unsigned structural_stalls = 0;

	int multi = 5;
	bool simulation_running = false;
	bool restart = false;
	int stall_type = 0;
	int stalls = 0;
	int amount = 0;

	record history[50]{};
	WORD32 entries = 1;
	WORD32 offset = 0;

	// Human readable feedback for the status bar (Spanish, like the original).
	std::string statusText;

	Simulator();
	~Simulator();

	Simulator(const Simulator&) = delete;
	Simulator& operator=(const Simulator&) = delete;

	// ---------------------------------------------------------------------
	// Control
	// ---------------------------------------------------------------------

	// Reset the processor but keep code/data memory contents (Ctrl+R).
	void reset();

	// Reset the processor and clear data memory (Ctrl+F).
	void fullReset();

	// Load and assemble a file.  Returns 0 on success, 1 if the file cannot
	// be opened, 2 on first-pass errors and 3 on second-pass errors.
	int loadFile(const std::filesystem::path& path, std::string* error = nullptr);

	// Re-load lastFile.  Returns 0 when there is nothing to reload.
	int reload(std::string* error = nullptr);

	// Execute one clock cycle.  Returns OK, HALTED or WAITING_FOR_INPUT.
	int step(bool showStatus = true);

	// Execute up to count cycles, stopping early on halt or input.
	int stepMulti(int count, bool showStatus = true);

	void toggleBreakpoint(WORD32 address);

	// Feed one byte to the dumb terminal (keyboard mode 1 or 2).
	// Returns true when the simulation should resume automatically.
	bool inputChar(unsigned int nChar);

	void refreshTerminalMetrics();

	bool waitingForInput() const { return cpu.keyboard != 0; }
	bool halted() const { return cpu.status == HALTED; }

	const std::string& errorText() const { return errorText_; }

	// Change code/data sizes and FP latencies, then reallocate everything.
	void setArchitecture(unsigned codeBits, unsigned dataBits,
	                     unsigned addLatency, unsigned mulLatency,
	                     unsigned divLatency);

private:
	// Owned storage.  processor keeps raw pointers because pipeline.cpp uses
	// the same struct as the MFC build.
	std::vector<BYTE> codeMem_;
	std::vector<BYTE> cstatMem_;
	std::vector<BYTE> dataMem_;
	std::vector<BYTE> dstatMem_;
	std::vector<WORD32> screenMem_;

	std::string inputLine_;
	std::string errorText_;
	std::string parseError_;

	void allocateMemory();
	void bindProcessorPointers();
	void clear();
	void resetState();

	int mygets(char* line, int max, std::istream& fp);
	int openit(const std::filesystem::path& path);
	int openfile(const std::filesystem::path& path);

	BOOL getcodesym(const char*& ptr, WORD32* m);
	BOOL getdatasym(const char*& ptr, WORD32* m);
	int instruction(const char* start);
	BOOL directive(int pass, const char* ptr, const char* line);
	int first_pass(const char* line, int lineptr);
	int second_pass(const char* line, int lineptr);

	void process_result(RESULT* result, BOOL show);
	int one_cycle(pipeline* pipearg, processor* cpuarg, BOOL show);
	void check_stalls(int status, const char* str, int rawreg, std::string& txt);
	void update_history(pipeline* pipearg, processor* cpuarg, RESULT* result);
	int update_io(processor* cpuarg);

	void setParseError(int line, const std::string& detail = std::string());
	void setDataLine(unsigned index, const char* line);
	void setCodeLine(unsigned index, const char* line);
};

} // namespace qtmips64
