// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The simulation truth of the reference (issue #21): the interactions of Geant4 that the ISF kernel
// of Athena 25.0.62 adds to the truth record in the job of tag s4676, with the MC15aPlus truth
// strategy of the simulator FullG4MT_QS. As ISFFullUserActionSvcCfg
// (G4AtlasServices/G4AtlasUserActionConfig.py) sets it up:
//
// 1. the track processor of the full Geant4 simulator (TrackProcessorUserActionFullG4) attaches to
//    every track the generator particle it comes from and classifies it (primary, registered
//    secondary or secondary);
// 2. the truth user action (MCTruthUserAction) gives the primaries and the registered secondaries
//    a trajectory (ISFTrajectory), which hands each step with secondaries to the truth service as
//    a truth incident (Geant4TruthIncident);
// 3. the truth service (TruthSvc) records the incidents that one of the strategies of MC15aPlus
//    (GenericTruthStrategy) passes, with the barcodes of the legacy barcode service
//    (LegacyBarcodeSvc), into the truth record of the event, which the hits file then holds.
//
// The components come from Athena (third_party/athena) with the properties of the reference job.
// The entry layer tool, which fills the track records at the calorimeter and muon system
// boundaries, is replaced by one that records nothing, since lorentzet does not write those
// collections (docs/reproduce.md).
#ifndef LORENTZET_SIMULATION_SIMULATIONTRUTH_H
#define LORENTZET_SIMULATION_SIMULATIONTRUTH_H

#include <memory>
#include <vector>

#include "GeneratorObjects/McEventCollection.h"

class G4UserEventAction;
class G4UserSteppingAction;
class G4UserTrackingAction;

namespace Barcode {
class LegacyBarcodeSvc;
} // namespace Barcode

namespace ISF {
class GenericTruthStrategy;
class IEntryLayerTool;
class TruthSvc;
} // namespace ISF

namespace G4UA {
class G4AtlasEventAction;
class G4AtlasSteppingAction;
class G4AtlasTrackingAction;
namespace iGeant4 {
class MCTruthUserAction;
class TrackProcessorUserActionFullG4;
} // namespace iGeant4
} // namespace G4UA

namespace lorentzet::simulation {

class SimulationTruth {
  public:
    // Makes the truth service, its strategies and barcode service, and the user actions. The GeoID
    // service of the reference must be declared before (lorentzet::input::EvntInput declares it).
    SimulationTruth();
    ~SimulationTruth();
    SimulationTruth(const SimulationTruth &) = delete;
    SimulationTruth &operator=(const SimulationTruth &) = delete;
    SimulationTruth(SimulationTruth &&) = delete;
    SimulationTruth &operator=(SimulationTruth &&) = delete;

    // Starts the barcodes of the simulation after the largest barcodes of the truth record of the
    // event, as SimKernelMT::execute tells the truth service at the start of each event.
    void beginEvent(const McEventCollection &truth);

    // The user actions of Geant4 that call the actions of the reference in the order of
    // ISFUserActionSvcCfg; Geant4 takes ownership of each when it is set. The event action calls
    // `events` after the actions of the reference.
    G4UserEventAction *makeEventAction(const std::vector<G4UserEventAction *> &events);
    G4UserTrackingAction *makeTrackingAction();
    G4UserSteppingAction *makeSteppingAction(const std::vector<G4UserSteppingAction *> &steps);

  private:
    std::unique_ptr<Barcode::LegacyBarcodeSvc> m_barcodes;
    std::vector<std::unique_ptr<ISF::GenericTruthStrategy>> m_strategies;
    std::unique_ptr<ISF::TruthSvc> m_truthService;
    std::unique_ptr<ISF::IEntryLayerTool> m_entryLayer;
    std::unique_ptr<G4UA::iGeant4::TrackProcessorUserActionFullG4> m_trackProcessor;
    std::unique_ptr<G4UA::iGeant4::MCTruthUserAction> m_truthAction;
};

} // namespace lorentzet::simulation

#endif
