#pragma once

#include <string>
#include <variant>
#include <unordered_map>

#include "voxelfox_file_handler.hpp"
#include "../util/file_system.hpp"

using VariableValue = FieldValue;
using ProjectSection = std::unordered_map<std::string, VariableValue>;

using ProjectFileEnvironment = std::unordered_map<std::string, ProjectSection>;

struct ProjectFile {
        Util::File file;
        ProjectFileEnvironment environment{};
};
