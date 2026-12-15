#pragma once

#include <string>
#include <unordered_map>

#include "voxelfox_file_handler.hpp"
#include "core/scripting/lua_engine.hpp"

using VariableValue = FieldValue;
using ProjectSection = std::unordered_map<std::string, VariableValue>;

using ProjectFileEnvironment = std::unordered_map<std::string, ProjectSection>;

struct ProjectFile {
        Util::File file;
        ProjectFileEnvironment environment{};
};
