#pragma once

#include <string>
#include <variant>
#include <unordered_map>

#include "voxelfox_file_handler.hpp"
#include "../util/file_system.hpp"

using VariableValue = FieldValue;
using ProjectSection = std::unordered_map<std::string, VariableValue>;

struct ProjectFile {
    Util::File file;
    std::unordered_map<std::string, ProjectSection> environment;
};
