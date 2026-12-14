#include "platform/playtest_launcher.hpp"

#include <windows.h>

#include <cstddef>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

#include "platform/windows/detail/command_line.hpp"

namespace {
        constexpr std::size_t kMaxExecutablePathLength = 32768;

        [[noreturn]] void throwLastWindowsError(const char *message) {
                throw std::system_error(
                        static_cast<int>(GetLastError()),
                        std::system_category(),
                        message
                );
        }

        std::filesystem::path getExecutablePath() {
                std::vector<wchar_t> buffer(260);
                while (true) {
                        const DWORD bufferSize = static_cast<DWORD>(buffer.size());
                        const DWORD executableLength = GetModuleFileNameW(nullptr, buffer.data(), bufferSize);
                        if (executableLength == 0)
                                throwLastWindowsError("Could not determine the VoxelFox executable path");

                        if (executableLength < bufferSize)
                                return std::filesystem::path(std::wstring(buffer.data(), executableLength));

                        if (buffer.size() == kMaxExecutablePathLength)
                                throw std::runtime_error(
                                        "The VoxelFox executable path exceeds the supported length"
                                );

                        buffer.resize(
                                buffer.size() > kMaxExecutablePathLength / 2
                                        ? kMaxExecutablePathLength
                                        : buffer.size() * 2
                        );
                }
        }

        std::wstring buildPlaytestCommandLine(
                const std::filesystem::path &executablePath,
                const std::filesystem::path &projectRoot
        ) {
                std::wstring commandLine =
                        Platform::Windows::detail::quoteCommandLineArgument(executablePath.native());
                commandLine += L" --playback --project ";
                commandLine += Platform::Windows::detail::quoteCommandLineArgument(projectRoot.native());
                return commandLine;
        }

        class ScopedHandle final {
        private:
                HANDLE m_handle;

        public:
                explicit ScopedHandle(const HANDLE handle) : m_handle(handle) {}

                ~ScopedHandle() {
                        if (m_handle != nullptr)
                                CloseHandle(m_handle);
                }

                ScopedHandle(const ScopedHandle &) = delete;

                ScopedHandle &operator=(const ScopedHandle &) = delete;
        };

        void launchProcess(
                const std::filesystem::path &executablePath,
                std::wstring commandLine
        ) {
                STARTUPINFOW startupInfo{};
                startupInfo.cb = static_cast<DWORD>(sizeof(startupInfo));
                PROCESS_INFORMATION processInfo{};

                if (!CreateProcessW(
                        executablePath.c_str(),
                        commandLine.data(),
                        nullptr,
                        nullptr,
                        FALSE,
                        0,
                        nullptr,
                        nullptr,
                        &startupInfo,
                        &processInfo
                ))
                        throwLastWindowsError("Could not launch the Playtest process");

                const ScopedHandle threadHandle(processInfo.hThread);
                const ScopedHandle processHandle(processInfo.hProcess);
        }
}

namespace Platform {
        void launchPlaytest(const std::filesystem::path &projectRoot) {
                const std::filesystem::path executablePath = getExecutablePath();
                const std::filesystem::path absoluteProjectRoot =
                                std::filesystem::absolute(projectRoot).lexically_normal();

                launchProcess(executablePath, buildPlaytestCommandLine(executablePath, absoluteProjectRoot));
        }
}
