// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The LAr hits of the reference simulation, collected as the LAr sensitive detector tools of
// Athena 25.0.62 do (LArG4SDToolConfig with CalibrationRun off: EMBSDTool, EMECSDTool, FCALSDTool
// and HECSDTool).
//
// Each tool makes one LArG4SimpleSD per calculator, attached to the volumes of its configuration,
// with the calculators and the sensitive detector of Athena (third_party/athena). Before each event
// it puts a LArHitContainerBuilder for its collection (LArHitEMB, LArHitEMEC, LArHitFCAL,
// LArHitHEC) into the hit collections of the event; after the event Finalize moves the merged hits
// into the container. The calculators have the properties that the Athena configuration of the
// reference gives them; the others keep the defaults they declare.
#ifndef LORENTZET_SIMULATION_LARHITSCOLLECTOR_H
#define LORENTZET_SIMULATION_LARHITSCOLLECTOR_H

#include <array>
#include <memory>
#include <string>
#include <vector>

#include "HitManagement/HitCollectionMap.h"
#include "LArSimEvent/LArHitContainer.h"

class AthService;
class ILArCalculatorSvc;
class LArHitContainerBuilder;

namespace lorentzet::simulation {

class LArHitsCollector {
  public:
    // The LAr hit collections, in the order of the sensitive detector tools of the reference.
    static constexpr std::array<const char *, 4> collectionNames = {"LArHitEMB", "LArHitEMEC",
                                                                    "LArHitFCAL", "LArHitHEC"};

    // Makes and initialises the calculators. The LAr tables (athena::loadLArTables) and the EMEC
    // parameters (athena::loadEmecData, done when the world is built) must be loaded before, and
    // ATLASCALDATA must point to the data files of the release (SOURCES.md).
    explicit LArHitsCollector(std::shared_ptr<HitCollectionMap> collections);
    ~LArHitsCollector();
    LArHitsCollector(const LArHitsCollector &) = delete;
    LArHitsCollector &operator=(const LArHitsCollector &) = delete;

    // Makes the sensitive detectors and attaches them to their volumes, once the world is built;
    // returns how many logical volumes each collection covers, in the order of collectionNames.
    std::array<int, 4> attach();

    // Opens the hit collections of a new event.
    void beginEvent();

    // Closes the event: merges the hits into the containers, which stay valid until the next
    // beginEvent(), and returns them in the order of collectionNames.
    std::array<const LArHitContainer *, 4> endEvent();

  private:
    // The property names are those of the sensitive detector tool of the collection in Athena.
    struct Detector {
        std::string name;
        std::string calculatorProperty;
        std::string calculator;
        std::string volumesProperty;
        std::vector<std::string> volumes;
    };

    void add(std::unique_ptr<AthService> service, const std::string &name);
    int makeDetectors(const std::string &tool, const std::string &collection,
                      const std::vector<Detector> &detectors);

    std::shared_ptr<HitCollectionMap> m_collections;
    std::vector<std::unique_ptr<AthService>> m_services;
    std::array<LArHitContainerBuilder *, 4> m_hits{};
};

} // namespace lorentzet::simulation

#endif
