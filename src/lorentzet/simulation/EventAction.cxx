// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/EventAction.h"

#include <cstddef>
#include <iostream>

#include "CLHEP/Units/SystemOfUnits.h"
#include "G4Event.hh"
#include "G4RunManager.hh"
#include "LArSimEvent/LArHit.h"
#include "TileSimEvent/TileHit.h"

#include "lorentzet/input/EvntInput.h"
#include "lorentzet/io/HitsFile.h"
#include "lorentzet/simulation/LArHitsCollector.h"
#include "lorentzet/simulation/TileHitsCollector.h"

namespace lorentzet::simulation {

void EventAction::EndOfEventAction(const G4Event *event) {
    // An event that the looper killer aborts makes the reference job fail, since the transport
    // tool of the ISF then returns a failure; lorentzet ends the run there and fails too.
    if (event->IsAborted()) {
        m_abortedEvent = event->GetEventID();
        m_lar.endEvent();
        m_tile.endEvent();
        if (m_input != nullptr) {
            m_input->finish();
        }
        G4RunManager::GetRunManager()->AbortRun(true);
        return;
    }
    const auto containers = m_lar.endEvent();
    for (std::size_t i = 0; i < containers.size(); ++i) {
        double larEnergy = 0;
        for (const LArHit *hit : *containers.at(i)) {
            larEnergy += hit->energy();
        }
        std::cout << "event " << event->GetEventID() << ": " << containers.at(i)->size() << ' '
                  << LArHitsCollector::collectionNames.at(i) << " hits, energy "
                  << larEnergy / CLHEP::MeV << " MeV\n";
    }
    const TileHitVector &hits = m_tile.endEvent();
    double energy = 0;
    for (const TileHit &hit : hits) {
        for (int i = 0; i < hit.size(); ++i) {
            energy += hit.energy(i);
        }
    }
    std::cout << "event " << event->GetEventID() << ": " << hits.size() << " Tile hits, energy "
              << energy / CLHEP::MeV << " MeV\n";
    if (m_input != nullptr) {
        m_input->finish();
    }
    if (m_file != nullptr && m_input != nullptr) {
        m_file->write(containers, hits, m_input->truth(), m_input->eventInfo());
    } else if (m_file != nullptr) {
        m_file->write(containers, hits);
    }
}

} // namespace lorentzet::simulation
