#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/util/path.hpp"
#include "widget.hpp"

class DropFileWidget final : public Widget {
public:
        static constexpr std::string_view PayloadType = "VOXELFOX_FILE_PATH";

        explicit DropFileWidget(std::vector<std::string> allowedExtensions = {});

        void render() override;

        [[nodiscard]] const std::optional<Path>& droppedPath() const noexcept;
        void clearDroppedPath() noexcept;

private:
        [[nodiscard]] bool acceptsExtension(const Path& path) const;

        std::vector<std::string> m_allowedExtensions;
        std::optional<Path> m_droppedPath;
};
