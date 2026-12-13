#pragma once

#include "../resource.hpp"
#include <glad/glad.h>

#include <string>

struct TextureResourceLoadInfo : ResourceLoadInfo {
        std::string s_resourcePath;
};

class TextureResource final : public Resource {
private:
        GLuint m_texture = 0;
        int m_width = 0;
        int m_height = 0;

public:
        TextureResource() = default;

        ~TextureResource() override;

        TextureResource(const TextureResource &) = delete;

        TextureResource &operator=(const TextureResource &) = delete;

        bool loadFromFile(const ResourceLoadInfo &loadInfo) override;

        [[nodiscard]] GLuint getTextureID() const { return m_texture; }
        [[nodiscard]] int getWidth() const { return m_width; }
        [[nodiscard]] int getHeight() const { return m_height; }
};
