#include "catch_amalgamated.hpp"

#include "core/resources/resource_file_handler.hpp"

#include <chrono>
#include <filesystem>

namespace {
    class TemporaryDirectory {
    public:
        explicit TemporaryDirectory(const std::string& prefix) {
            const auto suffix = std::chrono::steady_clock::now().time_since_epoch().count();
            m_path = std::filesystem::temp_directory_path()
                / (prefix + std::to_string(suffix));
            std::filesystem::create_directories(m_path);
        }

        ~TemporaryDirectory() {
            std::error_code error;
            std::filesystem::remove_all(m_path, error);
        }

        [[nodiscard]] const std::filesystem::path& path() const {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };

    std::string readField(const std::filesystem::path& filePath, const std::string& sectionName,
        const std::string& fieldName) {
        Document document = VoxelFoxFileHandler::readFile(Util::File(filePath));
        for (auto& element : document) {
            auto* section = std::get_if<Section>(&element);
            if (!section || section->name != sectionName)
                continue;
            for (const auto& sectionElement : section->elements) {
                const auto* field = std::get_if<Field>(&sectionElement);
                if (!field || field->name != fieldName)
                    continue;
                return std::get<std::string>(field->fieldValue.value);
            }
        }
        throw std::runtime_error("Expected test field was not written");
    }
}

TEST_CASE("ResourceFileHandler copies mesh sources and writes portable references") {
    TemporaryDirectory temporaryDirectory("voxelfox_mesh_save_tests_");
    const auto sourceDirectory = temporaryDirectory.path() / "source";
    const auto objectPath = sourceDirectory / "well #1.obj";
    const auto materialPath = sourceDirectory / "well material.mtl";
    Util::File(objectPath).writeText("o well\n");
    Util::File(materialPath).writeText("newmtl stone\nKd 0.5 0.5 0.5\n");

    const MeshAssetRefs refs {
        .objectFile = objectPath.string(),
        .materialFile = materialPath.string()
    };
    const auto saved = ResourceFileHandler::saveMesh(refs, temporaryDirectory.path());

    const auto meshDirectory = temporaryDirectory.path() / ".engine" / "meshes";
    CHECK(saved.descriptorPath == meshDirectory / "well #1.mesh");
    CHECK(std::filesystem::is_regular_file(meshDirectory / objectPath.filename()));
    CHECK(std::filesystem::is_regular_file(meshDirectory / materialPath.filename()));
    CHECK(saved.refs.objectFile == (meshDirectory / objectPath.filename()).string());
    CHECK(saved.refs.materialFile == (meshDirectory / materialPath.filename()).string());
    CHECK(readField(saved.descriptorPath, "Data", "obj") == objectPath.filename().string());
    CHECK(readField(saved.descriptorPath, "Data", "mat") == materialPath.filename().string());

    const MeshAssetRefs loadedRefs = ResourceFileHandler::loadMeshRefs(saved.descriptorPath);
    CHECK(loadedRefs.objectFile == saved.refs.objectFile);
    CHECK(loadedRefs.materialFile == saved.refs.materialFile);
}

TEST_CASE("ResourceFileHandler supports meshes without an explicit material file") {
    TemporaryDirectory temporaryDirectory("voxelfox_mesh_without_material_tests_");
    const auto objectPath = temporaryDirectory.path() / "source" / "plain.obj";
    Util::File(objectPath).writeText("o plain\n");

    const MeshAssetRefs refs {
        .objectFile = objectPath.string(),
        .materialFile = {}
    };
    const auto saved = ResourceFileHandler::saveMesh(refs, temporaryDirectory.path());

    CHECK(readField(saved.descriptorPath, "Data", "mat").empty());
    const MeshAssetRefs loadedRefs = ResourceFileHandler::loadMeshRefs(saved.descriptorPath);
    CHECK(loadedRefs.objectFile == saved.refs.objectFile);
    CHECK(loadedRefs.materialFile.empty());
}

TEST_CASE("ResourceFileHandler rejects descriptor paths outside the mesh folder") {
    TemporaryDirectory temporaryDirectory("voxelfox_mesh_invalid_descriptor_tests_");
    const auto meshDirectory = temporaryDirectory.path() / ".engine" / "meshes";
    std::filesystem::create_directories(meshDirectory);
    Util::File(meshDirectory / "bad.mesh").writeText(
        "[Data]\n"
        "obj = \"../outside.obj\"\n"
        "mat = \"\"\n"
    );

    CHECK_THROWS(ResourceFileHandler::loadMeshRefs(meshDirectory / "bad.mesh"));
}

TEST_CASE("ResourceFileHandler does not overwrite mesh assets on basename collision") {
    TemporaryDirectory temporaryDirectory("voxelfox_mesh_collision_tests_");
    const auto sourcePath = temporaryDirectory.path() / "source" / "well.obj";
    const auto meshDirectory = temporaryDirectory.path() / ".engine" / "meshes";
    const auto existingTarget = meshDirectory / "well.obj";
    Util::File(sourcePath).writeText("o source\n");
    Util::File(existingTarget).writeText("o existing\n");

    const MeshAssetRefs refs {
        .objectFile = sourcePath.string(),
        .materialFile = {}
    };
    CHECK_THROWS(ResourceFileHandler::saveMesh(refs, temporaryDirectory.path()));
    CHECK(Util::File::read(existingTarget.string()) == "o existing\n");
    CHECK_FALSE(std::filesystem::exists(meshDirectory / "well.mesh"));
}
