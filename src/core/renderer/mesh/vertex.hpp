#pragma once

#include <glm/glm.hpp>

struct Vertex {
        glm::vec3 s_position{};
        glm::vec3 s_normal{0.0f, 1.0f, 0.0f};
        glm::vec2 s_texCoord{0.0f};
        glm::vec3 s_color{1.0f};

        explicit Vertex(glm::vec3 position,
                        glm::vec3 normal = glm::vec3(0.0f, 1.0f, 0.0f),
                        glm::vec2 texCoord = glm::vec2(0.0f),
                        glm::vec3 color = glm::vec3(1.0f))
                : s_position(position), s_normal(normal), s_texCoord(texCoord), s_color(color) {
        };
};