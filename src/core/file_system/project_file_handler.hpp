#pragma once

#include "project_file.hpp"
#include "core/util/path.hpp"

class ProjectFileHandler {
private:
        // In-memory project data; call save() to write changes to the project file.
        // Retrieving value from env is easy:
        //
        // auto& value = environment["application"]["project_name"];
        mutable ProjectFile m_projectFile;

        void buildProjectFile() const;

public:
        [[nodiscard]] ProjectFileEnvironment getEnv() const;

        explicit ProjectFileHandler(ProjectFile projectFile);

        void load() const;

        void load(const Path &filePath) const;

        void save() const;

        void setEnvironment(ProjectFileEnvironment env) const;

        void addVariable(const std::string &sectionName, const std::string &variableName, const VariableValue &value) const;

        void removeVariable(const std::string &sectionName, const std::string &variableName) const;

        void addSection(const std::string &sectionName) const;

        void removeSection(const std::string &sectionName) const;
};
