#pragma once

#include <filesystem>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/util/event.hpp"

namespace ImportManagerEventNames {
        inline constexpr char FilesAccepted[] = "editor.import.files_accepted";
        inline constexpr char ClearRequested[] = "editor.import.clear_requested";
        inline constexpr char ImportRequested[] = "editor.import.import_requested";
        inline constexpr char StateChanged[] = "editor.import.state_changed";
}

struct ImportFileGroupViewState {
        std::string s_label;
        std::vector<std::filesystem::path> s_files;
        bool s_required = false;
        bool s_multiple = false;
};

struct ImportFormatViewState {
        std::string s_name;
        ImportFileGroupViewState s_source;
        std::vector<ImportFileGroupViewState> s_dependencies;
        std::size_t s_ignoredFileCount = 0;
};

struct ImportManagerViewState {
        std::size_t s_stagedFileCount = 0;
        bool s_ambiguousFormat = false;
        bool s_canImport = false;
        std::optional<ImportFormatViewState> s_selection;
};

struct ImportFilesAcceptedEvent final : Util::Event {
        explicit ImportFilesAcceptedEvent(std::vector<std::filesystem::path> files)
                : s_files(std::move(files)) {}

        std::vector<std::filesystem::path> s_files;
};

struct ImportClearRequestedEvent final : Util::Event {};

struct ImportRequestedEvent final : Util::Event {};

struct ImportManagerStateChangedEvent final : Util::Event {
        explicit ImportManagerStateChangedEvent(ImportManagerViewState state)
                : s_state(std::move(state)) {}

        ImportManagerViewState s_state;
};
