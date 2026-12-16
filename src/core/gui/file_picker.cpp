#include "file_picker.hpp"
#include "tinyfiledialogs.h"

FilePicker FilePicker::addFilter(const char *filter) {
        m_filters.push_back(filter);

        return *this;
}

FilePicker FilePicker::setFilterDescription(std::string description) {
        m_filterDescription = std::move(description);

        return *this;
}

FilePicker FilePicker::setFilters(std::vector<const char *> filters) {
        m_filters = std::move(filters);

        return *this;
}

FilePicker FilePicker::allowMultiFile() {
        m_allowMultiFile = 1;

        return *this;
}

const char* FilePicker::open() const {
        return tinyfd_openFileDialog(
                m_title.c_str(),
                "",
                static_cast<int>(m_filters.size()),
                m_filters.data(),
                m_filterDescription.value_or("").c_str(),
                m_allowMultiFile
        );
}
