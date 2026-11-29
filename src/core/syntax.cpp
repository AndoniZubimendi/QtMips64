// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "syntax.h"

namespace qtmips64 {

namespace {

bool parse_memory_operand(const std::vector<Token>& tokens, std::size_t& index,
                          const std::size_t end, Operand& operand,
                          std::vector<Diagnostic>& diagnostics)
{
	operand.kind = OperandKind::Memory;
	const Token& first = tokens[index];
	operand.location = first.location;

	if (first.kind == TokenKind::Number || first.kind == TokenKind::Identifier)
	{
		operand.text = first.text;
		if (first.kind == TokenKind::Number) operand.value = first.value;
		++index;
	}
	else if (first.kind != TokenKind::LParen)
	{
		diagnostics.push_back({first.location, DiagnosticSeverity::Error,
		                       "se esperaba un desplazamiento de memoria"});
		return false;
	}

	if (index >= end || tokens[index].kind != TokenKind::LParen)
	{
		diagnostics.push_back({first.location, DiagnosticSeverity::Error,
		                       "falta '(' en el operando de memoria"});
		return false;
	}
	++index;

	if (index >= end || tokens[index].kind != TokenKind::Register)
	{
		diagnostics.push_back({first.location, DiagnosticSeverity::Error,
		                       "se esperaba un registro base entre paréntesis"});
		return false;
	}
	operand.reg = tokens[index].reg;
	++index;

	if (index >= end || tokens[index].kind != TokenKind::RParen)
	{
		diagnostics.push_back({first.location, DiagnosticSeverity::Error,
		                       "falta ')' en el operando de memoria"});
		return false;
	}
	++index;
	return true;
}

std::vector<Operand> parse_operands(const std::vector<Token>& tokens,
                                    std::size_t index, const std::size_t end,
                                    std::vector<Diagnostic>& diagnostics)
{
	std::vector<Operand> operands;
	while (index < end)
	{
		const Token& token = tokens[index];
		if (token.kind == TokenKind::Comment) break;
		if (token.kind == TokenKind::Comma)
		{
			++index;
			continue;
		}

		Operand operand;
		operand.location = token.location;
		switch (token.kind)
		{
		case TokenKind::Register:
			operand.kind = OperandKind::Register;
			operand.reg = token.reg;
			operand.text = token.text;
			++index;
			break;
		case TokenKind::FloatRegister:
			operand.kind = OperandKind::FloatRegister;
			operand.reg = token.reg;
			operand.text = token.text;
			++index;
			break;
		case TokenKind::String:
			operand.kind = OperandKind::String;
			operand.text = token.text;
			++index;
			break;
		case TokenKind::Number:
			if (index + 1 < end && tokens[index + 1].kind == TokenKind::LParen)
			{
				if (!parse_memory_operand(tokens, index, end, operand, diagnostics))
					return operands;
			}
			else
			{
				operand.kind = OperandKind::Immediate;
				operand.value = token.value;
				operand.text = token.text;
				++index;
			}
			break;
		case TokenKind::Identifier:
			if (index + 1 < end && tokens[index + 1].kind == TokenKind::LParen)
			{
				if (!parse_memory_operand(tokens, index, end, operand, diagnostics))
					return operands;
			}
			else
			{
				operand.kind = OperandKind::Symbol;
				operand.text = token.text;
				++index;
			}
			break;
		case TokenKind::LParen:
			if (!parse_memory_operand(tokens, index, end, operand, diagnostics))
				return operands;
			break;
		default:
			diagnostics.push_back({token.location, DiagnosticSeverity::Error,
			                       "operando inesperado"});
			++index;
			continue;
		}
		operands.push_back(std::move(operand));
	}
	return operands;
}

} // namespace

ParseResult parseProgram(const std::string_view source)
{
	ParseResult result;
	const std::vector<Token> tokens = tokenize(source);

	std::size_t index = 0;
	int lineNumber = 1;
	while (true)
	{
		std::vector<Token> lineTokens;
		while (index < tokens.size() &&
		       tokens[index].kind != TokenKind::EndOfLine &&
		       tokens[index].kind != TokenKind::EndOfFile)
		{
			lineTokens.push_back(tokens[index]);
			++index;
		}

		ParsedLine line;
		line.number = lineNumber;

		std::size_t start = 0;
		if (lineTokens.size() >= 2 &&
		    lineTokens[0].kind == TokenKind::Identifier &&
		    lineTokens[1].kind == TokenKind::Colon)
		{
			line.label = lineTokens[0].text;
			start = 2;
		}

		if (start < lineTokens.size() &&
		    lineTokens[start].kind != TokenKind::Comment)
		{
			const Token& first = lineTokens[start];
			if (first.kind == TokenKind::Directive)
			{
				ParsedDirective directive;
				directive.name = first.text;
				directive.location = first.location;
				directive.operands = parse_operands(lineTokens, start + 1,
				                                    lineTokens.size(),
				                                    result.diagnostics);
				line.directive = std::move(directive);
			}
			else if (first.kind == TokenKind::Identifier)
			{
				ParsedInstruction instruction;
				instruction.mnemonic = first.text;
				instruction.location = first.location;
				instruction.operands = parse_operands(lineTokens, start + 1,
				                                      lineTokens.size(),
				                                      result.diagnostics);
				line.instruction = std::move(instruction);
			}
			else
			{
				result.diagnostics.push_back(
					{first.location, DiagnosticSeverity::Error,
					 "se esperaba una etiqueta, una directiva o una instrucción"});
			}
		}

		result.program.lines.push_back(std::move(line));

		if (index < tokens.size() && tokens[index].kind == TokenKind::EndOfLine)
		{
			++index;
			++lineNumber;
			continue;
		}
		break;
	}

	return result;
}

} // namespace qtmips64
