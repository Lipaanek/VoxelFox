#pragma once

#include <glm/glm.hpp>
#include "../renderer/shader_program.hpp"

enum class LightType { Directional, Point };

struct Light {
        LightType type = LightType::Point;
        glm::vec3 direction{0.0f, -1.0f, 0.0f}; // Only for directional light
        glm::vec3 color{1.0f};
        float energy = 1.0f; // total light output
        float range = 10.0f; // distance at which point light fades to zero
        glm::vec3 position{0.0f};
};

class SceneLights {
private:
        static constexpr int m_kMaxLights = 8;
        std::array<Light, m_kMaxLights> m_sceneLights;
        size_t m_lightCount = 0;

public:
        SceneLights() = default;

        ~SceneLights() = default;

        size_t addLight(const Light &light);

        void removeLight(const Light &light);

        void updateLight(Light &light);

        void clear();

        void uploadLights(ShaderProgram &program) const;

        Light &getLight(size_t index);
};