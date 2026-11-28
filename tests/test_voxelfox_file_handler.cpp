#include "catch_amalgamated.hpp"
#include "core/readable_files/voxelfox_file_handler.hpp"

#include <chrono>
#include <filesystem>
#include <string>

TEST_CASE("VoxelFoxFileHandler writes and reads ordered typed documents") {
    using namespace VoxelFoxFileHandler;

    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_file_handler_tests_" + std::to_string(suffix))
        / "settings.vxf";

    Document document;
    addComment(document, "General settings");
    document.emplace_back(EmptyLine {});

    Section& graphics = addSection(document, "Graphics");
    addComment(graphics, "Display options");
    addField(graphics, Field {
        .name = "width",
        .fieldValue = FieldValue { .value = 1920 }
    });
    addField(graphics, Field {
        .name = "enabled",
        .fieldValue = FieldValue { .value = true }
    });
    addField(graphics, Field {
        .name = "vsync",
        .fieldValue = FieldValue { .value = false }
    });
    addField(graphics, Field {
        .name = "scale",
        .fieldValue = FieldValue { .value = 0.8 }
    });
    addField(graphics, Field {
        .name = "label",
        .fieldValue = FieldValue { .value = std::string{ "A \"quoted\" line\nnext" } }
    });
    addField(graphics, Field {
        .name = "background",
        .fieldValue = FieldValue {
            .value = Vec3 { .x = 0.1, .y = 0.2, .z = 0.3 }
        }
    });

    writeFile(Util::File(path), document);
    const std::string expected =
        "# General settings\n"
        "\n"
        "[Graphics]\n"
        "# Display options\n"
        "width = 1920\n"
        "enabled = true\n"
        "vsync = false\n"
        "scale = 0.8\n"
        "label = \"A \\\"quoted\\\" line\\nnext\"\n"
        "background = vec3(0.1, 0.2, 0.3)\n";
    REQUIRE(Util::File::read(path.string()) == expected);

    const Document loaded = readFile(Util::File(path));
    REQUIRE(loaded.size() == 3);
    CHECK(std::get<Comment>(loaded[0]).text == "General settings");
    CHECK(std::holds_alternative<EmptyLine>(loaded[1]));

    const Section& loadedGraphics = std::get<Section>(loaded[2]);
    REQUIRE(loadedGraphics.elements.size() == 7);
    CHECK(std::get<Comment>(loadedGraphics.elements[0]).text == "Display options");
    CHECK(std::get<int>(std::get<Field>(loadedGraphics.elements[1]).fieldValue.value) == 1920);
    CHECK(std::get<bool>(std::get<Field>(loadedGraphics.elements[2]).fieldValue.value));
    CHECK_FALSE(std::get<bool>(std::get<Field>(loadedGraphics.elements[3]).fieldValue.value));
    CHECK(std::get<double>(std::get<Field>(loadedGraphics.elements[4]).fieldValue.value) == 0.8);
    CHECK(std::get<std::string>(std::get<Field>(loadedGraphics.elements[5]).fieldValue.value)
        == "A \"quoted\" line\nnext");
    const Vec3 loadedBackground = std::get<Vec3>(
        std::get<Field>(loadedGraphics.elements[6]).fieldValue.value
    );
    CHECK(loadedBackground.x == 0.1);
    CHECK(loadedBackground.y == 0.2);
    CHECK(loadedBackground.z == 0.3);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("VoxelFoxFileHandler lookup and removal use the first matching item") {
    using namespace VoxelFoxFileHandler;

    Document document;
    addField(addSection(document, "Graphics"), Field {
        .name = "width",
        .fieldValue = FieldValue { .value = 800 }
    });
    Section* first = getSection(document, "Graphics");
    REQUIRE(first != nullptr);
    addField(*first, Field {
        .name = "width",
        .fieldValue = FieldValue { .value = 1920 }
    });
    addSection(document, "Graphics");

    first = getSection(document, "Graphics");
    REQUIRE(first != nullptr);
    REQUIRE(getField(*first, "width") != nullptr);
    CHECK(std::get<int>(getField(*first, "width")->fieldValue.value) == 800);
    CHECK(removeField(*first, "width"));
    CHECK(std::get<int>(getField(*first, "width")->fieldValue.value) == 1920);
    CHECK(removeSection(document, "Graphics"));
    CHECK(getSection(document, "Graphics") != nullptr);
}

TEST_CASE("VoxelFoxFileHandler parses Vec3 values inside arrays") {
    using namespace VoxelFoxFileHandler;

    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_file_handler_vec3_tests_" + std::to_string(suffix))
        / "settings.vxf";

    Util::File(path).writeText(
        "[Graphics]\npoints = [vec3(1, 2, 3), 4]\n"
    );

    const Document document = readFile(Util::File(path));
    const Section& graphics = std::get<Section>(document[0]);
    const FieldValue::Array& points = std::get<FieldValue::Array>(
        std::get<Field>(graphics.elements[0]).fieldValue.value
    );
    REQUIRE(points.size() == 2);

    const Vec3 point = std::get<Vec3>(points[0].value);
    CHECK(point.x == 1.0);
    CHECK(point.y == 2.0);
    CHECK(point.z == 3.0);
    CHECK(std::get<int>(points[1].value) == 4);

    std::filesystem::remove_all(path.parent_path());
}

TEST_CASE("VoxelFoxFileHandler rejects malformed field values and missing files") {
    using namespace VoxelFoxFileHandler;

    const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto path = std::filesystem::temp_directory_path()
        / ("voxelfox_file_handler_invalid_tests_" + std::to_string(suffix))
        / "settings.vxf";

    Util::File(path).writeText("[Graphics]\nwidth = not-a-value\n");
    CHECK_THROWS(readFile(Util::File(path)));
    CHECK_THROWS(readFile(Util::File(path.parent_path() / "missing.vxf")));

    std::filesystem::remove_all(path.parent_path());
}
