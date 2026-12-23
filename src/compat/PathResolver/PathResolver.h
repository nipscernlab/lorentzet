// Replacement for the Athena header of the same name: finds a data file in the directories of an
// environment variable, as PathResolver::find_file does. In the AlmaLinux 9 container with Athena
// 25.0.62 set up (scripts/run.sh), DATAPATH holds the share directory of the release.
#ifndef LORENTZET_COMPAT_PATHRESOLVER_H
#define LORENTZET_COMPAT_PATHRESOLVER_H

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>

class PathResolver {
  public:
    static std::string find_file(const std::string &name, const std::string &variable) {
        const char *value = std::getenv(variable.c_str());
        if (value == nullptr) {
            return "";
        }
        std::istringstream directories(value);
        std::string directory;
        while (std::getline(directories, directory, ':')) {
            const std::filesystem::path candidate = std::filesystem::path(directory) / name;
            if (std::filesystem::exists(candidate)) {
                return candidate.string();
            }
        }
        return "";
    }
};

#endif
