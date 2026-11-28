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

int Simulator::loadFile(const std::filesystem::path& path, std::string* error)
{
	int res = openfile(path);

	if (res != 0)
	{
		lastFile.clear();
		errorText_ = assembler_.parseError();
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

	memory_.resetData();
	memory_.resetDataStats();
	memory_.resetCode();
	memory_.resetCodeStats();
	for (i = 0; i < 16; i++) cpu.mm[i] = 0;
	memory_.resetScreen();
	cpu.Terminal.clear();
	cpu.nlines = 0;
	cpu.ncols = 0;
	cpu.drawit = FALSE;
	cpu.keyboard = 0;

	assembler_.reset();
	if (path.empty())
	{
		assembler_.setLoadError("No se especificó ningún archivo.");
		return 1;
	}

	res = assembler_.assemble(path);
	if (res > 0)
	{
		statusText.clear();
		return res;
	}

	return res;
}


} // namespace qtmips64
