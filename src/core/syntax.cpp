// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "syntax.h"

#include "instruction_set.h"

#include <iterator>
#include <set>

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
		if (index < end && tokens[index].kind == TokenKind::InvalidRegister)
		{
			diagnostics.push_back({tokens[index].location, DiagnosticSeverity::Error,
			                       "registro inválido: " + tokens[index].text});
		}
		else
		{
			diagnostics.push_back({first.location, DiagnosticSeverity::Error,
			                       "se esperaba un registro base entre paréntesis"});
		}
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
		case TokenKind::InvalidRegister:
			diagnostics.push_back({token.location, DiagnosticSeverity::Error,
			                       "registro inválido: " + token.text});
			++index;
			continue;
		case TokenKind::String:
			operand.kind = OperandKind::String;
			operand.text = token.text;
			++index;
			break;
		case TokenKind::Floating:
			operand.kind = OperandKind::Floating;
			operand.floating = token.floating;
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
		case TokenKind::Directive:
			operand.kind = OperandKind::Symbol;
			operand.text = token.text;
			++index;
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


enum class OperandExpect
{
	IntegerRegister,
	FloatRegister,
	ImmediateOrSymbol,
	Memory,
	String
};

bool matches(const Operand& operand, const OperandExpect expected)
{
	switch (expected)
	{
	case OperandExpect::IntegerRegister:
		return operand.kind == OperandKind::Register;
	case OperandExpect::FloatRegister:
		return operand.kind == OperandKind::FloatRegister;
	case OperandExpect::ImmediateOrSymbol:
		return operand.kind == OperandKind::Immediate ||
		       operand.kind == OperandKind::Symbol;
	case OperandExpect::Memory:
		return operand.kind == OperandKind::Memory;
	case OperandExpect::String:
		return operand.kind == OperandKind::String;
	}
	return false;
}

const char* expectedName(const OperandExpect expected)
{
	switch (expected)
	{
	case OperandExpect::IntegerRegister: return "un registro entero";
	case OperandExpect::FloatRegister: return "un registro flotante";
	case OperandExpect::ImmediateOrSymbol: return "un inmediato o símbolo";
	case OperandExpect::Memory: return "un operando de memoria";
	case OperandExpect::String: return "una cadena";
	}
	return "un operando";
}

std::vector<OperandExpect> expectedOperands(const InstructionType subtype)
{
	switch (subtype)
	{
	case InstructionType::Nop:
	case InstructionType::Halt:
		return {};
	case InstructionType::Store:
	case InstructionType::Load:
		return {OperandExpect::IntegerRegister, OperandExpect::Memory};
	case InstructionType::FStore:
	case InstructionType::FLoad:
		return {OperandExpect::FloatRegister, OperandExpect::Memory};
	case InstructionType::Reg2I:
		return {OperandExpect::IntegerRegister, OperandExpect::IntegerRegister,
		        OperandExpect::ImmediateOrSymbol};
	case InstructionType::Reg1I:
		return {OperandExpect::IntegerRegister, OperandExpect::ImmediateOrSymbol};
	case InstructionType::JReg:
		return {OperandExpect::IntegerRegister};
	case InstructionType::Reg3:
		return {OperandExpect::IntegerRegister, OperandExpect::IntegerRegister,
		        OperandExpect::IntegerRegister};
	case InstructionType::Reg3F:
		return {OperandExpect::FloatRegister, OperandExpect::FloatRegister,
		        OperandExpect::FloatRegister};
	case InstructionType::Reg2F:
	case InstructionType::Reg2C:
		return {OperandExpect::FloatRegister, OperandExpect::FloatRegister};
	case InstructionType::RegId:
	case InstructionType::RegDI:
		return {OperandExpect::IntegerRegister, OperandExpect::FloatRegister};
	case InstructionType::Reg2S:
		return {OperandExpect::IntegerRegister, OperandExpect::IntegerRegister,
		        OperandExpect::ImmediateOrSymbol};
	case InstructionType::Jump:
	case InstructionType::Bc:
		return {OperandExpect::ImmediateOrSymbol};
	case InstructionType::Branch:
		return {OperandExpect::IntegerRegister, OperandExpect::IntegerRegister,
		        OperandExpect::ImmediateOrSymbol};
	case InstructionType::JRegN:
		return {OperandExpect::IntegerRegister, OperandExpect::ImmediateOrSymbol};
	case InstructionType::Reg3X:
		return {OperandExpect::IntegerRegister, OperandExpect::IntegerRegister,
		        OperandExpect::IntegerRegister};
	}
	return {};
}

void validateInstruction(const ParsedInstruction& instruction,
                         std::vector<Diagnostic>& diagnostics)
{
	const op_code_info* info = findInstruction(instruction.mnemonic);
	if (info == nullptr)
	{
		diagnostics.push_back({instruction.location, DiagnosticSeverity::Error,
		                       "instrucción desconocida: " + instruction.mnemonic});
		return;
	}

	const std::vector<OperandExpect> expected = expectedOperands(info->subtype);
	if (instruction.operands.size() != expected.size())
	{
		diagnostics.push_back(
			{instruction.location, DiagnosticSeverity::Error,
			 instruction.mnemonic + " espera " + std::to_string(expected.size()) +
			 " operandos, se encontraron " +
			 std::to_string(instruction.operands.size())});
		return;
	}

	for (std::size_t i = 0; i < expected.size(); ++i)
	{
		if (!matches(instruction.operands[i], expected[i]))
		{
			diagnostics.push_back(
				{instruction.operands[i].location, DiagnosticSeverity::Error,
				 "se esperaba " + std::string(expectedName(expected[i])) +
				 " en el operando " + std::to_string(i + 1) + " de " +
				 instruction.mnemonic});
		}
	}
}

void validateDirective(const ParsedDirective& directive,
                       std::vector<Diagnostic>& diagnostics)
{
	if (!isDirective(directive.name))
	{
		diagnostics.push_back({directive.location, DiagnosticSeverity::Error,
		                       "directiva desconocida: " + directive.name});
		return;
	}

	if (directive.name == ".ascii" || directive.name == ".asciiz")
	{
		if (directive.operands.empty() ||
		    directive.operands[0].kind != OperandKind::String)
		{
			diagnostics.push_back(
				{directive.location, DiagnosticSeverity::Error,
				 directive.name + " espera una cadena"});
		}
	}
	else if (directive.name == ".global")
	{
		if (directive.operands.empty())
		{
			diagnostics.push_back(
				{directive.location, DiagnosticSeverity::Error,
				 ".global espera al menos un símbolo"});
		}
		else
		{
			for (const Operand& operand : directive.operands)
			{
				if (operand.kind != OperandKind::Symbol)
				{
					diagnostics.push_back(
						{operand.location, DiagnosticSeverity::Error,
						 ".global espera un símbolo"});
				}
			}
		}
	}
	else if (directive.name == ".space" || directive.name == ".align" ||
	         directive.name == ".org")
	{
		if (directive.operands.empty() ||
		    directive.operands[0].kind != OperandKind::Immediate)
		{
			diagnostics.push_back(
				{directive.location, DiagnosticSeverity::Error,
				 directive.name + " espera un inmediato"});
		}
	}
	else if (directive.name == ".word" || directive.name == ".word32" ||
	         directive.name == ".word16" || directive.name == ".byte" ||
	         directive.name == ".double")
	{
		if (directive.operands.empty())
		{
			diagnostics.push_back(
				{directive.location, DiagnosticSeverity::Error,
				 directive.name + " espera al menos un valor"});
		}
		else if (directive.name == ".double")
		{
			for (const Operand& operand : directive.operands)
			{
				if (operand.kind != OperandKind::Immediate &&
				    operand.kind != OperandKind::Floating &&
				    operand.kind != OperandKind::Symbol)
				{
					diagnostics.push_back(
						{operand.location, DiagnosticSeverity::Error,
						 ".double espera un valor numérico"});
				}
			}
		}
	}
}

}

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
		if (index < tokens.size() &&
		    (tokens[index].kind == TokenKind::EndOfLine ||
		     tokens[index].kind == TokenKind::EndOfFile))
			line.text = tokens[index].text;

		std::size_t start = 0;
		if (lineTokens.size() >= 2 &&
		    (lineTokens[0].kind == TokenKind::Identifier ||
		     lineTokens[0].kind == TokenKind::Directive) &&
		    lineTokens[1].kind == TokenKind::Colon)
		{
			line.label = lineTokens[0].text;
			line.labelLocation = lineTokens[0].location;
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

std::vector<Diagnostic> validateProgram(const Program& program)
{
	std::vector<Diagnostic> diagnostics;
	std::set<std::string> globalLabels;
	for (const ParsedLine& line : program.lines)
	{
		if (!line.label.empty() && line.label.front() != '.')
		{
			if (!globalLabels.insert(line.label).second)
			{
				diagnostics.push_back(
					{line.labelLocation, DiagnosticSeverity::Error,
					 "etiqueta duplicada: " + line.label});
			}
		}
		if (line.instruction.has_value())
			validateInstruction(*line.instruction, diagnostics);
		if (line.directive.has_value())
			validateDirective(*line.directive, diagnostics);
	}
	return diagnostics;
}


std::vector<Diagnostic> validateSource(const std::string_view source)
{
	ParseResult parsed = parseProgram(source);
	std::vector<Diagnostic> diagnostics = std::move(parsed.diagnostics);
	std::vector<Diagnostic> semantic = validateProgram(parsed.program);
	diagnostics.insert(diagnostics.end(),
	                   std::make_move_iterator(semantic.begin()),
	                   std::make_move_iterator(semantic.end()));
	return diagnostics;
}


} // namespace qtmips64
