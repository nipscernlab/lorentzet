// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// lorentzet-read-hits: reads a hits file of lorentzet-simulate back with the Athena converters and
// reports the hits of each event in the lines that lorentzet-simulate prints.
//
// Usage: lorentzet-read-hits [--inputs DIR] FILE
//   default: inputs, where the LAr tables are (the LAr converter numbers the cells with
//   CaloCell_ID)
#include <array>
#include <cstddef>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "CLHEP/Units/SystemOfUnits.h"
#include "LArSimEvent/LArHit.h"
#include "LArSimEvent/LArHitContainer.h"
#include "TileSimEvent/TileHit.h"
#include "TileSimEvent/TileHitVector.h"

#include "lorentzet/athena/LArTables.h"
#include "lorentzet/io/HitsFile.h"

int main(int argc, char **argv) {
    try {
        const std::vector<std::string> arguments(argv + 1, argv + argc);
        std::string inputs = "inputs";
        std::string path;
        for (std::size_t i = 0; i < arguments.size(); ++i) {
            if (arguments[i] == "--inputs" && i + 1 < arguments.size()) {
                inputs = arguments[++i];
            } else if (path.empty()) {
                path = arguments[i];
            } else {
                throw std::invalid_argument("unexpected argument " + arguments[i]);
            }
        }
        if (path.empty()) {
            throw std::invalid_argument("usage: lorentzet-read-hits [--inputs DIR] FILE");
        }
        lorentzet::athena::loadLArTables(inputs + "/lar_cells.txt", inputs + "/lar_geometry.txt");

        lorentzet::io::HitsFileReader reader(path);
        std::array<LArHitContainer, 4> lar;
        TileHitVector tile;
        McEventCollection truth;
        lorentzet::io::EventInfo info;
        for (std::size_t event = 0; event < reader.events(); ++event) {
            reader.read(event, lar, tile);
            if (reader.hasInput()) {
                reader.readInput(truth, info);
                std::cout << "truth " << event << ": run " << info.runNumber << ", event "
                          << info.eventNumber << ", channel " << info.mcChannelNumber << ", "
                          << lorentzet::io::describe(lorentzet::io::summarise(truth)) << '\n';
            }
            for (std::size_t i = 0; i < lar.size(); ++i) {
                double energy = 0;
                for (const LArHit *hit : lar.at(i)) {
                    energy += hit->energy();
                }
                std::cout << "event " << event << ": " << lar.at(i).size() << ' '
                          << lorentzet::io::larCollections.at(i) << " hits, energy "
                          << energy / CLHEP::MeV << " MeV\n";
            }
            double energy = 0;
            for (const TileHit &hit : tile) {
                for (int i = 0; i < hit.size(); ++i) {
                    energy += hit.energy(i);
                }
            }
            std::cout << "event " << event << ": " << tile.size() << " Tile hits, energy "
                      << energy / CLHEP::MeV << " MeV\n";
        }
        return EXIT_SUCCESS;
    } catch (const std::exception &error) {
        std::cerr << "lorentzet-read-hits: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
