// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "program_loader.h"

#include <sstream>

namespace qtmips64 {

ProgramLoader::ProgramLoader(Memory& memory, const unsigned codeSize,
                             const unsigned dataSize)
	: assembler_(memory, codeSize, dataSize)
{
}

void ProgramLoader::resize(const unsigned codeSize, const unsigned dataSize)
{
	assembler_.resize(codeSize, dataSize);
}

void ProgramLoader::resetAssembler()
{
	assembler_.reset();
}

void ProgramLoader::clearDatalines()
{
	assembler_.clearDatalines();
}

LoadResult ProgramLoader::assemble(const std::filesystem::path& path)
{
	assembler_.reset();
	if (path.empty())
	{
		assembler_.setLoadError("No se especificó ningún archivo.");
		lastFile_.clear();
		errorText_ = assembler_.parseError();
		return LoadResult::CannotOpen;
	}

	const LoadResult result = assembler_.assemble(path);
	if (result != LoadResult::Success)
	{
		lastFile_.clear();
		errorText_ = assembler_.parseError();
		if (errorText_.empty())
		{
			switch (result)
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
		return result;
	}

	lastFile_ = path;
	errorText_.clear();
	return LoadResult::Success;
}


LoadResult ProgramLoader::assembleText(const std::string& text, const std::filesystem::path& logicalPath)
{
	assembler_.reset();
	std::istringstream input(text, std::ios::binary);
	const LoadResult result = assembler_.assemble(input);
	if (result != LoadResult::Success)
	{
		lastFile_.clear();
		errorText_ = assembler_.parseError();
		if (errorText_.empty())
		{
			switch (result)
			{
			case LoadResult::CannotOpen:
				errorText_ = "No se pudo leer el texto.";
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
		return result;
	}

	lastFile_ = logicalPath;
	errorText_.clear();
	return LoadResult::Success;
}

} // namespace qtmips64
