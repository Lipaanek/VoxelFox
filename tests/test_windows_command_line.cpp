#include "catch_amalgamated.hpp"
#include "platform/windows/detail/command_line.hpp"

TEST_CASE("Windows command-line arguments quote paths with spaces") {
        REQUIRE(
                Platform::Windows::detail::quoteCommandLineArgument(L"C:\\Program Files\\VoxelFox\\VoxelFox.exe")
                == L"\"C:\\Program Files\\VoxelFox\\VoxelFox.exe\""
        );
}

TEST_CASE("Windows command-line arguments escape embedded quotes") {
        REQUIRE(
                Platform::Windows::detail::quoteCommandLineArgument(L"say \"hello\"")
                == L"\"say \\\"hello\\\"\""
        );
}

TEST_CASE("Windows command-line arguments double trailing backslashes") {
        REQUIRE(
                Platform::Windows::detail::quoteCommandLineArgument(L"C:\\folder with spaces\\")
                == L"\"C:\\folder with spaces\\\\\""
        );
}
