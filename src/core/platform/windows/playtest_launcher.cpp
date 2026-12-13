#include "core/platform/playtest_launcher.hpp"

#include <windows.h>

#include <stdexcept>
#include <system_error>
#include <string>
#include <string_view>
#include <vector>

namespace {
        std::wstring quoteWindowsArgument(const std::wstring_view argument) {
                std::wstring quoted = L"\"";
                std::size_t backslashes = 0;

                for (const wchar_t character: argument) {
                        if (character == L'\\') {
                                ++backslashes;
                                continue;
                        }

                        if (character == L'"') {
                                quoted.append(backslashes * 2 + 1, L'\\');
                                quoted.push_back(L'"');
                        } else {
                                quoted.append(backslashes, L'\\');
                                quoted.push_back(character);
                        }
                        backslashes = 0;
                }

                quoted.append(backslashes * 2, L'\\');
                quoted.push_back(L'"');
                return quoted;
        }
}

namespace Platform {
        void launchPlaytest(const std::filesystem::path &projectRoot) {
                std::vector<wchar_t> executableBuffer(32768);
                const DWORD executableLength = GetModuleFileNameW(
                        nullptr,
                        executableBuffer.data(),
                        static_cast<DWORD>(executableBuffer.size())
                );

                if (executableLength == 0) {
                        throw std::system_error(
                                static_cast<int>(GetLastError()),
                                std::system_category(),
                                "Could not determine the VoxelFox executable path"
                        );
                }
                if (static_cast<std::size_t>(executableLength) >= executableBuffer.size()) {
                        throw std::runtime_error("The VoxelFox executable path exceeds the supported length");
                }

                const std::filesystem::path executablePath(
                        std::wstring(executableBuffer.data(), executableLength)
                );
                const std::filesystem::path absoluteProjectRoot =
                                std::filesystem::absolute(projectRoot).lexically_normal();

                std::wstring commandLine = quoteWindowsArgument(executablePath.native());
                commandLine += L" --playback --project ";
                commandLine += quoteWindowsArgument(absoluteProjectRoot.native());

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
                )) {
                        throw std::system_error(
                                static_cast<int>(GetLastError()),
                                std::system_category(),
                                "Could not launch the Playtest process"
                        );
                }

                CloseHandle(processInfo.hThread);
                CloseHandle(processInfo.hProcess);
        }
}
