#pragma once

#include "util/event_bus.hpp"

struct FilesDroppedEvent : Util::Event {
        double s_x;
        double s_y;
        std::vector<std::filesystem::__cxx11::path> s_files;

        FilesDroppedEvent(const double x, const double y, std::vector<std::filesystem::__cxx11::path> files)
                : s_x(x), s_y(y), s_files(std::move(files)) {}
};

inline Util::EventBus i_engineEventBus {};