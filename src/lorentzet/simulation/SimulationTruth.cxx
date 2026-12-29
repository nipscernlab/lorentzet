// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/simulation/SimulationTruth.h"

#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "AtlasDetDescr/AtlasRegion.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "G4AtlasEventAction.h"
#include "G4AtlasSteppingAction.h"
#include "G4AtlasTrackingAction.h"
#include "GaudiKernel/SmartIF.h"
#include "GenericTruthStrategy.h"
#include "ISF_Interfaces/IEntryLayerTool.h"
#include "ISF_Interfaces/ITruthSvc.h"
#include "LegacyBarcodeSvc.h"
#include "MCTruthUserAction.h"
#include "TrackProcessorUserActionFullG4.h"
#include "TruthSvc.h"
#include "TruthUtils/MagicNumbers.h"

namespace lorentzet::simulation {

namespace {

void check(StatusCode status, const std::string &what) {
    if (status.isFailure()) {
        throw std::runtime_error("simulation truth: " + what + " failed");
    }
}

// The properties that the Athena configuration of the reference gives a component.
using Configuration = std::function<void()>;

template <typename T>
std::unique_ptr<T> makeService(const std::string &name, const Configuration &configuration) {
    athena::clearConfiguration();
    configuration();
    auto service = std::make_unique<T>(name, nullptr);
    athena::clearConfiguration();
    check(service->initialize(), name + " initialisation");
    return service;
}

template <typename T>
std::unique_ptr<T> makeTool(const std::string &type, const std::string &name,
                            const Configuration &configuration) {
    athena::clearConfiguration();
    configuration();
    auto tool = std::make_unique<T>(type, name, nullptr);
    athena::clearConfiguration();
    check(tool->initialize(), name + " initialisation");
    return tool;
}

// The strategy groups of MC15TruthServiceCfg (ISF_Services/ISF_ServicesConfig.py), with the
// properties of their configurations in ISF_HepMC_Tools/ISF_HepMC_ToolsConfig.py, in the order of
// the truth service. The energies and momenta are numbers in the internal unit, MeV, as there; the
// regions are those of AtlasDetDescr::AtlasRegion (1 the inner detector, 2 the forward region and
// beam pipe, 3 the calorimeters).
struct Strategy {
    std::string name;
    Configuration configuration;
};

std::vector<Strategy> mc15Strategies() {
    using CLHEP::MeV;
    return {
        {"ISF_MCTruthStrategyGroupID_MC15",
         [] {
             athena::configure("ParentMinPt", 100. * MeV);
             athena::configure("ChildMinPt", 300. * MeV);
             athena::configure("VertexTypes", std::vector<int>{3, 14, 15, 4, 5, 6, 7, 2, 12, 13});
             athena::configure("VertexTypeRangeLow", 201);
             athena::configure("VertexTypeRangeHigh", 298);
             athena::configure("Regions", std::vector<int>{1, 2});
         }},
        {"ISF_MCTruthStrategyGroupIDHadInt_MC15",
         [] {
             athena::configure("ParentMinPt", 100. * MeV);
             athena::configure("ChildMinPt", 300. * MeV);
             athena::configure("VertexTypes", std::vector<int>{111, 121, 131, 141, 151, 161, 210});
             athena::configure("AllowChildrenOrParentPassKineticCuts", true);
             athena::configure("Regions", std::vector<int>{1});
         }},
        // MC15TruthServiceCfg takes this group, not GroupCaloMuBrem_MC15, "for consistency with
        // old style", as its comment says.
        {"ISF_MCTruthStrategyGroupCaloMuBrem",
         [] {
             athena::configure("ParentMinEkin", 500. * MeV);
             athena::configure("ChildMinEkin", 100. * MeV);
             athena::configure("VertexTypes", std::vector<int>{3});
             athena::configure("ParentPDGCodes", std::vector<int>{13, -13});
             athena::configure("Regions", std::vector<int>{3});
         }},
        {"ISF_MCTruthStrategyGroupCaloDecay_MC15",
         [] {
             athena::configure("ParentMinEkin", 1000. * MeV);
             athena::configure("ChildMinEkin", 500. * MeV);
             athena::configure("VertexTypes", std::vector<int>{5, 6, 7});
             athena::configure("VertexTypeRangeLow", 201);
             athena::configure("VertexTypeRangeHigh", 298);
             athena::configure("Regions", std::vector<int>{3});
         }},
    };
}

// The entry layer tool of the track processor, in place of ISF_EntryLayerToolMT: lorentzet does
// not write the track record collections that it fills, so it records nothing. The track processor
// only calls registerParticle.
class NoEntryLayers final : public ISF::IEntryLayerTool {
  public:
    bool passesFilters(const ISF::ISFParticle & /*particle*/) override {
        return false;
    }
    ISF::EntryLayer identifyEntryLayer(const ISF::ISFParticle & /*particle*/) override {
        return ISF::fUnsetEntryLayer;
    }
    ISF::EntryLayer registerParticle(const ISF::ISFParticle & /*particle*/,
                                     ISF::EntryLayer layer) override {
        return layer;
    }
    void setupEvent() override {}
    const std::string &name() const override {
        return m_name;
    }

  private:
    std::string m_name = "ISF_EntryLayerToolMT";
};

// The name under which the truth service of the reference is declared to its users.
constexpr const char *truthServiceName = "ISF_MC15aPlusTruthService";

} // namespace

SimulationTruth::SimulationTruth() {
    // The barcode service of MC15aPlusBarcodeSvcCfg (BarcodeServices/BarcodeServicesConfig.py).
    m_barcodes = makeService<Barcode::LegacyBarcodeSvc>("Barcode_MC15aPlusBarcodeSvc", [] {});
    athena::declareService<Barcode::IBarcodeSvc>("BarcodeSvc", m_barcodes.get());

    std::vector<ISF::ITruthStrategy *> strategies;
    for (const Strategy &strategy : mc15Strategies()) {
        m_strategies.push_back(makeTool<ISF::GenericTruthStrategy>(
            "ISF::GenericTruthStrategy", strategy.name, strategy.configuration));
        strategies.push_back(m_strategies.back().get());
    }

    // The truth service of MC15aPlusTruthServiceCfg, through MC15TruthServiceCfg and
    // GenericTruthServiceCfg, for a quasi-stable simulator with the shadow event.
    m_truthService = makeService<ISF::TruthSvc>(truthServiceName, [&strategies] {
        athena::configure("BarcodeSvc", std::string("BarcodeSvc"));
        athena::configure("TruthStrategies", strategies);
        athena::configure("SkipIfNoChildren", true);
        athena::configure("SkipIfNoParentId", true);
        athena::configure("IgnoreUndefinedBarcodes", false);
        athena::configure("PassWholeVertices", false);
        athena::configure("ForceEndVtxInRegions",
                          std::vector<unsigned int>{AtlasDetDescr::fAtlasID});
        athena::configure("QuasiStableParticlesIncluded", true);
        athena::configure("QuasiStableParticleOverwrite", false);
    });
    athena::declareService<ISF::ITruthSvc>(truthServiceName, m_truthService.get());

    // The track processor of FullG4TrackProcessorUserActionToolCfg, for the Run 4 geometry
    // without the cavern (TruthVolumeLevel 1, IsITkGeometry), with the GeoID service of the input.
    m_entryLayer = std::make_unique<NoEntryLayers>();
    G4UA::iGeant4::TrackProcessorUserActionFullG4::Config processor(
        "FullG4TrackProcessorUserActionTool");
    processor.entryLayerTool = ToolHandle<ISF::IEntryLayerTool>(m_entryLayer.get());
    processor.geoIDSvc.setName("ISF_GeoIDSvc");
    processor.truthVolLevel = 1;
    processor.isITkGeometry = true;
    m_trackProcessor = std::make_unique<G4UA::iGeant4::TrackProcessorUserActionFullG4>(processor);

    // The truth user action of MCTruthUserActionToolCfg, with the default SecondarySavingLevel 2.
    G4UA::iGeant4::MCTruthUserAction::Config truth;
    truth.truthRecordSvc.setName(truthServiceName);
    truth.ilevel = 2;
    m_truthAction = std::make_unique<G4UA::iGeant4::MCTruthUserAction>(truth);
}

SimulationTruth::~SimulationTruth() = default;

void SimulationTruth::beginEvent(const McEventCollection &truth) {
    const int largestParticle =
        truth.empty() ? HepMC::UNDEFINED_ID : HepMC::maxGeneratedParticleBarcode(truth.at(0));
    const int largestVertex =
        truth.empty() ? HepMC::UNDEFINED_ID : HepMC::maxGeneratedVertexBarcode(truth.at(0));
    check(m_truthService->initializeTruthCollection(largestParticle, largestVertex),
          "initializeTruthCollection");
}

G4UserEventAction *
SimulationTruth::makeEventAction(const std::vector<G4UserEventAction *> &events) {
    auto action = std::make_unique<G4UA::G4AtlasEventAction>();
    action->addEventAction(m_trackProcessor.get());
    for (G4UserEventAction *event : events) {
        action->addEventAction(event);
    }
    return action.release();
}

G4UserTrackingAction *SimulationTruth::makeTrackingAction() {
    auto action = std::make_unique<G4UA::G4AtlasTrackingAction>();
    action->addTrackAction(m_trackProcessor.get());
    action->addTrackAction(m_truthAction.get());
    return action.release();
}

G4UserSteppingAction *
SimulationTruth::makeSteppingAction(const std::vector<G4UserSteppingAction *> &steps) {
    auto action = std::make_unique<G4UA::G4AtlasSteppingAction>();
    action->addAction(m_trackProcessor.get());
    for (G4UserSteppingAction *step : steps) {
        action->addAction(step);
    }
    return action.release();
}

} // namespace lorentzet::simulation
