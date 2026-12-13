#include "light_3d.hpp"

#include "../core/scene/scene.hpp"

Light3D::Light3D() {
        this->setName("Light3D");
}

void Light3D::onTreeEnter(Scene *newScene) {
        newScene->getLighting().lights.addLight(this->m_light);
}

void Light3D::onTreeExit(Scene *currentScene) {
        currentScene->getLighting().lights.removeLight(this->m_light);
}

void Light3D::updateLight() {
        if (auto *scene = this->getScene()) {
                scene->getLighting().lights.updateLight(this->m_light);
        }
}

glm::vec3 Light3D::getColor() const {
        return this->m_light.color;
}

float Light3D::getEnergy() const {
        return this->m_light.energy;
}

glm::vec3 Light3D::getLightPosition() const {
        return this->m_transform.s_position;
}

float Light3D::getRange() const {
        return this->m_light.range;
}

LightType Light3D::getLightType() const {
        return this->m_light.type;
}

glm::vec3 Light3D::getLightDirection() const {
        return this->m_light.direction;
}

void Light3D::setColor(const glm::vec3 color) {
        this->m_light.color = color;

        updateLight();
}

void Light3D::setEnergy(const float energy) {
        this->m_light.energy = energy;

        updateLight();
}

void Light3D::setLightDirection(const glm::vec3 direction) {
        if (this->m_light.type == LightType::Point) return;

        this->m_light.direction = direction;

        updateLight();
}

void Light3D::setLightType(const LightType type) {
        this->m_light.type = type;

        updateLight();
}

void Light3D::setLightPosition(const glm::vec3 position) {
        this->m_transform.s_position = position;
        this->setPosition(position);

        updateLight();
}

void Light3D::setRange(const float range) {
        this->m_light.range = range;

        updateLight();
}

Light Light3D::getLightObject() const {
        return this->m_light;
}
