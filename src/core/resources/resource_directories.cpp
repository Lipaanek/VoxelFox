#include "resource_directories.hpp"

#include <fstream>
#include <io.h>

#ifdef WIN32
system ("pause"); // Only works on Windows
#endif

namespace {
        Util::Directory getEngineFolder(const std::filesystem::path &projectRoot) {
                return Util::Directory(projectRoot).folder(".engine");
        }
}

namespace ResourceDirectories {
        Util::Directory getRawFolder(const std::filesystem::path &projectRoot) {
                return getEngineFolder(projectRoot).folder("raw");
        }

        Util::Directory getTypeFolder(const std::filesystem::path &projectRoot, const std::string &folderName) {
                return getEngineFolder(projectRoot).folder(folderName);
        }

        void copyFile(const std::string &from, const std::string &to, bool bOverWrite) {
                if (!bOverWrite && (0 == access(to.c_str(), 0x00))) {
                        throw std::runtime_error("Output file already exists");
                }

                std::ifstream ifs(from.c_str(), std::ios::binary);
                if (!ifs.is_open()) { throw std::runtime_error("Unable to open input file"); }

                std::ofstream ofs(to.c_str(), std::ios::trunc | std::ios::binary);
                if (!ofs.is_open()) { throw std::runtime_error("Unable to open output file"); }

                ifs.seekg(0, std::ios::end);
                std::ifstream::pos_type size = ifs.tellg();
                ifs.seekg(0);

                std::string sData(size, std::string::value_type());

                ifs.read(&sData[0], size);
                if (!ifs.good()) { throw std::runtime_error("Unable to read input file"); }

                ofs.write(sData.data(), size);
                if (!ifs.good()) { throw std::runtime_error("Unable to write output file"); }
        }
}
