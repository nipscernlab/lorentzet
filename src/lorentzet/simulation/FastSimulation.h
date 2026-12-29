// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The fast simulation of the reference, as FastSimulationToolListCfg
// (G4AtlasTools/G4AtlasToolsConfig.py) configures it for tag s4676, with BeamPipeSimMode FastSim
// and LArParameterization FrozenShowersFCalOnly: SimpleFastKiller in the region BeampipeFwdCut,
// the frozen showers of FCALFastShower in FCALPara and of FCAL2FastShower in FCAL2Para, and
// DeadMaterialShower in DeadMaterial, with the tools of Athena (third_party/athena). The frozen
// showers come from the shower libraries of LArG4ShowerLibSvcCfg, which LArG4ShowerLibSvc finds
// through CALIBPATH on the public CVMFS repository (SOURCES.md).
#ifndef LORENTZET_SIMULATION_FASTSIMULATION_H
#define LORENTZET_SIMULATION_FASTSIMULATION_H

#include <memory>
#include <string>
#include <vector>

class AthService;
class FastSimulationBase;
class FCALDetectorManager;
class G4VPhysicsConstructor;

namespace lorentzet::simulation {

class FastSimulation {
  public:
    // Makes and initialises the shower library service; throws std::runtime_error on failure.
    FastSimulation();
    ~FastSimulation();
    FastSimulation(const FastSimulation &) = delete;
    FastSimulation &operator=(const FastSimulation &) = delete;

    // The physics constructor that adds the fast simulation process to every particle, which
    // PhysicsListSvc registers after the physics options (FastSimulationConstructorTool). The
    // physics list owns it.
    static G4VPhysicsConstructor *makePhysics();

    // Makes the fast simulation models in their regions, once the world is built and the LAr
    // sensitive detectors are made, as G4AtlasDetectorConstructionTool does in
    // ConstructSDandField; returns their names, in the order of the reference.
    std::vector<std::string> attach();

  private:
    std::unique_ptr<AthService> m_showerLibrary;
    std::unique_ptr<FCALDetectorManager> m_fcalManager;
    std::vector<std::unique_ptr<FastSimulationBase>> m_tools;
};

} // namespace lorentzet::simulation

#endif
