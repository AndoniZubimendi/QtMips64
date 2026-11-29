// QtMips64 - port portable a Qt6 de WinMIPS64.
#pragma once

#include "types.h"

#include <string>
#include <string_view>
#include <vector>

namespace qtmips64 {

struct SourceLocation
{
	int line = 1;
	int column = 1;
};

enum class TokenKind
{
	EndOfFile,
	EndOfLine,
	Identifier,
	Register,
	FloatRegister,
	InvalidRegister,
	Number,
	Floating,
	String,
	Directive,
	Comma,
	Colon,
	LParen,
	RParen,
	Comment,
	Unknown
};

struct Token
{
	TokenKind kind = TokenKind::Unknown;
	std::string text;
	SourceLocation location;
	int reg = -1;
	WORD64 value = 0;
	double floating = 0;
};

// Tokenize an assembly source.  Comments are returned as tokens so that the
// editor can use the same stream for syntax highlighting.
std::vector<Token> tokenize(std::string_view source);

} // namespace qtmips64
