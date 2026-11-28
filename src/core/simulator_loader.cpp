// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <istream>
#include <string>

namespace qtmips64 {

constexpr auto MAX_LINE = 200;

namespace {

std::string pathUtf8(const std::filesystem::path& path)
{
#if defined(__cpp_char8_t)
	const auto value = path.u8string();
	return std::string(reinterpret_cast<const char*>(value.data()), value.size());
#else
	return path.u8string();
#endif
}

} // namespace

int Simulator::mygets(char* line, int max, std::istream& fp)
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

int Simulator::loadFile(const std::filesystem::path& path, std::string* error)
{
	int res = openfile(path);

	if (res != 0)
	{
		lastFile.clear();
		errorText_ = parseError_;
		if (errorText_.empty())
		{
			switch (res)
			{
			case 1: errorText_ = "No se pudo abrir el archivo."; break;
			case 2: errorText_ = "Errores detectados en 1ra Pasada."; break;
			case 3: errorText_ = "Errores detectados en 2da Pasada."; break;
			default: errorText_ = "Error desconocido al cargar el archivo."; break;
			}
		}
		if (error) *error = errorText_;
		statusText = "Error al cargar el archivo";
		return res;
	}

	lastFile = path;
	errorText_.clear();
	statusText = "Archivo cargado - " + pathUtf8(lastFile);
	if (error) error->clear();
	return 0;
}

int Simulator::reload(std::string* error)
{
	if (lastFile.empty())
	{
		if (error) error->clear();
		return 0;
	}
	return loadFile(lastFile, error);
}

int Simulator::openfile(const std::filesystem::path& path)
{
	unsigned i;
	int res;

	resetState();

	std::fill(dataMem_.begin(), dataMem_.end(), BYTE(0));
	std::fill(dstatMem_.begin(), dstatMem_.end(), BYTE(0));
	std::fill(codeMem_.begin(), codeMem_.end(), BYTE(0));
	std::fill(cstatMem_.begin(), cstatMem_.end(), BYTE(0));
	for (i = 0; i < 16; i++) cpu.mm[i] = 0;
	std::fill(screenMem_.begin(), screenMem_.end(), MIPS_WHITE);
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;

	for (auto& line : codelines) line.clear();
	for (auto& line : assembly) line.clear();
	for (auto& line : mnemonic) line.clear();
	for (auto& line : datalines) line.clear();

	parseError_.clear();
	if (path.empty())
	{
		parseError_ = "No se especificó ningún archivo.";
		return 1;
	}

	res = openit(path);
	if (res > 0)
	{
		statusText.clear();
		return res;
	}

	return res;
}

int Simulator::openit(const std::filesystem::path& path)
{
	int errors;
	int lineptr;
	int gotline;
	int i, j, k;
	char preline[MAX_LINE + 1];
	char line[MAX_LINE + 1];

	errors = 0;
	CODEORDATA = 0;
	codeptr = 0;
	dataptr = 0;
	code_symptr = 0;
	data_symptr = 0;

	std::ifstream asmfile(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo " + pathUtf8(path);
		return 1;
	}

	for (lineptr = 1;; lineptr++)
	{
		gotline = mygets(line, MAX_LINE, asmfile);
		if (gotline == 1) break;
		if (lineptr == 1 && gotline == 0 &&
		    static_cast<unsigned char>(line[0]) == 0xEF &&
		    static_cast<unsigned char>(line[1]) == 0xBB &&
		    static_cast<unsigned char>(line[2]) == 0xBF)
		{
			std::memmove(line, line + 3, strlen(line + 3) + 1);
		}
		if (gotline == -1)
		{
			errors++;
			setParseError(lineptr, "La línea es demasiado larga.");
			break;
		}
		errors += first_pass(line, lineptr);
		if (errors) break;
		dataptr = alignment(static_cast<int>(dataptr), STEP);
	}
	asmfile.close();

	CODEORDATA = 0;
	codeptr = 0;
	dataptr = 0;

	if (errors) return 2; // errors on pass 1

	errors = 0;
	asmfile.open(path, std::ios::binary);
	if (!asmfile.is_open())
	{
		parseError_ = "No se pudo abrir el archivo " + pathUtf8(path);
		return 1;
	}

	for (lineptr = 1;; lineptr++)
	{
		if (mygets(preline, MAX_LINE, asmfile) == 1) break;
		if (lineptr == 1 &&
		    static_cast<unsigned char>(preline[0]) == 0xEF &&
		    static_cast<unsigned char>(preline[1]) == 0xBB &&
		    static_cast<unsigned char>(preline[2]) == 0xBF)
		{
			std::memmove(preline, preline + 3, strlen(preline + 3) + 1);
		}
		preline[strlen(preline) - 1] = 0; // remove CR/LF

		for (i = j = 0;; i++)
		{ // replace Tabs with 2 spaces
			if (preline[i] == '\t')
				for (k = 0; k < 2; k++) line[j++] = ' ';
			else
				line[j++] = preline[i];

			if (preline[i] == 0)
			{ // pad it out with spaces...
				line[j - 1] = ' ';
				for (; j < MAX_LINE; j++) line[j] = ' ';
				line[MAX_LINE] = 0;
				break;
			}
		}

		errors += second_pass(line, lineptr);
		dataptr = alignment(static_cast<int>(dataptr), STEP);
	}
	asmfile.close();

	if (errors)
	{
		if (parseError_.empty())
			parseError_ = "Errores detectados en 2da Pasada.\nRevise la sintaxis de las instrucciones.";
		return 3; // errors on pass 2
	}
	return 0;
}


} // namespace qtmips64
