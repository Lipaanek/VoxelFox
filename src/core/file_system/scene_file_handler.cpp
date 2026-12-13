#include "scene_file_handler.hpp"

#include <format>
#include <stdexcept>
#include <utility>

SceneFileHandler::SceneFileHandler(Util::File file)
        : m_file(std::move(file)) {
}

SceneFile SceneFileHandler::read() const {
        using namespace VoxelFoxFileHandler;

        const Document document = readFile(m_file);
        SceneFile scene;

        for (const auto &element: document) {
                const auto *sourceSection = std::get_if<Section>(&element);
                if (!sourceSection) {
                        continue;
                }

                SceneSection section{
                        .s_name = sourceSection->name,
                        .s_properties = {}
                };
                for (const auto &sectionElement: sourceSection->elements) {
                        const auto *field = std::get_if<Field>(&sectionElement);
                        if (!field) {
                                continue;
                        }

                        if (!section.s_properties.emplace(field->name, field->fieldValue).second) {
                                throw std::runtime_error(std::format("Duplicate property: {}", field->name));
                        }
                }
                scene.push_back(std::move(section));
        }

        return scene;
}

void SceneFileHandler::write(const SceneFile &scene) const {
        using namespace VoxelFoxFileHandler;

        Document document;
        for (const auto &[sectionName, properties]: scene) {
                Section &section = addSection(document, sectionName);
                for (const auto &[fieldName, value]: properties) {
                        addField(section, Field{
                                         .name = fieldName,
                                         .fieldValue = value
                                 });
                }
        }

        writeFile(m_file, document);
}
