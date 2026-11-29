// QtMips64 - port portable a Qt6 de WinMIPS64.
#include "simulator.h"

#include <string>

namespace qtmips64 {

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
	resetState();
	machine_.memory().resetData();
	machine_.memory().resetDataStats();
	machine_.memory().resetCode();
	machine_.memory().resetCodeStats();
	machine_.terminal().reset();

	const LoadResult result = loader_.assemble(path);
	if (result != LoadResult::Success)
	{
		if (error) *error = loader_.errorText();
		statusText_ = "Error al cargar el archivo";
		return result;
	}

	statusText_ = "Archivo cargado - " + pathUtf8(loader_.lastFile());
	clearTimeTravel();
	if (error) error->clear();
	return LoadResult::Success;
}

LoadResult Simulator::reload(std::string* error)
{
	if (loader_.lastFile().empty())
	{
		if (error) error->clear();
		return LoadResult::Success;
	}
	return loadFile(loader_.lastFile(), error);
}


LoadResult Simulator::loadText(const std::string& text, const std::filesystem::path& logicalPath, std::string* error)
{
	resetState();
	machine_.memory().resetData();
	machine_.memory().resetDataStats();
	machine_.memory().resetCode();
	machine_.memory().resetCodeStats();
	machine_.terminal().reset();

	const LoadResult result = loader_.assembleText(text, logicalPath);
	if (result != LoadResult::Success)
	{
		if (error) *error = loader_.errorText();
		statusText_ = "Error al cargar el texto";
		return result;
	}

	statusText_ = logicalPath.empty()
		? "Texto cargado"
		: "Archivo cargado - " + pathUtf8(loader_.lastFile());
	clearTimeTravel();
	if (error) error->clear();
	return LoadResult::Success;
}

} // namespace qtmips64
