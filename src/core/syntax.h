// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "lexer.h"
#include "types.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace qtmips64 {

enum class DiagnosticSeverity
{
	Error,
	Warning
};

struct Diagnostic
{
	SourceLocation location;
	DiagnosticSeverity severity = DiagnosticSeverity::Error;
	std::string message;
};

enum class OperandKind
{
	Register,
	FloatRegister,
	Immediate,
	Floating,
	Symbol,
	String,
	Memory
};

struct Operand
{
	OperandKind kind = OperandKind::Immediate;
	std::string text;
	int reg = -1;
	WORD64 value = 0;
	double floating = 0;
	SourceLocation location;
};

struct ParsedInstruction
{
	std::string mnemonic;
	std::vector<Operand> operands;
	SourceLocation location;
};

struct ParsedDirective
{
	std::string name;
	std::vector<Operand> operands;
	SourceLocation location;
};

struct ParsedLine
{
	int number = 0;
	std::string text;
	std::string label;
	SourceLocation labelLocation;
	std::optional<ParsedInstruction> instruction;
	std::optional<ParsedDirective> directive;
};

struct Program
{
	std::vector<ParsedLine> lines;
};

struct ParseResult
{
	Program program;
	std::vector<Diagnostic> diagnostics;
};

// Parse assembly source into a side-effect-free representation.  Symbol
// resolution and operand-type validation are intentionally left to later
// stages.
ParseResult parseProgram(std::string_view source);

// Validate operand kinds and directive names without resolving symbols.
std::vector<Diagnostic> validateProgram(const Program& program);

// Parse and validate a source buffer.  This is the entry point intended for
// live editor feedback; it has no side effects.
std::vector<Diagnostic> validateSource(std::string_view source);

} // namespace qtmips64
