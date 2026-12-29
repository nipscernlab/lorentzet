// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: finds a data file or directory in the
// directories of an environment variable, as PathResolver does. In the AlmaLinux 9 container with
// Athena 25.0.62 set up (scripts/run.sh), DATAPATH holds the share directory of the release and
// ATLASCALDATA the data directories of the release, among them ReleaseData/v20.
#ifndef LORENTZET_COMPAT_PATHRESOLVER_H
#define LORENTZET_COMPAT_PATHRESOLVER_H

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>

class PathResolver {
  public:
    static std::string find_file(const std::string &name, const std::string &variable) {
        return find(name, variable, false);
    }
    static std::string find_directory(const std::string &name, const std::string &variable) {
        return find(name, variable, true);
    }

  private:
    static std::string find(const std::string &name, const std::string &variable,
                            bool directoryWanted) {
        const char *value = std::getenv(variable.c_str());
        if (value == nullptr) {
            return "";
        }
        std::istringstream directories(value);
        std::string directory;
        while (std::getline(directories, directory, ':')) {
            const std::filesystem::path candidate = std::filesystem::path(directory) / name;
            if (std::filesystem::exists(candidate) &&
                std::filesystem::is_directory(candidate) == directoryWanted) {
                return candidate.string();
            }
        }
        return "";
    }
};

// Finds a calibration file in the directories of CALIBPATH, as PathResolver does before it tries
// the web server of the calibration area. In the container with Athena 25.0.62 set up, CALIBPATH
// holds the GroupData directory of the public CVMFS repository atlas.cern.ch.
inline std::string PathResolverFindCalibFile(const std::string &name) {
    return PathResolver::find_file(name, "CALIBPATH");
}

#endif
