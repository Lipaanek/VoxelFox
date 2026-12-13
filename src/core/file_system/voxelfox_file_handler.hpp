#pragma once

#include <vector>
#include <string>
#include <variant>

#include "../util/file_system.hpp"

// { Example file }
//
// # General settings
//
// [Graphics]
// # Rendering resolution
// width = 1920
// height = 1080
//
// # Enable vertical sync
// vsync = true
//
// [Audio]
// volume = 0.8

struct Comment {
        std::string text;
};

struct EmptyLine {
};

struct Vec3 {
        double x;
        double y;
        double z;
};

struct FieldValue {
        using Array = std::vector<FieldValue>;

        std::variant<std::string, bool, int, double, Vec3, Array> value;
};

struct Field {
        std::string name;
        FieldValue fieldValue;
};

struct Section {
        std::string name;
        std::vector<std::variant<Comment, EmptyLine, Field> > elements;
};

using DocumentElement = std::variant<
        Comment,
        EmptyLine,
        Section
>;

using Document = std::vector<DocumentElement>;

//[Structure]
//
//Document
// ├── Comment("Application configuration")
// ├── EmptyLine
// └── Section("Graphics")
//     ├── Comment("Resolution")
//     ├── Field("width", 1920)
//     └── Field("height", 1080)

namespace VoxelFoxFileHandler {
        Document readFile(const Util::File &file);

        void writeFile(Util::File file, const Document &document);

        Section *getSection(Document &document, const std::string &name);

        Section &addSection(Document &document, const std::string &name);

        bool removeSection(Document &document, const std::string &name);

        Field *getField(Section &section, const std::string &name);

        void addField(Section &section, Field field);

        bool removeField(Section &section, const std::string &name);

        void addComment(Document &document, std::string comment);

        void addComment(Section &section, std::string comment);
}


