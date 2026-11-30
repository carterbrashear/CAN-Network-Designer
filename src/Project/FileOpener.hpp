#ifndef FILEOPENER_HPP
#define FILEOPENER_HPP
#include <optional>
#include <fstream>
#include <string>
#include <filesystem>
#include "tinyfiledialogs.h"
#include "../Error/Error.hpp"
using namespace std;
namespace fs = std::filesystem;
std::optional<fs::path> getDBFilePath();
optional<fs::path> getDBCFilePath();
optional<fs::path> getDBExportPath();
optional<fs::path> getDBCExportPath();
bool selectedDBPathVaild(std::optional<fs::path> path, Error& e);
bool selectedDBCPathValid(optional<fs::path> path, Error& e);
#endif