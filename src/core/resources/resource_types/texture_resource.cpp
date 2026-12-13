#include "texture_resource.hpp"

#include "../../util/util.hpp"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <format>

TextureResource::~TextureResource() {
        if (m_texture != 0)
                glDeleteTextures(1, &m_texture);
}

bool TextureResource::loadFromFile(const ResourceLoadInfo &loadInfo) {
        const auto *data = dynamic_cast<const TextureResourceLoadInfo *>(&loadInfo);
        if (!data) {
                Util::Log::error("TextureResource received incompatible load info");
                return false;
        }

        if (data->s_resourcePath.empty()) {
                Util::Log::error("TextureResource requires a resource path");
                return false;
        }

        int width = 0;
        int height = 0;
        stbi_uc *imageData = stbi_load(data->s_resourcePath.c_str(), &width, &height, nullptr, STBI_rgb_alpha);
        if (!imageData) {
                const char *reason = stbi_failure_reason();
                Util::Log::error(std::format(
                        "Failed to load texture '{}': {}",
                        data->s_resourcePath,
                        reason ? reason : "unknown image error"
                ));
                return false;
        }

        GLuint texture = 0;
        glGenTextures(1, &texture);
        if (texture == 0) {
                stbi_image_free(imageData);
                Util::Log::error(std::format("Failed to create texture '{}'", data->s_resourcePath));
                return false;
        }

        glBindTexture(GL_TEXTURE_2D, texture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glTexImage2D(
                GL_TEXTURE_2D,
                0,
                GL_RGBA,
                width,
                height,
                0,
                GL_RGBA,
                GL_UNSIGNED_BYTE,
                imageData
        );
        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(imageData);

        if (m_texture != 0)
                glDeleteTextures(1, &m_texture);

        m_texture = texture;
        m_width = width;
        m_height = height;
        m_path = data->s_resourcePath;
        return true;
}
