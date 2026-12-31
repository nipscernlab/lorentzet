// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// lorentzet-geometry: builds the Geant4 geometry of the reference simulation and reports on it.
//
// Usage: lorentzet-geometry [--inputs DIR] [--tree DEPTH] [--overlaps PREFIX] [--points N]
//   --inputs    directory with the inputs of scripts/ (default: inputs)
//   --tree      print the placed volumes down to DEPTH levels below the world
//   --overlaps  check for overlaps the placed volumes whose name starts with PREFIX
//   --points    points per volume for the overlap check (default: 1000, as Geant4)
// It also prints the position and size of the FCAL modules (lorentzet/geometry/FcalModules.h).
// The exit status is 0 when the geometry builds and no overlap is found, 1 otherwise.
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "G4GeometryManager.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4VPhysicalVolume.hh"

#include "lorentzet/geometry/AtlasGeometry.h"
#include "lorentzet/geometry/FcalModules.h"

namespace {

struct Options {
    std::string inputs = "inputs";
    std::string overlapPrefix;
    int points = 1000;
    int treeDepth = -1;
};

Options parse(const std::vector<std::string> &arguments) {
    Options options;
    for (std::size_t i = 0; i < arguments.size(); ++i) {
        const std::string &argument = arguments[i];
        const bool hasValue = i + 1 < arguments.size();
        if (argument == "--inputs" && hasValue) {
            options.inputs = arguments[++i];
        } else if (argument == "--overlaps" && hasValue) {
            options.overlapPrefix = arguments[++i];
        } else if (argument == "--points" && hasValue) {
            options.points = std::stoi(arguments[++i]);
        } else if (argument == "--tree" && hasValue) {
            options.treeDepth = std::stoi(arguments[++i]);
        } else {
            throw std::invalid_argument("unknown or incomplete option " + argument);
        }
    }
    return options;
}

// Prints each placed volume with its logical volume and copy number, indented by depth.
void printTree(const G4VPhysicalVolume &volume, int depth, int maxDepth) {
    std::cout << std::string(static_cast<std::size_t>(2 * depth), ' ') << volume.GetName() << " ["
              << volume.GetLogicalVolume()->GetName() << ", copy " << volume.GetCopyNo() << "]\n";
    if (depth == maxDepth) {
        return;
    }
    const G4LogicalVolume &logical = *volume.GetLogicalVolume();
    // Geant4 10.6 counts daughters in std::size_t and indexes them with G4int.
    for (std::size_t i = 0; i < logical.GetNoDaughters(); ++i) {
        printTree(*logical.GetDaughter(static_cast<G4int>(i)), depth + 1, maxDepth);
    }
}

double secondsSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
}

} // namespace

int main(int argc, char **argv) {
    try {
        const Options options = parse(std::vector<std::string>(argv + 1, argv + argc));
        const auto start = std::chrono::steady_clock::now();

        lorentzet::geometry::AtlasGeometry geometry(
            lorentzet::geometry::GeometryInputs::inDirectory(options.inputs));
        std::cout << "GeoModel tree read and aligned in " << secondsSince(start) << " s\n";
        // In the columns of tests/reference/lar_alignment.txt.
        for (const auto &[key, aligned] : geometry.alignedKeys()) {
            std::cout << "  LAr alignment " << key << ' ' << aligned.transforms;
            if (aligned.inTable) {
                const auto &shift = aligned.translation;
                std::cout << std::flush;
                std::printf(" %.4f %.4f %.4f\n", shift.x(), shift.y(), shift.z());
                std::fflush(stdout);
            } else {
                std::cout << " none\n";
            }
        }

        G4VPhysicalVolume *world = geometry.buildWorld();
        std::cout << "Geant4 world " << world->GetName() << " built in " << secondsSince(start)
                  << " s: " << G4LogicalVolumeStore::GetInstance()->size() << " logical volumes, "
                  << G4PhysicalVolumeStore::GetInstance()->size() << " physical volumes\n";

        for (const auto &[region, volumes] : geometry.regionVolumes()) {
            std::cout << "  region " << region << ": " << volumes << " logical volume(s)\n";
        }
        // In the columns of tests/reference/fcal_modules.txt, in full precision.
        for (const auto &module : lorentzet::geometry::findFcalModules(*world)) {
            std::cout << std::flush;
            std::printf("  FCAL module %d %d", module.module, module.endcap);
            for (int row = 0; row < 3; ++row) {
                for (int column = 0; column < 4; ++column) {
                    std::printf(" %.17g", module.transform(row, column));
                }
            }
            std::printf(" %.17g %.17g %.17g\n", module.rMin, module.rMax, module.zHalfLength);
            std::fflush(stdout);
        }
        if (options.treeDepth >= 0) {
            printTree(*world, 0, options.treeDepth);
        }

        int overlaps = 0;
        if (!options.overlapPrefix.empty()) {
            int checked = 0;
            for (G4VPhysicalVolume *volume : *G4PhysicalVolumeStore::GetInstance()) {
                if (volume->GetName().find(options.overlapPrefix) != 0) {
                    continue;
                }
                ++checked;
                if (volume->CheckOverlaps(options.points, 0., false, 1)) {
                    ++overlaps;
                }
            }
            if (checked == 0) {
                throw std::runtime_error("no volume starts with " + options.overlapPrefix);
            }
            std::cout << "Overlap check of " << checked << " volumes starting with "
                      << options.overlapPrefix << ": " << overlaps << " overlap(s), "
                      << secondsSince(start) << " s in all\n";
        }
        G4GeometryManager::GetInstance()->OpenGeometry();
        return overlaps == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-geometry: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
