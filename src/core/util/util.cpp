#include "util.hpp"

#include <iostream>
#include <vector>

namespace Util {
        namespace Log {
                void error(const std::string &message) {
                        std::cerr << "[ERROR] " << message << "\n" << std::flush;
                }

                void log(const std::string &message) {
                        std::cout << "[LOG] " << message << "\n" << std::flush;
                }

                void warning(const std::string &message) {
                        std::cerr << "[WARN] " << message << "\n" << std::flush;
                }

                void scriptLoadLog(const LoadScriptResult &result) {
                        switch (result.result) {
                                case LoadResult::Success:
                                        break;

                                case LoadResult::Pending:
                                        Util::Log::log(result.message);
                                        break;

                                case LoadResult::Skipped:
                                        Util::Log::log(result.message);
                                        break;

                                case LoadResult::Failed:
                                        Util::Log::error(result.message);
                                        break;
                        }
                }
        }

        namespace String {
                std::vector<std::string> split(const std::string &s, const std::string &delimiter) {
                        std::vector<std::string> tokens;
                        size_t start = 0;
                        while (true) {
                                size_t pos = s.find(delimiter, start);
                                if (pos == std::string::npos) {
                                        tokens.push_back(s.substr(start));
                                        break;
                                }
                                tokens.push_back(s.substr(start, pos - start));
                                start = pos + delimiter.length();
                        }
                        return tokens;
                }

                std::vector<std::string> splitWhitespace(const std::string &s) {
                        std::vector<std::string> tokens;
                        std::string token;
                        for (char c: s) {
                                if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                                        if (!token.empty()) {
                                                tokens.push_back(token);
                                                token.clear();
                                        }
                                } else {
                                        token += c;
                                }
                        }
                        if (!token.empty())
                                tokens.push_back(token);

                        return tokens;
                }
        }
}