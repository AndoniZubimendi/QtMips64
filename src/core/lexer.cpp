// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "lexer.h"

#include "parser.h"

#include <cctype>
#include <cstdlib>
#include <cstring>

namespace qtmips64 {

namespace {

bool is_identifier_start(const char c)
{
	return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool is_identifier_char(const char c)
{
	return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '.';
}

bool is_number_start(const char* ptr)
{
	if (std::isdigit(static_cast<unsigned char>(*ptr))) return true;
	if (*ptr == '.' && std::isdigit(static_cast<unsigned char>(ptr[1])))
		return true;
	if ((*ptr == '-' || *ptr == '+') &&
	    (std::isdigit(static_cast<unsigned char>(ptr[1])) ||
	     (ptr[1] == '.' && std::isdigit(static_cast<unsigned char>(ptr[2])))))
		return true;
	return false;
}

bool is_floating_number(const char* ptr)
{
	if (*ptr == '-' || *ptr == '+') ++ptr;
	if (*ptr == '.') return std::isdigit(static_cast<unsigned char>(ptr[1])) != 0;
	while (std::isdigit(static_cast<unsigned char>(*ptr))) ++ptr;
	if (*ptr == '.') return true;
	if ((*ptr == 'e' || *ptr == 'E') &&
	    (std::isdigit(static_cast<unsigned char>(ptr[1])) ||
	     ((ptr[1] == '-' || ptr[1] == '+') &&
	      std::isdigit(static_cast<unsigned char>(ptr[2])))))
		return true;
	return false;
}

} // namespace

std::vector<Token> tokenize(std::string_view source)
{
	std::vector<Token> tokens;
	std::string buffer(source);
	const char* base = buffer.c_str();
	std::size_t index = 0;
	std::size_t lineStart = 0;
	int line = 1;
	int column = 1;

	// Skip UTF-8 BOM.
	if (buffer.size() >= 3 &&
	    static_cast<unsigned char>(buffer[0]) == 0xEF &&
	    static_cast<unsigned char>(buffer[1]) == 0xBB &&
	    static_cast<unsigned char>(buffer[2]) == 0xBF)
	{
		index = 3;
		lineStart = 3;
		column = 1;
	}

	while (index < buffer.size())
	{
		const char c = base[index];
		if (c == ' ' || c == '\t')
		{
			++index;
			++column;
			continue;
		}
		if (c == '\r' || c == '\n')
		{
			Token token;
			token.kind = TokenKind::EndOfLine;
			token.location = {line, column};
			token.text.assign(buffer, lineStart, index - lineStart);
			tokens.push_back(std::move(token));
			if (c == '\r' && index + 1 < buffer.size() && base[index + 1] == '\n')
				++index;
			++index;
			lineStart = index;
			++line;
			column = 1;
			continue;
		}
		if (c == '#' || c == ';')
		{
			Token token;
			token.kind = TokenKind::Comment;
			token.location = {line, column};
			const std::size_t start = index;
			while (index < buffer.size() && base[index] != '\r' && base[index] != '\n')
			{
				++index;
				++column;
			}
			token.text.assign(buffer, start, index - start);
			tokens.push_back(std::move(token));
			continue;
		}
		if (c == ',')
		{
			Token token;
			token.kind = TokenKind::Comma;
			token.text = ",";
			token.location = {line, column};
			tokens.push_back(std::move(token));
			++index;
			++column;
			continue;
		}
		if (c == ':')
		{
			Token token;
			token.kind = TokenKind::Colon;
			token.text = ":";
			token.location = {line, column};
			tokens.push_back(std::move(token));
			++index;
			++column;
			continue;
		}
		if (c == '(')
		{
			Token token;
			token.kind = TokenKind::LParen;
			token.text = "(";
			token.location = {line, column};
			tokens.push_back(std::move(token));
			++index;
			++column;
			continue;
		}
		if (c == ')')
		{
			Token token;
			token.kind = TokenKind::RParen;
			token.text = ")";
			token.location = {line, column};
			tokens.push_back(std::move(token));
			++index;
			++column;
			continue;
		}
		if (c == '"' || c == '\'')
		{
			Token token;
			token.kind = TokenKind::String;
			token.location = {line, column};
			const char quote = c;
			++index;
			++column;
			bool escaped = false;
			while (index < buffer.size())
			{
				const char ch = base[index];
				if (!escaped && ch == quote) break;
				if (!escaped && ch == '\\')
					escaped = true;
				else
					escaped = false;
				token.text.push_back(ch);
				++index;
				++column;
			}
			if (index < buffer.size() && base[index] == quote)
			{
				++index;
				++column;
			}
			tokens.push_back(std::move(token));
			continue;
		}
		if (c == '.' && is_identifier_start(base[index + 1]))
		{
			Token token;
			token.kind = TokenKind::Directive;
			token.location = {line, column};
			const std::size_t start = index;
			++index;
			++column;
			while (index < buffer.size() && is_identifier_char(base[index]))
			{
				++index;
				++column;
			}
			token.text.assign(buffer, start, index - start);
			tokens.push_back(std::move(token));
			continue;
		}
		if (is_number_start(base + index))
		{
			Token token;
			token.location = {line, column};
			const char* end = nullptr;
			if (is_floating_number(base + index))
			{
				token.kind = TokenKind::Floating;
				token.floating = std::strtod(base + index, const_cast<char**>(&end));
			}
			else
			{
				token.kind = TokenKind::Number;
				token.value = strtoint64(base + index, &end, 0);
			}
			const std::size_t length = static_cast<std::size_t>(end - (base + index));
			token.text.assign(base + index, length);
			index += length;
			column += static_cast<int>(length);
			tokens.push_back(std::move(token));
			continue;
		}
		if (is_identifier_start(c))
		{
			const char* ptr = base + index;
			const int freg = fgetreg(ptr);
			if (freg >= 0)
			{
				Token token;
				token.kind = TokenKind::FloatRegister;
				token.reg = freg;
				const std::size_t length = static_cast<std::size_t>(ptr - (base + index));
				token.text.assign(base + index, length);
				token.location = {line, column};
				index += length;
				column += static_cast<int>(length);
				tokens.push_back(std::move(token));
				continue;
			}

			ptr = base + index;
			const int reg = getreg(ptr);
			if (reg >= 0)
			{
				Token token;
				token.kind = TokenKind::Register;
				token.reg = reg;
				const std::size_t length = static_cast<std::size_t>(ptr - (base + index));
				token.text.assign(base + index, length);
				token.location = {line, column};
				index += length;
				column += static_cast<int>(length);
				tokens.push_back(std::move(token));
				continue;
			}

			Token token;
			token.kind = TokenKind::Identifier;
			token.location = {line, column};
			const std::size_t start = index;
			++index;
			++column;
			while (index < buffer.size() && is_identifier_char(base[index]))
			{
				++index;
				++column;
			}
			token.text.assign(buffer, start, index - start);
			tokens.push_back(std::move(token));
			continue;
		}
		if (c == '$')
		{
			const char* ptr = base + index;
			const int reg = getreg(ptr);
			if (reg >= 0)
			{
				Token token;
				token.kind = TokenKind::Register;
				token.reg = reg;
				const std::size_t length = static_cast<std::size_t>(ptr - (base + index));
				token.text.assign(base + index, length);
				token.location = {line, column};
				index += length;
				column += static_cast<int>(length);
				tokens.push_back(std::move(token));
				continue;
			}

			Token token;
			token.kind = TokenKind::InvalidRegister;
			token.location = {line, column};
			const std::size_t start = index;
			++index;
			++column;
			while (index < buffer.size() && is_identifier_char(base[index]))
			{
				++index;
				++column;
			}
			token.text.assign(buffer, start, index - start);
			tokens.push_back(std::move(token));
			continue;
		}

		Token token;
		token.kind = TokenKind::Unknown;
		token.text.assign(1, c);
		token.location = {line, column};
		tokens.push_back(std::move(token));
		++index;
		++column;
	}

	Token eof;
	eof.kind = TokenKind::EndOfFile;
	eof.location = {line, column};
	eof.text.assign(buffer, lineStart, buffer.size() - lineStart);
	tokens.push_back(std::move(eof));
	return tokens;
}

} // namespace qtmips64
