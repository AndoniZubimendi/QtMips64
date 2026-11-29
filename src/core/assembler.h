// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "memory.h"
#include "load_result.h"
#include "syntax.h"
#include "types.h"

#include <array>
#include <filesystem>
#include <istream>
#include <sstream>
#include <string>
#include <vector>

namespace qtmips64 {

// Two-pass MIPS64 assembler.  It owns the symbol tables and the source/assembly
// line views, and writes the assembled program into the supplied Memory.
class Assembler
{
public:
	static constexpr unsigned SYMTABSIZE = 1000;

	Assembler(Memory& memory, unsigned codeSize, unsigned dataSize);

	void resize(unsigned codeSize, unsigned dataSize);
	void reset();
	void clearDatalines();

	// Assemble a file.
	LoadResult assemble(const std::filesystem::path& path);
	// Assemble from an input stream (used by the in-app editor).
	LoadResult assemble(std::istream& input);
	// Assemble an already parsed program.  Symbol resolution and encoding
	// happen here; parsing and validation are side-effect free.
	LoadResult assembleProgram(const Program& program);

	const std::vector<std::string>& codelines() const { return codelines_; }
	const std::vector<std::string>& datalines() const { return datalines_; }
	const std::vector<std::string>& assembly() const { return assembly_; }
	const std::vector<std::string>& mnemonic() const { return mnemonic_; }
	const std::vector<int>& codeLineNumbers() const { return codeLineNumbers_; }

	const std::string& parseError() const { return parseError_; }
	void clearParseError() { parseError_.clear(); }
	void setLoadError(const std::string& message) { parseError_ = message; }

	unsigned assembledCodeSize() const { return codeptr_; }

private:
	static int mygets(char* line, int max, std::istream& fp);

	bool getcodesym(const char*& ptr, WORD32* m) const;
	bool getdatasym(const char*& ptr, WORD32* m) const;

	static int instruction(const char* start);
	bool directive(int pass, const char* ptr, const char* line);
	int first_pass(const char* line, int lineptr);
	int second_pass(const char* line, int lineptr);

	void setParseError(int line, const std::string& detail = std::string());
	void setDataLine(unsigned index, const char* line);
	void setCodeLine(unsigned index, const char* line, int lineNumber = 0);

	Memory& memory_;
	unsigned codeSize_;
	unsigned dataSize_;

	std::vector<std::string> codelines_;
	std::vector<std::string> datalines_;
	std::vector<std::string> assembly_;
	std::vector<std::string> mnemonic_;
	std::vector<int> codeLineNumbers_;

	std::array<symbol_table, SYMTABSIZE> codeTable_{};
	std::array<symbol_table, SYMTABSIZE> dataTable_{};
	unsigned codeptr_ = 0;
	unsigned dataptr_ = 0;
	unsigned codeSymptr_ = 0;
	unsigned dataSymptr_ = 0;
	int codeOrData_ = 0;

	std::string parseError_;
};

} // namespace qtmips64
