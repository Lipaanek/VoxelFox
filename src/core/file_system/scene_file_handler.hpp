#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "voxelfox_file_handler.hpp"

using SceneFileValue = FieldValue;

struct SceneSection {
        std::string s_name;
        std::unordered_map<std::string, SceneFileValue> s_properties;
};

using SceneFile = std::vector<SceneSection>;

class SceneFileHandler {
private:
        Util::File m_file;

public:
        explicit SceneFileHandler(Util::File file);

        [[nodiscard]] SceneFile read() const;

        void write(const SceneFile &scene) const;
};
