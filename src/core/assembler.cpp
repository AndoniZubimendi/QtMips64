// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "assembler.h"
#include "instruction_set.h"
#include "packing.h"
#include "parser.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <iterator>
#include <string>

namespace qtmips64 {

namespace {

std::string decode_string_literal(const std::string& text)
{
	std::string result;
	for (std::size_t i = 0; i < text.size(); ++i)
	{
		if (text[i] != '\\' || i + 1 >= text.size())
		{
			result.push_back(text[i]);
			continue;
		}
		const char next = text[++i];
		switch (next)
		{
		case 'n': result.push_back('\n'); break;
		case 't': result.push_back('\t'); break;
		case 'r': result.push_back('\r'); break;
		case '0': result.push_back('\0'); break;
		default: result.push_back(next); break;
		}
	}
	return result;
}

std::string lower_ascii(std::string text)
{
	for (char& c : text)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return text;
}


} // namespace


Assembler::Assembler(Memory& memory, const unsigned codeSize, const unsigned dataSize)
	: memory_(memory), codeSize_(codeSize), dataSize_(dataSize)
{
	resize(codeSize_, dataSize_);
}

void Assembler::resize(const unsigned codeSize, const unsigned dataSize)
{
	codeSize_ = codeSize;
	dataSize_ = dataSize;
	codelines_.assign(codeSize_ / 4, std::string());
	assembly_.assign(codeSize_ / 4, std::string());
	mnemonic_.assign(codeSize_ / 4, std::string());
	codeLineNumbers_.assign(codeSize_ / 4, 0);
	datalines_.assign(dataSize_ / STEP, std::string());
}

void Assembler::reset()
{
	codeptr_ = dataptr_ = codeSymptr_ = dataSymptr_ = 0;
	codeOrData_ = 0;
	parseError_.clear();
	for (auto& line : codelines_) line.clear();
	for (auto& line : assembly_) line.clear();
	for (auto& line : mnemonic_) line.clear();
	for (auto& n : codeLineNumbers_) n = 0;
	for (auto& line : datalines_) line.clear();
	std::ranges::fill(codeTable_, symbol_table{});
	std::ranges::fill(dataTable_, symbol_table{});
}

void Assembler::clearDatalines()
{
	for (auto& line : datalines_) line.clear();
}

// This function reads a line even if not terminated by CR/LF.
int Assembler::mygets(char* line, const int max, std::istream& fp)
{
	int i = 0;
	char ch = 0;

	do
	{
		if (!fp.get(ch))
		{
			if (i == 0) return 1;
			break;
		}
		if (i < max - 3) line[i++] = ch;
		else
		{
			line[i++] = '\n';
			line[i] = '\0';
			do
			{
				if (!fp.get(ch)) break;
			} while (ch != '\n' && ch != '\0');

			return -1;
		}
	} while (ch != '\n' && ch != '\0');

	// Normalize CRLF files (the original used a Windows text-mode stream).
	if (i > 1 && line[i - 1] == '\n' && line[i - 2] == '\r')
	{
		line[i - 2] = '\n';
		i--;
	}
	else if (i > 0 && line[i - 1] == '\r')
	{
		i--;
	}
	if (ch != '\n') line[i++] = '\n'; // put in a CR if not one already
	line[i] = '\0';
	return 0;
}

LoadResult Assembler::assemble(const std::filesystem::path& path)
{
	std::ifstream asmfile(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo.";
		return LoadResult::CannotOpen;
	}
	return assemble(asmfile);
}

LoadResult Assembler::assemble(std::istream& asmfile)
{
	const std::string source((std::istreambuf_iterator<char>(asmfile)),
	                         std::istreambuf_iterator<char>());
	ParseResult parsed = parseProgram(source);
	if (!parsed.diagnostics.empty())
	{
		const Diagnostic& diagnostic = parsed.diagnostics.front();
		parseError_ = "Pasada 1 - Error en línea " +
			std::to_string(diagnostic.location.line) + "\n" + diagnostic.message;
		return LoadResult::FirstPassError;
	}

	const std::vector<Diagnostic> diagnostics = validateProgram(parsed.program);
	if (!diagnostics.empty())
	{
		const Diagnostic& diagnostic = diagnostics.front();
		const bool firstPass =
			diagnostic.message.find("desconocida") != std::string::npos;
		parseError_ = (firstPass ? "Pasada 1 - Error en línea " :
		                            "Pasada 2 - Error en línea ") +
			std::to_string(diagnostic.location.line) + "\n" + diagnostic.message;
		return firstPass ? LoadResult::FirstPassError : LoadResult::SecondPassError;
	}

	return assembleProgram(parsed.program);
}

LoadResult Assembler::assembleProgram(const Program& program)
{
	reset();
	parseError_.clear();

	int errors = 0;
	int errorLine = 0;
	std::string errorDetail;

	auto fail = [&](const int line, const std::string& detail) {
		if (errors == 0)
		{
			errorLine = line;
			errorDetail = detail;
		}
		++errors;
	};

	auto lookupSymbol = [this](const symbol_table* table, const unsigned count,
	                           const std::string& name, WORD32* value) {
		for (unsigned i = 0; i < count; ++i)
		{
			if (table[i].symb == name)
			{
				*value = table[i].value;
				return true;
			}
		}
		return false;
	};

	auto numericOperand = [](const Operand& operand, WORD64* value) {
		if (operand.kind != OperandKind::Immediate) return false;
		*value = operand.value;
		return true;
	};

	auto dataOperand = [&](const Operand& operand, WORD32* value) {
		if (operand.kind == OperandKind::Immediate)
		{
			*value = static_cast<WORD32>(operand.value);
			return true;
		}
		if (operand.kind == OperandKind::Symbol)
			return lookupSymbol(dataTable_.data(), dataSymptr_, operand.text, value);
		return false;
	};

	auto codeOperand = [&](const Operand& operand, WORD32* value) {
		if (operand.kind == OperandKind::Immediate)
		{
			*value = static_cast<WORD32>(operand.value);
			return true;
		}
		if (operand.kind == OperandKind::Symbol)
			return lookupSymbol(codeTable_.data(), codeSymptr_, operand.text, value);
		return false;
	};

	auto memoryOperand = [&](const Operand& operand, WORD32* offset, int* base) {
		if (operand.kind != OperandKind::Memory) return false;
		*base = operand.reg;
		if (operand.text.empty())
		{
			*offset = 0;
			return true;
		}
		const char first = operand.text[0];
		if (std::isdigit(static_cast<unsigned char>(first)) ||
		    first == '-' || first == '+')
		{
			const char* end = nullptr;
			const WORD64 value = strtoint64(operand.text.c_str(), &end, 0);
			*offset = static_cast<WORD32>(value);
			return end != nullptr && *end == 0;
		}
		return lookupSymbol(dataTable_.data(), dataSymptr_, operand.text, offset);
	};

	// First pass: symbols and sizes.
	for (const ParsedLine& line : program.lines)
	{
		if (errors) break;

		if (!line.label.empty())
		{
			if (codeOrData_ == CODE)
			{
				if (codeSymptr_ >= SYMTABSIZE)
					fail(line.number, "La tabla de símbolos de código está llena.");
				else
				{
					codeTable_[codeSymptr_].symb = line.label;
					codeTable_[codeSymptr_].type = CODE;
					codeTable_[codeSymptr_].value = codeptr_;
					++codeSymptr_;
				}
			}
			else if (codeOrData_ == DATA)
			{
				if (dataSymptr_ >= SYMTABSIZE)
					fail(line.number, "La tabla de símbolos de datos está llena.");
				else
				{
					dataTable_[dataSymptr_].symb = line.label;
					dataTable_[dataSymptr_].type = DATA;
					dataTable_[dataSymptr_].value = dataptr_;
					++dataSymptr_;
				}
			}
			else
			{
				fail(line.number, "La etiqueta no está dentro de .data ni .text.");
			}
		}

		if (line.instruction.has_value())
		{
			if (codeOrData_ != CODE)
			{
				fail(line.number, "La instrucción no está dentro de .text.");
			}
			else
			{
				codeptr_ = alignment(static_cast<int>(codeptr_), 4);
				codeptr_ += 4;
				if (codeptr_ > codeSize_)
					fail(line.number, "No existe esa ubicación de memoria.");
			}
		}
		else if (line.directive.has_value())
		{
			const ParsedDirective& directive = *line.directive;
			if (directive.name == ".text" || directive.name == ".code")
			{
				if (!directive.operands.empty())
					fail(line.number, "La directiva no acepta operandos.");
				codeOrData_ = CODE;
			}
			else if (directive.name == ".data" || directive.name == ".global")
			{
				if (!directive.operands.empty())
					fail(line.number, "La directiva no acepta operandos.");
				codeOrData_ = DATA;
			}
			else if (directive.name == ".space")
			{
				if (codeOrData_ == CODE)
				{
					fail(line.number, ".space no es válido en .text.");
				}
				else if (codeOrData_ == DATA)
				{
					WORD64 value = 0;
					if (directive.operands.empty() ||
					    !numericOperand(directive.operands[0], &value))
					{
						fail(line.number, ".space espera un inmediato.");
					}
					else
					{
						dataptr_ += static_cast<unsigned>(value);
						if (dataptr_ > dataSize_)
							fail(line.number, "No existe esa ubicación de memoria.");
					}
				}
			}
			else if (directive.name == ".ascii" || directive.name == ".asciiz")
			{
				if (codeOrData_ == CODE)
				{
					fail(line.number, "La directiva no es válida en .text.");
				}
				else if (codeOrData_ == DATA)
				{
					if (directive.operands.empty() ||
					    directive.operands[0].kind != OperandKind::String)
					{
						fail(line.number, directive.name + " espera una cadena.");
					}
					else
					{
						const std::string value = decode_string_literal(directive.operands[0].text);
						dataptr_ += static_cast<unsigned>(value.size() +
							(directive.name == ".asciiz" ? 1 : 0));
						if (dataptr_ > dataSize_)
							fail(line.number, "No existe esa ubicación de memoria.");
					}
				}
			}
			else if (directive.name == ".align")
			{
				if (codeOrData_ == CODE)
				{
					fail(line.number, ".align no es válido en .text.");
				}
				else if (codeOrData_ == DATA)
				{
					WORD64 value = 0;
					if (directive.operands.empty() ||
					    !numericOperand(directive.operands[0], &value) ||
					    value < 2 || value > 16)
						fail(line.number, ".align espera un valor entre 2 y 16.");
					else
						dataptr_ = alignment(static_cast<int>(dataptr_),
						                     static_cast<int>(value));
				}
			}
			else if (directive.name == ".word" || directive.name == ".word32" ||
			         directive.name == ".word16" || directive.name == ".byte" ||
			         directive.name == ".double")
			{
				if (codeOrData_ == CODE)
				{
					fail(line.number, "La directiva no es válida en .text.");
				}
				else if (codeOrData_ == DATA)
				{
					unsigned step = STEP;
					if (directive.name == ".word32") step = 4;
					else if (directive.name == ".word16") step = 2;
					else if (directive.name == ".byte") step = 1;
					else if (directive.name == ".double") step = STEP;
					dataptr_ += step * static_cast<unsigned>(directive.operands.size());
					if (dataptr_ > dataSize_)
						fail(line.number, "No existe esa ubicación de memoria.");
				}
			}
			else if (directive.name == ".org")
			{
				WORD64 value = 0;
				if (directive.operands.empty() ||
				    !numericOperand(directive.operands[0], &value))
				{
					fail(line.number, ".org espera un inmediato.");
				}
				else if (codeOrData_ == DATA)
				{
					if (value < dataptr_)
						fail(line.number, ".org no puede retroceder.");
					else
						dataptr_ = alignment(static_cast<int>(value), STEP);
				}
				else if (codeOrData_ == CODE)
				{
					if (value < codeptr_ || value > codeSize_)
						fail(line.number, ".org fuera de rango.");
					else
						codeptr_ = alignment(static_cast<int>(value), 4);
				}
				else
				{
					fail(line.number, ".org requiere .data o .text.");
				}
			}
			else
			{
				fail(line.number, "Directiva desconocida: " + directive.name);
			}
		}
		dataptr_ = alignment(static_cast<int>(dataptr_), STEP);
	}

	if (errors)
	{
		parseError_ = "Pasada 1 - Error en línea " + std::to_string(errorLine);
		if (!errorDetail.empty()) parseError_ += "\n" + errorDetail;
		return LoadResult::FirstPassError;
	}

	codeOrData_ = 0;
	codeptr_ = 0;
	dataptr_ = 0;
	errors = 0;
	errorLine = 0;
	errorDetail.clear();

	auto writeByte = [&](const BYTE value) {
		if (dataptr_ >= dataSize_) return false;
		memory_.dataStats()[dataptr_] = WRITTEN;
		memory_.data()[dataptr_++] = value;
		return true;
	};

	auto writeBytes = [&](const BYTE* bytes, const int count) {
		for (int i = 0; i < count; ++i)
			if (!writeByte(bytes[i])) return false;
		return true;
	};

	// Second pass: encode instructions and write data.
	for (const ParsedLine& line : program.lines)
	{
		if (errors) break;

		if (line.instruction.has_value())
		{
			const ParsedInstruction& instruction = *line.instruction;
			const op_code_info* info = findInstruction(instruction.mnemonic);
			WORD32 codeWord = 0;
			int rs = 0;
			int rt = 0;
			int rd = 0;
			WORD32 flags = 0;
			WORD32 w = 0;
			bool error = true;

			const auto operand = [&](const std::size_t index) -> const Operand* {
				return index < instruction.operands.size()
					? &instruction.operands[index] : nullptr;
			};
			const auto integerRegister = [&](const std::size_t index, int* reg) {
				const Operand* value = operand(index);
				if (value == nullptr) return false;
				if (value->kind != OperandKind::Register) return false;
				*reg = value->reg;
				return true;
			};
			const auto floatRegister = [&](const std::size_t index, int* reg) {
				const Operand* value = operand(index);
				if (value == nullptr) return false;
				if (value->kind != OperandKind::FloatRegister) return false;
				*reg = value->reg;
				return true;
			};

			if (info == nullptr)
			{
				fail(line.number, "Instrucción desconocida: " + instruction.mnemonic);
			}
			else
			{
				switch (info->subtype)
				{
				case InstructionType::Nop:
				case InstructionType::Halt:
					error = !instruction.operands.empty();
					break;
				case InstructionType::Store:
				case InstructionType::Load:
				{
					const Operand* memory = operand(1);
					if (!integerRegister(0, &rt) || memory == nullptr ||
					    !memoryOperand(*memory, &w, &rs))
						break;
					error = false;
					break;
				}
				case InstructionType::FStore:
				case InstructionType::FLoad:
				{
					const Operand* memory = operand(1);
					if (!floatRegister(0, &rt) || memory == nullptr ||
					    !memoryOperand(*memory, &w, &rs))
						break;
					error = false;
					break;
				}
				case InstructionType::Reg2I:
				{
					const Operand* value = operand(2);
					if (!integerRegister(0, &rt) || !integerRegister(1, &rs) ||
					    value == nullptr || !dataOperand(*value, &w))
						break;
					error = false;
					break;
				}
				case InstructionType::Reg1I:
				{
					const Operand* value = operand(1);
					if (!integerRegister(0, &rt) || value == nullptr ||
					    !dataOperand(*value, &w))
						break;
					error = false;
					break;
				}
				case InstructionType::JReg:
					if (!integerRegister(0, &rt)) break;
					error = false;
					break;
				case InstructionType::Reg3:
					if (!integerRegister(0, &rd) || !integerRegister(1, &rs) ||
					    !integerRegister(2, &rt))
						break;
					error = false;
					break;
				case InstructionType::Reg3F:
					if (!floatRegister(0, &rd) || !floatRegister(1, &rs) ||
					    !floatRegister(2, &rt))
						break;
					error = false;
					break;
				case InstructionType::Reg2F:
					if (!floatRegister(0, &rd) || !floatRegister(1, &rs))
						break;
					error = false;
					break;
				case InstructionType::Reg2C:
					if (!floatRegister(0, &rs) || !floatRegister(1, &rt))
						break;
					error = false;
					break;
				case InstructionType::RegId:
				case InstructionType::RegDI:
					if (!integerRegister(0, &rt) || !floatRegister(1, &rd))
						break;
					error = false;
					break;
				case InstructionType::Reg2S:
				{
					const Operand* value = operand(2);
					if (!integerRegister(0, &rd) || !integerRegister(1, &rs) ||
					    value == nullptr || !dataOperand(*value, &flags))
						break;
					error = false;
					break;
				}
				case InstructionType::Jump:
				case InstructionType::Bc:
				{
					const Operand* value = operand(0);
					if (value == nullptr || !codeOperand(*value, &w)) break;
					w -= (codeptr_ + 4);
					w = static_cast<SIGNED32>(w) / 4;
					error = false;
					break;
				}
				case InstructionType::Branch:
				{
					const Operand* value = operand(2);
					if (!integerRegister(0, &rt) || !integerRegister(1, &rs) ||
					    value == nullptr || !codeOperand(*value, &w))
						break;
					w -= (codeptr_ + 4);
					w = static_cast<SIGNED32>(w) / 4;
					error = false;
					break;
				}
				case InstructionType::JRegN:
				{
					const Operand* value = operand(1);
					if (!integerRegister(0, &rt) || value == nullptr ||
					    !codeOperand(*value, &w))
						break;
					w -= (codeptr_ + 4);
					w = static_cast<SIGNED32>(w) / 4;
					error = false;
					break;
				}
				case InstructionType::Reg3X:
					break;
				}

				if (!error)
				{
					switch (info->type)
					{
					case I_TYPE:
						if (in_range(w, 0xffff))
							codeWord = (info->op_code | rs << 21 | rt << 16 |
							           (w & 0xffff));
						else
							error = true;
						break;
					case R_TYPE:
						if (in_range(flags, 0x1F))
							codeWord = (info->op_code | rs << 21 | rt << 16 |
							            rd << 11 | flags << 6);
						else
							error = true;
						break;
					case J_TYPE:
						if (in_range(w, 0x3ffffff))
							codeWord = (info->op_code | (w & 0x3ffffff));
						else
							error = true;
						break;
					case F_TYPE:
						codeWord = (info->op_code | rs << 11 | rt << 16 | rd << 6);
						break;
					case M_TYPE:
						codeWord = (info->op_code | rt << 16 | rd << 11);
						break;
					case B_TYPE:
						if (in_range(w, 0xffff))
							codeWord = (info->op_code | (w & 0xffff));
						else
							error = true;
						break;
					default:
						error = true;
						break;
					}
				}
			}

			codeptr_ = alignment(static_cast<int>(codeptr_), 4);
			const int slot = static_cast<int>(codeptr_ / 4);
			if (error)
			{
				codeWord = 0;
				if (codeptr_ < codeSize_)
					memory_.codeStats()[codeptr_] = AssemblyErrorFlag;
				fail(line.number, "Instrucción inválida o mal formada.");
			}
			if (slot < static_cast<int>(codelines_.size()))
				codelines_[static_cast<std::size_t>(slot)] = line.text;
			if (slot < static_cast<int>(assembly_.size()))
				assembly_[static_cast<std::size_t>(slot)] = instruction.mnemonic;
			if (slot < static_cast<int>(mnemonic_.size()))
				mnemonic_[static_cast<std::size_t>(slot)] =
					lower_ascii(instruction.mnemonic);
			if (slot < static_cast<int>(codeLineNumbers_.size()))
				codeLineNumbers_[static_cast<std::size_t>(slot)] = line.number;

			BYTE bytes[4];
			unpack32(codeWord, bytes);
			for (int i = 0; i < 4 && codeptr_ < codeSize_; ++i)
				memory_.code()[codeptr_++] = bytes[i];
		}
		else if (line.directive.has_value())
		{
			const ParsedDirective& directive = *line.directive;
			if (directive.name == ".text" || directive.name == ".code")
			{
				codeOrData_ = CODE;
			}
			else if (directive.name == ".data" || directive.name == ".global")
			{
				codeOrData_ = DATA;
			}
			else if (directive.name == ".ascii" || directive.name == ".asciiz")
			{
				if (codeOrData_ == DATA && !directive.operands.empty())
				{
					const std::string value = decode_string_literal(directive.operands[0].text);
					setDataLine(dataptr_ / STEP, line.text.c_str());
					for (const char ch : value)
						if (!writeByte(static_cast<BYTE>(ch)))
						{
							fail(line.number, "No existe esa ubicación de memoria.");
							break;
						}
					if (directive.name == ".asciiz")
						if (!writeByte(0))
							fail(line.number, "No existe esa ubicación de memoria.");
				}
			}
			else if (directive.name == ".align")
			{
				if (codeOrData_ == DATA && !directive.operands.empty())
				{
					WORD64 value = 0;
					if (numericOperand(directive.operands[0], &value))
					{
						dataptr_ = alignment(static_cast<int>(dataptr_),
						                     static_cast<int>(value));
						setDataLine(dataptr_ / STEP, line.text.c_str());
					}
				}
			}
			else if (directive.name == ".word" || directive.name == ".word32" ||
			         directive.name == ".word16" || directive.name == ".byte" ||
			         directive.name == ".double")
			{
				if (codeOrData_ == DATA)
				{
					setDataLine(dataptr_ / STEP, line.text.c_str());
					for (const Operand& operand : directive.operands)
					{
						BYTE bytes[STEP];
						if (directive.name == ".word")
						{
							WORD64 value = 0;
							if (!numericOperand(operand, &value))
							{
								fail(line.number, ".word espera un número.");
								break;
							}
							unpack(value, bytes);
							if (!writeBytes(bytes, STEP))
							{
								fail(line.number, "No existe esa ubicación de memoria.");
								break;
							}
						}
						else if (directive.name == ".word32")
						{
							WORD32 value = 0;
							if (!dataOperand(operand, &value))
							{
								fail(line.number, ".word32 espera un número o símbolo.");
								break;
							}
							unpack32(value, bytes);
							if (!writeBytes(bytes, 4))
							{
								fail(line.number, "No existe esa ubicación de memoria.");
								break;
							}
						}
						else if (directive.name == ".word16")
						{
							WORD64 value = 0;
							if (!numericOperand(operand, &value) || !in_range(static_cast<WORD32>(value), 0xffff))
							{
								fail(line.number, ".word16 espera un valor de 16 bits.");
								break;
							}
							unpack16(static_cast<WORD16>(value), bytes);
							if (!writeBytes(bytes, 2))
							{
								fail(line.number, "No existe esa ubicación de memoria.");
								break;
							}
						}
						else if (directive.name == ".byte")
						{
							WORD64 value = 0;
							if (!numericOperand(operand, &value) || !in_range(static_cast<WORD32>(value), 0xff))
							{
								fail(line.number, ".byte espera un valor de 8 bits.");
								break;
							}
							if (!writeByte(static_cast<BYTE>(value)))
							{
								fail(line.number, "No existe esa ubicación de memoria.");
								break;
							}
						}
						else
						{
							double value = 0;
							if (operand.kind == OperandKind::Floating)
								value = operand.floating;
							else if (operand.kind == OperandKind::Immediate)
								value = static_cast<double>(operand.value);
							else
							{
								fail(line.number, ".double espera un valor numérico.");
								break;
							}
							DOUBLE64 bits;
							bits.d = value;
							unpack(bits.u, bytes);
							if (!writeBytes(bytes, STEP))
							{
								fail(line.number, "No existe esa ubicación de memoria.");
								break;
							}
						}
					}
				}
			}
			else if (directive.name == ".org")
			{
				WORD64 value = 0;
				if (directive.operands.empty() ||
				    !numericOperand(directive.operands[0], &value))
				{
					fail(line.number, ".org espera un inmediato.");
				}
				else if (codeOrData_ == DATA)
				{
					dataptr_ = alignment(static_cast<int>(value), STEP);
				}
				else if (codeOrData_ == CODE)
				{
					codeptr_ = alignment(static_cast<int>(value), 4);
				}
			}
		}
		dataptr_ = alignment(static_cast<int>(dataptr_), STEP);
	}

	if (errors)
	{
		parseError_ = "Pasada 2 - Error en línea " + std::to_string(errorLine);
		if (!errorDetail.empty())
			parseError_ += "\n" + errorDetail;
		else
			parseError_ += "\nInstrucción inválida o mal formada.";
		return LoadResult::SecondPassError;
	}
	return LoadResult::Success;
}

void Assembler::setParseError(const int line, const std::string& detail)
{
	parseError_ = "Pasada 1 - Error en línea " + std::to_string(line);
	if (!detail.empty()) parseError_ += "\n" + detail;
}

void Assembler::setDataLine(const unsigned index, const char* line)
{
	if (index < datalines_.size())
		datalines_[index] = line ? std::string(line) : std::string();
}

void Assembler::setCodeLine(const unsigned index, const char* line, const int lineNumber)
{
	if (index < codelines_.size())
	{
		codelines_[index] = line ? std::string(line) : std::string();
		codeLineNumbers_[index] = lineNumber;
	}
}


bool Assembler::getcodesym(const char*& ptr, WORD32* m) const {
	return getsym(codeTable_.data(), static_cast<int>(codeSymptr_), ptr, m);
}

bool Assembler::getdatasym(const char*& ptr, WORD32* m) const {
	return getsym(dataTable_.data(), static_cast<int>(dataSymptr_), ptr, m);
}

int Assembler::instruction(const char* start)
{
	int i = 0;
	char text[10];
	const char* ptr = start;

	if (ptr == nullptr) return -1;
	while (i < 10 && !delimiter(*ptr))
	{
		text[i++] = static_cast<char>(std::tolower(static_cast<unsigned char>(*ptr)));
		ptr++;
	}
	if (i > 9) return -1;
	text[i] = 0;

	for (i = 0;; i++)
	{
		if (InstructionSet[i].name == nullptr) return -1;
		if (strcmp(text, InstructionSet[i].name) == 0) break;
	}
	return i;
}

bool Assembler::directive(const int pass, const char* ptr, const char* line)
{
	bool zero, bs;
	WORD32 num;
	WORD64 fw;
	DOUBLE64 db;
	int k, i;
	int sc;
	BYTE b[10];
	char* iptr;

	if (ptr == nullptr || *ptr != '.') return false;

	for (k = 0;; k++)
	{
		if (Directives[k] == nullptr) return false;
		if (!compare(ptr, Directives[k])) continue;
		break;
	}
	while (!delimiter(*ptr)) ptr++;
	zero = true;
	switch (k)
	{
	case 0:     // .space
		if (codeOrData_ == CODE) return false;
		if (!getnum(ptr, &num)) return false;
		if (num == 0) return false;
		if (codeOrData_ == DATA)
		{
			if (pass == 2 && dataptr_ <= dataSize_)
				setDataLine(dataptr_ / STEP, line);
			dataptr_ += num;
		}
		return true;
	case 5:     // .ascii
		zero = false;
		[[fallthrough]];
	case 1:     // .asciiz
		if (codeOrData_ == CODE) return false;
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return -1;
		if (*ptr != '"' && *ptr != '\'') return -1;
		sc = *ptr;
		ptr++;
		num = 0;
		iptr = const_cast<char*>(ptr);
		bs = false;
		while (*iptr != sc)
		{
			if (delimiter(*iptr) == ENDLINE) return false;
			if (bs)
			{
				num++;
				bs = false;
			}
			else
			{
				if (*ptr == '\\') bs = true;
				else num++;
			}
			iptr++;
		}
		if (zero) num++;
		if (codeOrData_ == DATA)
		{
			if (pass == 1)
			{
				dataptr_ += num;
				if (dataptr_ > dataSize_) return false;
			}
			if (pass == 2)
			{
				int ch;
				WORD32 m;
				setDataLine(dataptr_ / STEP, line);
				if (zero) *iptr = 0;
				m = 0;
				bs = false;
				while (m < num)
				{
					m++;
					if (bs)
					{
						if (*ptr == 'n') ch = '\n';
						else ch = *ptr;
						if (dataptr_ < dataSize_)
						{
							memory_.dataStats()[dataptr_] = WRITTEN;
							memory_.data()[dataptr_++] = static_cast<BYTE>(ch);
						}
						bs = false;
					}
					else
					{
						if (*ptr == '\\') bs = true;
						else
						{
							if (dataptr_ < dataSize_)
							{
								memory_.dataStats()[dataptr_] = WRITTEN;
								memory_.data()[dataptr_++] = static_cast<BYTE>(*ptr);
							}
						}
					}
					ptr++;
				}
			}
		}
		return true;
	case 2:            // .align
		if (!getnum(ptr, &num)) return false;
		if (num < 2 || num > 16) return false;
		if (codeOrData_ == CODE) return false;
		if (codeOrData_ == DATA)
		{
			dataptr_ = alignment(static_cast<int>(dataptr_), static_cast<int>(num));
			if (pass == 2)
				setDataLine(dataptr_ / STEP, line);
		}
		return true;
	case 3:            // .word
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getfullnum(ptr, &fw)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack(fw, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getfullnum(ptr, &fw)) return false;
					unpack(fw, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 10:            // .word32
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += AssemblyErrorFlag;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getdatasym(ptr, &num)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack32(num, b);
				for (i = 0; i < 4; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdatasym(ptr, &num)) return false;
					unpack32(num, b);
					for (i = 0; i < 4; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;
	case 11:            // .word16
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += 2;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return false;
			if (!in_range(num, 0xffff)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack16(static_cast<WORD16>(num), b);
				for (i = 0; i < 2; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return false;
					if (!in_range(num, 0xffff)) return false;
					unpack16(static_cast<WORD16>(num), b);
					for (i = 0; i < 2; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 4:            // .byte
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += 1;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getnum(ptr, &num)) return false;
			if (!in_range(num, 0xff)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				if (dataptr_ >= dataSize_) return false;
				memory_.dataStats()[dataptr_] = WRITTEN;
				memory_.data()[dataptr_++] = static_cast<unsigned char>(num);
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getnum(ptr, &num)) return false;
					if (!in_range(num, 0xff)) return false;
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = static_cast<unsigned char>(num);
				}
			}
		}
		return true;
	case 6:      // .global
	case 7:      // .data
		codeOrData_ = DATA;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return false;
		}
		return true;
	case 12:	// double (64 bits)
		if (codeOrData_ == CODE) return false;
		if (pass == 1)
		{
			if (codeOrData_ == DATA)
			{
				do {
					dataptr_ += STEP;
				} while ((ptr = skipover(ptr, ',')) != nullptr);
				if (dataptr_ > dataSize_) return false;
			}
		}
		if (pass == 2)
		{
			if (!getdouble(ptr, &db.d)) return false;
			if (codeOrData_ == DATA)
			{
				setDataLine(dataptr_ / STEP, line);
				unpack(db.u, b);
				for (i = 0; i < STEP; i++)
				{
					if (dataptr_ >= dataSize_) return false;
					memory_.dataStats()[dataptr_] = WRITTEN;
					memory_.data()[dataptr_++] = b[i];
				}
				while ((ptr = skip(ptr, ',')) != nullptr)
				{
					if (!getdouble(ptr, &db.d)) return false;
					unpack(db.u, b);
					for (i = 0; i < STEP; i++)
					{
						if (dataptr_ >= dataSize_) return false;
						memory_.dataStats()[dataptr_] = WRITTEN;
						memory_.data()[dataptr_++] = b[i];
					}
				}
			}
		}
		return true;

	case 13:
	case 8:      // .text
		codeOrData_ = CODE;
		if (pass == 1)
		{
			if (eatwhite(ptr) != nullptr) return false;
		}
		return true;

	case 9:    // .org
		if (codeOrData_ == DATA)
		{
			if (!getnum(ptr, &num)) return false;
			if (num < dataptr_) return false;
			dataptr_ = alignment(static_cast<int>(num), STEP);
			return true;
		}
		if (codeOrData_ == CODE)
		{
			if (!getnum(ptr, &num)) return false;
			if (num < codeptr_ || num > codeSize_) return false;
			codeptr_ = alignment(static_cast<int>(num), 4);
			return true;
		}
		return false;

	default:
		break;
	}
	return false;
}

// Fill in symbol tables and check for syntax errors.
int Assembler::first_pass(const char* line, const int lineptr)
{
	int len;
	const char* ptr = line;

	ptr = eatwhite(ptr);
	if (ptr == nullptr) return 0;
	if (delimiter(*ptr)) return 0;  /* blank line */

	while ((len = is_symbol(ptr)) > 0)
	{
		if (codeOrData_ == 0)
		{
			setParseError(lineptr);
			return 1;
		}
		if (codeOrData_ == CODE)
		{
			if (codeSymptr_ >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de código está llena.");
				return 1;
			}
			codeTable_[codeSymptr_].symb.assign(ptr, static_cast<size_t>(len));
			codeTable_[codeSymptr_].value = codeptr_;
			ptr += len + 1; // skip over the ":"
			codeSymptr_++;
		}
		if (codeOrData_ == DATA)
		{
			if (dataSymptr_ >= SYMTABSIZE)
			{
				setParseError(lineptr, "La tabla de símbolos de datos está llena.");
				return 1;
			}
			dataTable_[dataSymptr_].symb.assign(ptr, static_cast<size_t>(len));
			dataTable_[dataSymptr_].value = dataptr_;
			ptr += len + 1; // skip over the ":"
			dataSymptr_++;
		}
		ptr = eatwhite(ptr);
		if (ptr == nullptr) return 0;
	}
	if (instruction(ptr) >= 0)
	{
		if (codeOrData_ != CODE)
		{
			setParseError(lineptr);
			return 1;
		}
		codeptr_ = alignment(static_cast<int>(codeptr_), 4);
		codeptr_ += 4;
		if (codeptr_ > codeSize_)
		{
			setParseError(lineptr, "No existe esa ubicación de memoria.");
			return 1;
		}
		return 0;
	}
	if (directive(1, ptr, line)) return 0;

	setParseError(lineptr);
	return 1;
}

int Assembler::second_pass(const char* line, int lineptr)
{
	WORD32 w;
	WORD32 op, code_word = 0;
	WORD32 flags = 0;
	BYTE b[4];
	int i, instruct;
	const char* start, * fin;
	int rs, rt, rd, type;
	InstructionType sub;
	bool error = true;

	const char* ptr = line;
	ptr = eatwhite(ptr);
	if (ptr == nullptr)
		return 0;  /* blank line */

	// skip over any symbols on the line
	while (is_symbol(ptr))
	{
		while (*ptr != ':') ptr++;
		ptr++;
		ptr = eatwhite(ptr);
		if (ptr == nullptr) break;
	}

	instruct = instruction(ptr);
	if (instruct < 0)
	{ // no instruction on the line, perhaps a directive?
		if (!directive(2, ptr, line))
		{
			if (ptr != nullptr && codeOrData_ == DATA) return 1;
		}
		return 0;
	}

	// instruction found - parse it out
	start = ptr;
	op = InstructionSet[instruct].op_code;
	sub = InstructionSet[instruct].subtype;
	type = InstructionSet[instruct].type;
	while (!delimiter(*ptr)) ptr++; // advance over instruction
	fin = ptr;
	rs = rt = rd = 0;
	w = 0;
	flags = 0;

	switch (sub)
	{
	case InstructionType::Nop:
	case InstructionType::Halt:
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Store:
	case InstructionType::Load:
		rt = getreg(ptr);
		if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (*ptr == '(') w = 0;
		else if (!getdatasym(ptr, &w)) break;
		ptr = skip(ptr, '('); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ')');
		if (ptr == nullptr) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;
	case InstructionType::FStore:
	case InstructionType::FLoad:
		rt = fgetreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (*ptr == '(') w = 0;
		else if (!getdatasym(ptr, &w)) break;
		ptr = skip(ptr, '('); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ')');
		if (ptr == nullptr) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg1I:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &w)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::JReg:
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg3:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = getreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg3F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2F:
		rd = fgetreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = fgetreg(ptr); if (rs < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2C:
		rs = fgetreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rt = fgetreg(ptr); if (rt < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::RegId:
	case InstructionType::RegDI:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rd = fgetreg(ptr); if (rd < 0) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Reg2S:
		rd = getreg(ptr); if (rd < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getdatasym(ptr, &flags)) break;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Jump:
	case InstructionType::Bc:
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);   /* relative jump */
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::Branch:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		rs = getreg(ptr); if (rs < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	case InstructionType::JRegN:
		rt = getreg(ptr); if (rt < 0) break;
		ptr = skip(ptr, ','); if (eatwhite(ptr) == nullptr) break;
		ptr = eatwhite(ptr);
		if (!getcodesym(ptr, &w)) break;
		w -= (codeptr_ + 4);
		w = static_cast<SIGNED32>(w) / 4;
		if (eatwhite(ptr) != nullptr) break;
		error = false;
		break;

	default:
		error = false;
		break;
	}

	if (!error) switch (type)
	{
	case I_TYPE:
		if (in_range(w, 0xffff))
			code_word = (op | rs << 21 | rt << 16 | (w & 0xffff));
		else error = true;
		break;
	case R_TYPE:
		if (in_range(flags, 0x1F))
			code_word = (op | rs << 21 | rt << 16 | rd << 11 | flags << 6);
		else error = true;
		break;
	case J_TYPE:
		if (in_range(w, 0x3ffffff)) code_word = (op | (w & 0x3ffffff));
		else error = true;
		break;
	case F_TYPE:
		code_word = (op | rs << 11 | rt << 16 | rd << 6);
		break;
	case M_TYPE:
		code_word = (op | rt << 16 | rd << 11);
		break;
	case B_TYPE:
		if (in_range(w, 0xffff)) code_word = (op | (w & 0xffff));
		else error = true;
		break;
	}

	codeptr_ = alignment(static_cast<int>(codeptr_), 4);

	int ret_val = 0;
	if (error)
	{
		code_word = 0;
		if (codeptr_ < codeSize_) memory_.codeStats()[codeptr_] = AssemblyErrorFlag;
		ret_val = 1;
		parseError_ = "Pasada 2 - Error en línea " + std::to_string(lineptr) +
			"\nInstrucción inválida o mal formada.";
	}

	if (ptr == nullptr)
	{
		if (codeptr_ / 4 < assembly_.size())
		{
			assembly_[codeptr_ / 4].clear();
			mnemonic_[codeptr_ / 4].clear();
		}
	}
	else
	{
		const char* end;
		end = ptr;
		int len = static_cast<int>(end - start);
		if (len > 25) len = 25;
		if (codeptr_ / 4 < assembly_.size())
			assembly_[codeptr_ / 4].assign(start, static_cast<size_t>(len));

		len = static_cast<int>(fin - start);
		if (len > 7) len = 7;
		std::string str1(start, static_cast<size_t>(len));
		for (char& c : str1)
			c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		if (codeptr_ / 4 < mnemonic_.size())
			mnemonic_[codeptr_ / 4] = str1;
	}

	setCodeLine(codeptr_ / 4, line, lineptr);
	unpack32(code_word, b);
	for (i = 0; i < 4; i++)
	{
		if (codeptr_ >= codeSize_) break;
		memory_.code()[codeptr_++] = b[i];
	}

	return ret_val;
}


} // namespace qtmips64
