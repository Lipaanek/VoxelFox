#pragma once

#include <glm/glm.hpp>
#include "node3d.hpp"
#include "../core/lighting/light.hpp"

class Light3D : public Node3D {
private:
        Light m_light;

public:
        Light3D();

        void updateLight();

        void onTreeEnter(Scene *newScene) override;

        void onTreeExit(Scene *currentScene) override;

        void setLightType(LightType type);

        void setLightPosition(glm::vec3 position);

        void setLightDirection(glm::vec3 direction);

        void setColor(glm::vec3 color);

        void setEnergy(float energy);

        void setRange(float range);

        [[nodiscard]] glm::vec3 getLightPosition() const;

        [[nodiscard]] glm::vec3 getColor() const;

        [[nodiscard]] float getEnergy() const;

        [[nodiscard]] float getRange() const;

        [[nodiscard]] LightType getLightType() const;

        [[nodiscard]] glm::vec3 getLightDirection() const;

        [[nodiscard]] Light getLightObject() const;

        NODE_PROPERTIES(Light3D,
                        Node3D,

                        NODE_PROPERTY (Light3D, "position", "Position", &Light3D::getLightPosition,
                                &Light3D::setLightPosition, NodePropertyFlags::None),
                        NODE_PROPERTY(Light3D, "light_type", "Light Type", &Light3D::getLightType,
                                &Light3D::setLightType, NodePropertyFlags::None),
                        NODE_PROPERTY(Light3D, "direction", "Direction", &Light3D::getLightDirection,
                                &Light3D::setLightDirection, NodePropertyFlags::None),
                        NODE_PROPERTY(Light3D, "color", "Color", &Light3D::getColor, &Light3D::setColor,
                                NodePropertyFlags::None),
                        NODE_PROPERTY(Light3D, "energy", "Energy", &Light3D::getEnergy, &Light3D::setEnergy,
                                NodePropertyFlags::None),
                        NODE_PROPERTY(Light3D, "range", "Range", &Light3D::getRange, &Light3D::setRange,
                                NodePropertyFlags::None)
        )
};
