#include "voxelfox_file_handler.hpp"

#include <charconv>
#include <cctype>
#include <cmath>
#include <fstream>
#include <format>
#include <stdexcept>
#include <string_view>
#include <type_traits>
#include <utility>

#include "core/util/util.hpp"

namespace {
        std::string_view trim(std::string_view value) {
                while (!value.empty() && std::isspace(static_cast<unsigned char>(value.front()))) {
                        value.remove_prefix(1);
                }
                while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back()))) {
                        value.remove_suffix(1);
                }
                return value;
        }

        std::string_view withoutComment(std::string_view line) {
                bool quoted = false;
                bool escaped = false;
                for (std::size_t i = 0; i < line.size(); ++i) {
                        const char character = line[i];
                        if (quoted) {
                                if (escaped) {
                                        escaped = false;
                                } else if (character == '\\') {
                                        escaped = true;
                                } else if (character == '"') {
                                        quoted = false;
                                }
                        } else if (character == '"') {
                                quoted = true;
                        } else if (character == '#' || character == ';') {
                                return line.substr(0, i);
                        }
                }
                return line;
        }

        int arrayDepth(const std::string_view value) {
                int depth = 0;
                bool quoted = false;
                bool escaped = false;
                for (const char character: value) {
                        if (quoted) {
                                if (escaped) {
                                        escaped = false;
                                } else if (character == '\\') {
                                        escaped = true;
                                } else if (character == '"') {
                                        quoted = false;
                                }
                        } else if (character == '"') {
                                quoted = true;
                        } else if (character == '[') {
                                ++depth;
                        } else if (character == ']') {
                                --depth;
                        }
                }
                return depth;
        }

        [[noreturn]] void parseError(const std::size_t lineNumber, const std::string &message) {
                const std::string errorMessage = std::format("{} on line {}", message, lineNumber);
                Util::Log::error(errorMessage);
                throw std::runtime_error(errorMessage);
        }

        std::string parseString(const std::string_view value, const std::size_t lineNumber) {
                if (value.size() < 2 || value.back() != '"') {
                        parseError(lineNumber, "Unterminated string");
                }

                std::string result;
                result.reserve(value.size() - 2);

                for (std::size_t i = 1; i < value.size() - 1; ++i) {
                        const char character = value[i];
                        if (character != '\\') {
                                if (character == '"') {
                                        parseError(lineNumber, "Unescaped quote in string");
                                }
                                result += character;
                                continue;
                        }

                        if (++i >= value.size() - 1) {
                                parseError(lineNumber, "Invalid escape");
                        }

                        switch (value[i]) {
                                case '\\': result += '\\';
                                        break;
                                case '"': result += '"';
                                        break;
                                case 'n': result += '\n';
                                        break;
                                case 'r': result += '\r';
                                        break;
                                case 't': result += '\t';
                                        break;
                                default: parseError(lineNumber, "Unknown escape");
                        }
                }

                return result;
        }

        FieldValue parseValue(std::string_view value, std::size_t lineNumber);

        FieldValue::Array parseArray(std::string_view value, const std::size_t lineNumber) {
                value = trim(value);
                if (value.size() < 2 || value.front() != '[' || value.back() != ']') {
                        parseError(lineNumber, "Invalid array");
                }

                const std::string_view elements = trim(value.substr(1, value.size() - 2));
                FieldValue::Array result;
                if (elements.empty()) {
                        return result;
                }

                bool quoted = false;
                bool escaped = false;
                int nestedDepth = 0;
                int parenthesisDepth = 0;
                std::size_t elementStart = 0;

                for (std::size_t i = 0; i <= elements.size(); ++i) {
                        if (i == elements.size()
                            || (elements[i] == ',' && !quoted
                                && nestedDepth == 0 && parenthesisDepth == 0)) {
                                const std::string_view element = trim(elements.substr(elementStart, i - elementStart));
                                if (element.empty()) {
                                        parseError(lineNumber, "Empty array element");
                                }
                                result.push_back(parseValue(element, lineNumber));
                                elementStart = i + 1;
                                continue;
                        }

                        const char character = elements[i];
                        if (quoted) {
                                if (escaped) {
                                        escaped = false;
                                } else if (character == '\\') {
                                        escaped = true;
                                } else if (character == '"') {
                                        quoted = false;
                                }
                        } else if (character == '"') {
                                quoted = true;
                        } else if (character == '[') {
                                ++nestedDepth;
                        } else if (character == ']') {
                                --nestedDepth;
                        } else if (character == '(') {
                                ++parenthesisDepth;
                        } else if (character == ')') {
                                --parenthesisDepth;
                        }
                }

                return result;
        }

        Vec3 parseVec3(const std::string_view value, const std::size_t lineNumber) {
                const auto throwInvalidValue = [lineNumber] {
                        parseError(lineNumber, "Invalid Vec3 value");
                };

                if (value.size() < 7 || !value.starts_with("vec3(") || value.back() != ')') {
                        throwInvalidValue();
                }

                const std::string_view componentsText = trim(value.substr(5, value.size() - 6));
                double components[3]{};
                std::size_t componentStart = 0;

                for (std::size_t i = 0; i < 3; ++i) {
                        const std::size_t comma = componentsText.find(',', componentStart);
                        if ((i < 2 && comma == std::string_view::npos)
                            || (i == 2 && comma != std::string_view::npos)) {
                                throwInvalidValue();
                        }

                        const std::size_t componentEnd = comma == std::string_view::npos
                                                                 ? componentsText.size()
                                                                 : comma;
                        const std::string_view component = trim(
                                componentsText.substr(componentStart, componentEnd - componentStart)
                        );
                        if (component.empty()) {
                                throwInvalidValue();
                        }

                        const auto result = std::from_chars(
                                component.data(),
                                component.data() + component.size(),
                                components[i],
                                std::chars_format::general
                        );
                        if (result.ec != std::errc{}
                            || result.ptr != component.data() + component.size()) {
                                throwInvalidValue();
                        }

                        componentStart = componentEnd + 1;
                }

                return Vec3{.x = components[0], .y = components[1], .z = components[2]};
        }

        FieldValue parseValue(std::string_view value, const std::size_t lineNumber) {
                value = trim(value);
                if (value.empty()) {
                        parseError(lineNumber, "Missing field value");
                }

                if (value.front() == '"') {
                        return FieldValue{.value = parseString(value, lineNumber)};
                }
                if (value.front() == '[') {
                        return FieldValue{.value = parseArray(value, lineNumber)};
                }
                if (value.starts_with("vec3(")) {
                        return FieldValue{.value = parseVec3(value, lineNumber)};
                }

                if (value == "true") return FieldValue{.value = true};
                if (value == "false") return FieldValue{.value = false};

                int integerValue = 0;
                const auto [ptr, ec] = std::from_chars(
                        value.data(), value.data() + value.size(), integerValue
                );

                if (ec == std::errc{} && ptr == value.data() + value.size()) {
                        return FieldValue{.value = integerValue};
                }

                double doubleValue = 0.0;
                const auto doubleResult = std::from_chars(
                        value.data(), value.data() + value.size(), doubleValue, std::chars_format::general
                );

                if (doubleResult.ec == std::errc{} && doubleResult.ptr == value.data() + value.size()) {
                        return FieldValue{.value = doubleValue};
                }

                parseError(lineNumber, "Invalid field value");
        }

        std::string doubleToString(const double value) {
                char buffer[64];
                const auto result = std::to_chars(
                        buffer, buffer + sizeof(buffer), value, std::chars_format::general
                );
                if (result.ec != std::errc{}) {
                        throw std::runtime_error("Cannot format floating-point field value");
                }
                std::string formatted(buffer, result.ptr);
                if (std::isfinite(value)
                    && formatted.find_first_of(".eE") == std::string::npos) {
                        formatted += ".0";
                }
                return formatted;
        }

        std::string escapeString(const std::string &value) {
                std::string result = "\"";
                for (const char character: value) {
                        switch (character) {
                                case '\\': result += "\\\\";
                                        break;
                                case '"': result += "\\\"";
                                        break;
                                case '\n': result += "\\n";
                                        break;
                                case '\r': result += "\\r";
                                        break;
                                case '\t': result += "\\t";
                                        break;
                                default: result += character;
                                        break;
                        }
                }
                result += '"';
                return result;
        }

        std::string valueToString(const FieldValue &value) {
                return std::visit([](const auto &item) -> std::string {
                        using T = std::decay_t<decltype(item)>;

                        if constexpr (std::is_same_v<T, std::string>) {
                                return escapeString(item);
                        } else if constexpr (std::is_same_v<T, bool>) {
                                return item ? "true" : "false";
                        } else if constexpr (std::is_same_v<T, int>) {
                                return std::to_string(item);
                        } else if constexpr (std::is_same_v<T, double>) {
                                return doubleToString(item);
                        } else if constexpr (std::is_same_v<T, Vec3>) {
                                return std::format(
                                        "vec3({}, {}, {})",
                                        doubleToString(item.x),
                                        doubleToString(item.y),
                                        doubleToString(item.z)
                                );
                        } else if constexpr (std::is_same_v<T, FieldValue::Array>) {
                                std::string result = "[";
                                for (std::size_t i = 0; i < item.size(); ++i) {
                                        if (i > 0) result += ", ";
                                        result += valueToString(item[i]);
                                }
                                result += ']';
                                return result;
                        }
                }, value.value);
        }

        void appendSectionElement(std::string &output, const auto &element) {
                std::visit([&output](const auto &item) {
                        using T = std::decay_t<decltype(item)>;

                        if constexpr (std::is_same_v<T, Comment>) {
                                output += "# " + item.text + '\n';
                        } else if constexpr (std::is_same_v<T, EmptyLine>) {
                                output += '\n';
                        } else {
                                output += item.name + " = " + valueToString(item.fieldValue) + '\n';
                        }
                }, element);
        }
}

namespace VoxelFoxFileHandler {
        Document readFile(const Util::File &file) {
                std::ifstream input(file.path());

                if (!input.is_open()) {
                        throw std::runtime_error(std::format("Cannot open file: {}", file.path().string()));
                }

                Document document;
                Section *currentSection = nullptr;
                std::string line;
                std::size_t lineNumber = 0;

                while (std::getline(input, line)) {
                        ++lineNumber;
                        const std::string_view rawContent = trim(line);

                        if (rawContent.empty()) {
                                document.emplace_back(EmptyLine{});
                                continue;
                        }

                        if (rawContent.front() == '#' || rawContent.front() == ';') {
                                std::string_view text = rawContent.substr(1);
                                if (!text.empty() && std::isspace(static_cast<unsigned char>(text.front()))) {
                                        text.remove_prefix(1);
                                }
                                Comment comment{.text = std::string(text)};
                                if (currentSection) {
                                        currentSection->elements.emplace_back(std::move(comment));
                                } else {
                                        document.emplace_back(std::move(comment));
                                }
                                continue;
                        }

                        const std::string_view content = trim(withoutComment(rawContent));
                        if (content.empty()) {
                                continue;
                        }

                        if (content.front() == '[') {
                                const std::size_t closingBracket = content.find(']');
                                if (closingBracket == std::string_view::npos
                                    || !trim(content.substr(closingBracket + 1)).empty()) {
                                        parseError(lineNumber, "Invalid section header");
                                }

                                const std::string_view name = trim(content.substr(1, closingBracket - 1));
                                if (name.empty()) {
                                        parseError(lineNumber, "Empty section name");
                                }

                                document.emplace_back(Section{.name = std::string(name), .elements = {}});
                                currentSection = &std::get<Section>(document.back());
                                continue;
                        }

                        if (!currentSection) {
                                parseError(lineNumber, "Field outside a section");
                        }

                        const std::size_t separator = content.find('=');
                        if (separator == std::string_view::npos) {
                                parseError(lineNumber, "Missing '='");
                        }

                        const std::string name(trim(content.substr(0, separator)));
                        if (name.empty()) {
                                parseError(lineNumber, "Empty field name");
                        }

                        std::string valueText(trim(content.substr(separator + 1)));
                        if (!valueText.empty() && valueText.front() == '[') {
                                while (arrayDepth(valueText) > 0 && std::getline(input, line)) {
                                        ++lineNumber;
                                        valueText += '\n';
                                        valueText += trim(withoutComment(line));
                                }
                        }

                        Field field{
                                .name = name,
                                .fieldValue = parseValue(valueText, lineNumber)
                        };
                        currentSection->elements.emplace_back(std::move(field));
                }

                if (input.bad()) {
                        throw std::runtime_error(std::format("Failed reading file: {}", file.path().string()));
                }

                return document;
        }

        void writeFile(Util::File file, const Document &document) {
                std::string contents;

                for (const auto &element: document) {
                        std::visit([&contents](const auto &item) {
                                using T = std::decay_t<decltype(item)>;

                                if constexpr (std::is_same_v<T, Comment>) {
                                        contents += "# " + item.text + '\n';
                                } else if constexpr (std::is_same_v<T, EmptyLine>) {
                                        contents += '\n';
                                } else {
                                        contents += '[' + item.name + "]\n";
                                        for (const auto &sectionElement: item.elements) {
                                                appendSectionElement(contents, sectionElement);
                                        }
                                }
                        }, element);
                }

                file.writeText(contents);
        }

        Section *getSection(Document &document, const std::string &name) {
                for (auto &element: document) {
                        if (auto *section = std::get_if<Section>(&element);
                                section && section->name == name) {
                                return section;
                        }
                }
                return nullptr;
        }

        Section &addSection(Document &document, const std::string &name) {
                document.emplace_back(Section{.name = name, .elements = {}});
                return std::get<Section>(document.back());
        }

        bool removeSection(Document &document, const std::string &name) {
                for (auto it = document.begin(); it != document.end(); ++it) {
                        if (const auto *section = std::get_if<Section>(&*it);
                                section && section->name == name) {
                                document.erase(it);
                                return true;
                        }
                }
                return false;
        }

        Field *getField(Section &section, const std::string &name) {
                for (auto &element: section.elements) {
                        if (auto *field = std::get_if<Field>(&element);
                                field && field->name == name) {
                                return field;
                        }
                }
                return nullptr;
        }

        void addField(Section &section, Field field) {
                section.elements.emplace_back(std::move(field));
        }

        bool removeField(Section &section, const std::string &name) {
                for (auto it = section.elements.begin(); it != section.elements.end(); ++it) {
                        if (const auto *field = std::get_if<Field>(&*it);
                                field && field->name == name) {
                                section.elements.erase(it);
                                return true;
                        }
                }
                return false;
        }

        void addComment(Document &document, std::string comment) {
                document.emplace_back(Comment{.text = std::move(comment)});
        }

        void addComment(Section &section, std::string comment) {
                section.elements.emplace_back(Comment{.text = std::move(comment)});
        }
}
