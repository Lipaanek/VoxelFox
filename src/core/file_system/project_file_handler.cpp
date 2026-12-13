#include "project_file_handler.hpp"

#include <utility>

#include "core/file_system/voxelfox_file_handler.hpp"

ProjectFileHandler::ProjectFileHandler(ProjectFile projectFile)
        : m_projectFile(std::move(projectFile)) {
}

ProjectFileEnvironment ProjectFileHandler::getEnv() const {
        return m_projectFile.environment;
}

void ProjectFileHandler::load() const {
        const Document document =
                        VoxelFoxFileHandler::readFile(m_projectFile.file);

        std::unordered_map<std::string, ProjectSection> environment;
        for (const auto &element: document) {
                const auto *sourceSection = std::get_if<Section>(&element);
                if (!sourceSection) {
                        continue;
                }

                ProjectSection &section = environment[sourceSection->name];
                for (const auto &sectionElement: sourceSection->elements) {
                        const auto *field = std::get_if<Field>(&sectionElement);
                        if (field) {
                                section.insert_or_assign(field->name, field->fieldValue);
                        }
                }
        }

        m_projectFile.environment = std::move(environment);
}

void ProjectFileHandler::setEnvironment(ProjectFileEnvironment env) {
        this->m_projectFile.environment = std::move(env);
}

void ProjectFileHandler::load(const std::filesystem::path &filePath) {
        ProjectFile pendingProject{
                .file = Util::File(filePath),
                .environment = {}
        };
        ProjectFileHandler pendingHandler{pendingProject};
        pendingHandler.load();
        pendingProject.environment = pendingHandler.getEnv();
        m_projectFile = std::move(pendingProject);
}

void ProjectFileHandler::addSection(const std::string &sectionName) {
        m_projectFile.environment.try_emplace(sectionName);
}

void ProjectFileHandler::removeSection(const std::string &sectionName) {
        m_projectFile.environment.erase(sectionName);
}

void ProjectFileHandler::addVariable(
        const std::string &sectionName,
        const std::string &variableName,
        const VariableValue &value
) {
        const auto section = m_projectFile.environment.find(sectionName);
        if (section == m_projectFile.environment.end()) return;

        section->second.insert_or_assign(variableName, value);
}

void ProjectFileHandler::removeVariable(
        const std::string &sectionName,
        const std::string &variableName
) {
        const auto section = m_projectFile.environment.find(sectionName);
        if (section == m_projectFile.environment.end()) return;

        section->second.erase(variableName);
}

void ProjectFileHandler::buildProjectFile() const {
        Document document;
        VoxelFoxFileHandler::addComment(document, "VoxelFox project");

        for (const auto &[sectionName, variables]: m_projectFile.environment) {
                Section &section = VoxelFoxFileHandler::addSection(document, sectionName);
                for (const auto &[variableName, value]: variables) {
                        VoxelFoxFileHandler::addField(section, Field{
                                                              .name = variableName,
                                                              .fieldValue = value
                                                      });
                }
                document.emplace_back(EmptyLine{});
        }

        VoxelFoxFileHandler::writeFile(m_projectFile.file, document);
}

void ProjectFileHandler::save() const {
        buildProjectFile();
}
