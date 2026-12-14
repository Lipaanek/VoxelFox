#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace Platform::Windows::detail {
        inline std::wstring quoteCommandLineArgument(const std::wstring_view argument) {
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
