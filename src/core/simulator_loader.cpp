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

LoadResult Simulator::loadFile(const std::filesystem::path& path, std::string* error)
{
	LoadResult res = openfile(path);

	if (res != LoadResult::Success)
	{
		lastFile_.clear();
		errorText_ = assembler_.parseError();
		if (errorText_.empty())
		{
			switch (res)
			{
			case LoadResult::CannotOpen:
				errorText_ = "No se pudo abrir el archivo.";
				break;
			case LoadResult::FirstPassError:
				errorText_ = "Errores detectados en 1ra Pasada.";
				break;
			case LoadResult::SecondPassError:
				errorText_ = "Errores detectados en 2da Pasada.";
				break;
			case LoadResult::Success:
				break;
			}
		}
		if (error) *error = errorText_;
		statusText_ = "Error al cargar el archivo";
		return res;
	}

	lastFile_ = path;
	errorText_.clear();
	statusText_ = "Archivo cargado - " + pathUtf8(lastFile_);
	if (error) error->clear();
	return LoadResult::Success;
}

LoadResult Simulator::reload(std::string* error)
{
	if (lastFile_.empty())
	{
		if (error) error->clear();
		return LoadResult::Success;
	}
	return loadFile(lastFile_, error);
}

LoadResult Simulator::openfile(const std::filesystem::path& path)
{
	LoadResult res;

	resetState();

	memory_.resetData();
	memory_.resetDataStats();
	memory_.resetCode();
	memory_.resetCodeStats();
	terminal_.reset();

	assembler_.reset();
	if (path.empty())
	{
		assembler_.setLoadError("No se especificó ningún archivo.");
		return LoadResult::CannotOpen;
	}

	res = assembler_.assemble(path);
	if (res != LoadResult::Success)
		statusText_.clear();

	return res;
}


} // namespace qtmips64
