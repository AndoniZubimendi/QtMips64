// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "assembler.h"
#include "load_result.h"

#include <filesystem>
#include <string>
#include <vector>

namespace qtmips64 {

class Memory;

// Owns the assembler, the last successfully loaded file and its error text.
// It does not reset the machine: callers decide when to reset CPU/pipeline/
// memory before invoking assemble().
class ProgramLoader
{
public:
	ProgramLoader(Memory& memory, unsigned codeSize, unsigned dataSize);

	void resize(unsigned codeSize, unsigned dataSize);
	void resetAssembler();
	void clearDatalines();

	LoadResult assemble(const std::filesystem::path& path);
	LoadResult assembleText(const std::string& text, const std::filesystem::path& logicalPath = {});

	const std::filesystem::path& lastFile() const { return lastFile_; }
	const std::string& errorText() const { return errorText_; }
	void clearError() { errorText_.clear(); }
	const std::string& parseError() const { return assembler_.parseError(); }

	const std::vector<std::string>& codelines() const { return assembler_.codelines(); }
	const std::vector<std::string>& datalines() const { return assembler_.datalines(); }
	const std::vector<std::string>& assembly() const { return assembler_.assembly(); }
	const std::vector<std::string>& mnemonic() const { return assembler_.mnemonic(); }
	const std::vector<int>& codeLineNumbers() const { return assembler_.codeLineNumbers(); }
	unsigned assembledCodeSize() const { return assembler_.assembledCodeSize(); }

private:
	Assembler assembler_;
	std::filesystem::path lastFile_;
	std::string errorText_;
};

} // namespace qtmips64
