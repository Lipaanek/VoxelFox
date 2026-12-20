#include "properties_panel.hpp"

#include <algorithm>
#include <any>
#include <cctype>
#include <cstdint>
#include <string>
#include <typeindex>
#include <vector>

#include <glm/glm.hpp>

#define GLM_ENABLE_EXPERIMENTAL

#include <glm/gtc/type_ptr.hpp>
#include <glm/gtx/quaternion.hpp>

#include "core/lighting/light.hpp"
#include "core/resources/resource_types/texture_resource.hpp"
#include "core/scene/scene.hpp"
#include "core/util/util.hpp"
#include "editor/editor_context.hpp"
#include "editor/resources/editor_icons.hpp"
#include "editor/services/resource_picker_service.hpp"
#include "editor/widgets/drop_file_widget.hpp"
#include "nodes/node.hpp"
#include "nodes/node_properties.hpp"

namespace {
        struct ResourcePickerRenderContext {
                ResourcePickerService &service;
                Scene &scene;
        };

        std::string toLower(std::string value) {
                std::ranges::transform(value
                                       ,
                                       value.begin(),
                                       [](const unsigned char character) {
                                               return static_cast<char>(std::tolower(character));
                                       }
                );
                return value;
        }

        int resizeTextBuffer(ImGuiInputTextCallbackData *data) {
                if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
                        auto *buffer = static_cast<std::vector<char> *>(data->UserData);
                        buffer->resize(static_cast<std::size_t>(data->BufSize));
                        data->Buf = buffer->data();
                }

                return 0;
        }

        bool drawStringInput(const char *label, std::string &value) {
                std::vector<char> buffer(value.begin(), value.end());
                buffer.push_back('\0');

                const bool changed = ImGui::InputText(
                        label,
                        buffer.data(),
                        buffer.size(),
                        ImGuiInputTextFlags_CallbackResize,
                        resizeTextBuffer,
                        &buffer
                );

                if (changed)
                        value.assign(buffer.data());

                return changed;
        }

        bool drawResourcePicker(
                const NodePropertyDescriptor &property,
                std::any &value,
                const ResourcePickerRenderContext &context
        ) {
                auto *resourceID = std::any_cast<ResourceID>(&value);
                if (!resourceID)
                        return false;

                std::string displayName = "None";
                if (*resourceID != 0) {
                        const auto name = context.service.getName(*resourceID);
                        displayName = name ? *name : "Resource #" + std::to_string(*resourceID);
                }

                ImGui::Text(displayName.c_str());

                if (ImGui::ImageButton("###clearResourceButton", EditorIcons::getIconByName("cancel"), ImVec2(16, 16))) {
                        const auto resolved = context.service.resolve(
                                property.resourceType,
                                ""
                        );
                        if (resolved) {
                                *resourceID = *resolved;
                        }
                }

                if (const auto extensions = context.service.supportedExtensions(property.resourceType)) {
                        DropFileWidget dropFileWidget(*extensions);
                        dropFileWidget.render();

                        if (const auto &droppedPath = dropFileWidget.droppedPath(); droppedPath) {
                                const auto resolved = context.service.resolve(
                                        property.resourceType,
                                        *droppedPath
                                );
                                if (resolved) {
                                        *resourceID = *resolved;
                                        return true;
                                }
                        }
                }

                return false;
        }

        bool drawPropertyValue(
                const NodePropertyDescriptor &property,
                std::any &value,
                const ResourcePickerRenderContext &context
        ) {
                if (hasNodePropertyFlag(property.flags, NodePropertyFlags::ResourcePicker))
                        return drawResourcePicker(
                                property,
                                value,
                                context
                        );

                if (property.valueType == std::type_index(typeid(std::string)))
                        return drawStringInput("##value", *std::any_cast<std::string>(&value));

                if (property.valueType == std::type_index(typeid(bool)))
                        return ImGui::Checkbox("##value", std::any_cast<bool>(&value));

                if (property.valueType == std::type_index(typeid(int)))
                        return ImGui::InputInt("##value", std::any_cast<int>(&value));

                if (property.valueType == std::type_index(typeid(std::int64_t)))
                        return ImGui::InputScalar("##value", ImGuiDataType_S64, std::any_cast<std::int64_t>(&value));

                if (property.valueType == std::type_index(typeid(unsigned int)))
                        return ImGui::InputScalar("##value", ImGuiDataType_U32, std::any_cast<unsigned int>(&value));

                if (property.valueType == std::type_index(typeid(float)))
                        return ImGui::DragFloat("##value", std::any_cast<float>(&value), 0.1f);

                if (property.valueType == std::type_index(typeid(double)))
                        return ImGui::InputDouble("##value", std::any_cast<double>(&value));

                if (property.valueType == std::type_index(typeid(glm::vec3))) {
                        auto *vector = std::any_cast<glm::vec3>(&value);
                        if (property.key == "color")
                                return ImGui::ColorEdit3("##value", glm::value_ptr(*vector));

                        return ImGui::DragFloat3("##value", glm::value_ptr(*vector), 0.1f);
                }

                if (property.valueType == std::type_index(typeid(glm::quat))) {
                        auto *rotation = std::any_cast<glm::quat>(&value);
                        glm::vec3 eulerDegrees = glm::degrees(glm::eulerAngles(*rotation));
                        if (!ImGui::DragFloat3("##value", glm::value_ptr(eulerDegrees), 1.0f))
                                return false;

                        *rotation = glm::quat(glm::radians(eulerDegrees));
                        return true;
                }

                if (property.valueType == std::type_index(typeid(LightType))) {
                        auto *lightType = std::any_cast<LightType>(&value);
                        int selected = *lightType == LightType::Directional ? 0 : 1;
                        constexpr const char *labels[]{"Directional", "Point"};
                        if (!ImGui::Combo("##value", &selected, labels, 2))
                                return false;

                        *lightType = selected == 0 ? LightType::Directional : LightType::Point;
                        return true;
                }

                ImGui::TextDisabled("Unsupported property type");
                return false;
        }

        void drawProperty(Node &node, const NodePropertyDescriptor &property, ResourcePickerRenderContext &context) {
                ImGui::TableNextRow();
                ImGui::TableSetColumnIndex(0);
                ImGui::TextUnformatted(property.label.c_str());
                ImGui::TableSetColumnIndex(1);

                ImGui::PushID(property.key.c_str());
                ImGui::SetNextItemWidth(-FLT_MIN);

                std::any value = property.getValue(node);
                const bool editable = property.setValue && !hasNodePropertyFlag(property.flags, NodePropertyFlags::ReadOnly);

                ImGui::BeginDisabled(!editable);

                const bool changed = drawPropertyValue(
                        property,
                        value,
                        context
                );
                ImGui::EndDisabled();

                if (changed && editable && !property.setValue(node, value))
                        Util::Log::error("Could not set node property '" + property.key + "'");

                ImGui::PopID();
        }
}

PropertiesPanel::PropertiesPanel(EditorContext &editorContext)
        : Panel("Properties"), m_editorContext(editorContext), m_resourcePickerService(editorContext) {}

void PropertiesPanel::renderPanel() {
        Scene *scene = m_editorContext.s_sceneManager.getCurrentScene();
        if (!scene) {
                ImGui::TextDisabled("No scene loaded");
                return;
        }

        Node *selectedNode = m_editorContext.s_selectionManager.selectedNode(*scene);
        if (!selectedNode) {
                ImGui::TextDisabled("No node selected");
                return;
        }

        if (ImGui::BeginTable("##NodeProperties", 2, ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_BordersInnerV)) {
                ImGui::TableSetupColumn("Property", ImGuiTableColumnFlags_WidthFixed, 100.0f);
                ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_WidthStretch);

                ResourcePickerRenderContext resourcePickerContext {
                        .service = m_resourcePickerService,
                        .scene = *scene
                };
                for (const NodePropertyDescriptor &property: selectedNode->getProperties())
                        drawProperty(
                                *selectedNode,
                                property,
                                resourcePickerContext
                        );

                ImGui::EndTable();
        }
}
