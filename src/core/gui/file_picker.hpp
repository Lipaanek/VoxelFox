#pragma once

#include <optional>
#include <string>
#include <utility>
#include <vector>

class FilePicker {
private:
        std::vector<const char*> m_filters {};
        std::string m_title;
        std::optional<std::string> m_filterDescription {};
        int m_allowMultiFile = 0;

public:
        explicit FilePicker(std::string title) : m_title(std::move(title)) {}

        FilePicker setFilterDescription(std::string description);
        FilePicker setFilters(std::vector<const char*> filters);
        FilePicker addFilter(const char* filter);
        FilePicker allowMultiFile();

        [[nodiscard]] const char* open() const;
};
