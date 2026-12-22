#include "lorentzet/geometry/AtlasWorld.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "CLHEP/Units/SystemOfUnits.h"
#include "G4Element.hh"
#include "G4LogicalVolume.hh"
#include "G4LogicalVolumeStore.hh"
#include "G4Material.hh"
#include "G4NistManager.hh"
#include "G4PVPlacement.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4Polycone.hh"
#include "G4ReflectionFactory.hh"
#include "G4RotationMatrix.hh"
#include "G4Transform3D.hh"
#include "G4Tubs.hh"
#include "G4VStoreNotifier.hh"
#include "GeoModelKernel/GeoLogVol.h"
#include "GeoModelKernel/GeoMaterial.h"
#include "GeoModelKernel/GeoPhysVol.h"
#include "GeoModelKernel/GeoShape.h"
#include "GeoModelKernel/GeoShapeShift.h"
#include "GeoModelKernel/GeoShapeUnion.h"
#include "GeoPrimitives/CLHEPtoEigenConverter.h"

#include "ExtParameterisedVolumeBuilder.h"
#include "Geo2G4AssemblyFactory.h"
#include "Geo2G4AssemblyVolume.h"

namespace lorentzet::geometry {
namespace {

// MaterialDescriptionTool::preGeometryConfigure of Athena: the materials that exist before the
// geometry, among them the Air of the envelopes.
void defineAthenaMaterials() {
    G4NistManager *nist = G4NistManager::Instance();
    G4Element *nitrogen = nist->FindOrBuildElement("N");
    G4Element *oxygen = nist->FindOrBuildElement("O");
    G4Element *argon = nist->FindOrBuildElement("Ar");
    G4Element *hydrogen = nist->FindOrBuildElement("H");
    G4Element *silicon = nist->FindOrBuildElement("Si");
    G4Element *calcium = nist->FindOrBuildElement("Ca");
    G4Element *aluminium = nist->FindOrBuildElement("Al");
    G4Element *iron = nist->FindOrBuildElement("Fe");

    auto *air = new G4Material("Air", 0.001214 * CLHEP::g / CLHEP::cm3, 4);
    air->AddElement(nitrogen, 0.7494);
    air->AddElement(oxygen, 0.2369);
    air->AddElement(argon, 0.0129);
    air->AddElement(hydrogen, 0.0008);
    auto *vacuum = new G4Material("Vacuum", 0.000001 * CLHEP::g / CLHEP::cm3, 1);
    vacuum->AddMaterial(air, 1.0);
    auto *concrete = new G4Material("Concrete", 2.3 * CLHEP::g / CLHEP::cm3, 6);
    concrete->AddElement(silicon, 0.227915);
    concrete->AddElement(oxygen, 0.605410);
    concrete->AddElement(hydrogen, 0.099720);
    concrete->AddElement(calcium, 0.049860);
    concrete->AddElement(aluminium, 0.014245);
    concrete->AddElement(iron, 0.002850);
    auto *rock = new G4Material("Rock", 2.33 * CLHEP::g / CLHEP::cm3, 1);
    rock->AddElement(silicon, 1);
}

// The detector being built, which LVNotifier and PVNotifier of G4AtlasServices put in front of the
// name of every new volume.
std::string &currentDetector() {
    static std::string name;
    return name;
}

class LogicalVolumeNamer : public G4VStoreNotifier {
  public:
    void NotifyRegistration() override {
        G4LogicalVolume *volume = G4LogicalVolumeStore::GetInstance()->back();
        volume->SetName(currentDetector() + "::" + volume->GetName());
    }
    void NotifyDeRegistration() override {}
};

class PhysicalVolumeNamer : public G4VStoreNotifier {
  public:
    void NotifyRegistration() override {
        G4VPhysicalVolume *volume = G4PhysicalVolumeStore::GetInstance()->back();
        const std::string prefix = currentDetector() + "::";
        if (volume->GetName().compare(0, prefix.size(), prefix) != 0) {
            volume->SetName(prefix + volume->GetName());
        }
    }
    void NotifyDeRegistration() override {}
};

// One detector tool of G4GeometryToolConfig.py: an envelope or a GeoModel detector.
struct Tool {
    enum class Kind : std::uint8_t { Polycone, Tubs, GeoDetector };
    std::string name;
    Kind kind;
    std::vector<double> zPlanes;
    std::vector<double> innerRadii;
    std::vector<double> outerRadii;
    double innerRadius = 0;
    double outerRadius = 0;
    double halfLength = 0;
    // For a GeoDetector, the name tags of the tree tops of its manager in the GeoModel world.
    std::vector<std::string> treeTops;
    std::vector<Tool> children;
};

Tool geoDetector(const std::string &name, std::vector<std::string> treeTops) {
    Tool tool{name, Tool::Kind::GeoDetector, {}, {}, {}, 0, 0, 0, std::move(treeTops), {}};
    return tool;
}

// The Run 4 world of the reference (G4GeometryToolConfig.py of 25.0.62, with the detectors that the
// simulation of tag s4676 builds), lengths in mm.
Tool referenceWorld() {
    // ATLASEnvelopeCfg with the muon system on and no WorldRRange or WorldZRange.
    std::vector<double> atlasOuter(18, 14201.);
    for (const std::size_t i : {0, 1, 16, 17}) {
        atlasOuter[i] = 1501.;
    }
    for (const std::size_t i : {2, 3, 14, 15}) {
        atlasOuter[i] = 2751.;
    }
    Tool atlas{"Atlas",
               Tool::Kind::Polycone,
               {-26046., -23001., -23001., -22031., -22031., -12899., -12899., -6741., -6741.,
                6741., 6741., 12899., 12899., 22031., 22031., 23001., 23001., 26046.},
               std::vector<double>(18, 0.),
               atlasOuter,
               0,
               0,
               0,
               {},
               {}};

    // MUONEnvelopeCfg.
    Tool muon{"MUONQ02",
              Tool::Kind::Polycone,
              {-26046., -23001., -23001., -22030., -22030., -18650., -18650., -12900., -12900.,
               -6783.,  -6783.,  -6748.,  -6748.,  -6550.,  -6550.,  -4000.,  -4000.,  4000.,
               4000.,   6550.,   6550.,   6748.,   6748.,   6783.,   6783.,   12900.,  12900.,
               18650.,  18650.,  22030.,  22030.,  23001.,  23001.,  26046.},
              {1050., 1050., 1050., 1050., 436.7, 436.7, 279.,  279.,  70.,   70.,   420., 420.,
               3800., 3800., 4255., 4255., 4255., 4255., 4255., 4255., 3800., 3800., 420., 420.,
               70.,   70.,   279.,  279.,  436.7, 436.7, 1050., 1050., 1050., 1050.},
              {1500.,  1500.,  2750.,  2750.,  12650., 12650., 13400., 13400., 14200.,
               14200., 14200., 14200., 14200., 14200., 14200., 14200., 13000., 13000.,
               14200., 14200., 14200., 14200., 14200., 14200., 14200., 14200., 13400.,
               13400., 12650., 12650., 2750.,  2750.,  1500.,  1500.},
              0,
              0,
              0,
              {},
              {geoDetector("Muon", {"Muon"})}};

    // ITKEnvelopeCfg for Run 4: it holds the HGTD too.
    Tool itk{"ITK",
             Tool::Kind::Tubs,
             {},
             {},
             {},
             28.8,
             1148.,
             3545.,
             {},
             {geoDetector("ITkPixel", {"ITkPixel"}), geoDetector("ITkStrip", {"ITkStrip"}),
              // The PLR description places the PLR inside the ITkPixelDetector envelope (reference
              // log: "envelope requested ITkPixelDetector"), so it is converted with ITkPixel and
              // its manager has no tree top of its own in the world: the PLR tool builds nothing.
              geoDetector("PLR", {}), geoDetector("HGTD", {"HGTD"})}};

    // CALOEnvelopeCfg for Run 4.
    Tool calo{"CALO",
              Tool::Kind::Polycone,
              {-6781., -6747., -6747., -6530., -6530., -4587., -4587., -4472.,
               -4472., -3545., -3545., 3545.,  3545.,  4472.,  4472.,  4587.,
               4587.,  6530.,  6530.,  6747.,  6747.,  6781.},
              {41.,   41.,  41.,  41., 41., 41., 64., 64., 120., 120., 1148.,
               1148., 120., 120., 64., 64., 41., 41., 41., 41.,  41.,  41.},
              {415.,  415.,  3795., 3795., 4251., 4251., 4251., 4251., 4251., 4251., 4251.,
               4251., 4251., 4251., 4251., 4251., 4251., 4251., 3795., 3795., 415.,  415.},
              0,
              0,
              0,
              {},
              {geoDetector("LArMgr", {"LArBarrel", "LArEndcapPos", "LArEndcapNeg"}),
               geoDetector("Tile", {"Tile"})}};

    // generateSubDetectorList: muon system, ITk, calorimeter and beam pipe, in this order.
    atlas.children = {muon, itk, calo, geoDetector("BeamPipe", {"BeamPipe"})};
    return atlas;
}

// The tree tops of the GeoModel world, by the name tag of their detector, in their order.
struct TreeTop {
    unsigned int index;
    PVConstLink volume;
};

class WorldBuilder {
  public:
    explicit WorldBuilder(PVConstLink geoWorld)
        : m_geoWorld(std::move(geoWorld)), m_air(findMaterial("std::Air")) {
        for (unsigned int i = 0; i < m_geoWorld->getNChildVols(); ++i) {
            m_treeTops[m_geoWorld->getNameOfChildVol(i)].push_back({i, m_geoWorld->getChildVol(i)});
        }
        m_builder.SetParam(false);
    }

    G4VPhysicalVolume *buildWorld(const Tool &world) {
        build(world, nullptr);
        for (const auto &[tag, tops] : m_treeTops) {
            if (!m_used.contains(tag)) {
                throw std::runtime_error("world: the tree top " + tag +
                                         " of the geometry database is built by no detector");
            }
        }
        return m_world;
    }

  private:
    // DetectorGeometryBase::Build of Athena: the detector name is set before the geometry is built,
    // so that its volumes carry it, and the subdetectors are built after it is placed.
    void build(const Tool &tool, G4LogicalVolume *parent) {
        currentDetector() = tool.name;
        if (tool.kind == Tool::Kind::GeoDetector && tool.treeTops.empty()) {
            // Geo2G4Builder::BuildTree returns no volume for a manager without tree tops, and
            // DetectorGeometryBase::PositionInParent then places nothing.
            return;
        }
        G4Transform3D top;
        G4LogicalVolume *volume = buildGeometry(tool, top);
        place(tool, volume, top, parent);
        for (const Tool &child : tool.children) {
            build(child, volume);
        }
    }

    G4LogicalVolume *buildGeometry(const Tool &tool, G4Transform3D &top) {
        G4Material *air = G4NistManager::Instance()->FindOrBuildMaterial("Air");
        switch (tool.kind) {
        case Tool::Kind::Polycone: {
            auto *solid = new G4Polycone(
                tool.name, 0., 360. * CLHEP::deg, static_cast<G4int>(tool.zPlanes.size()),
                tool.zPlanes.data(), tool.innerRadii.data(), tool.outerRadii.data());
            return new G4LogicalVolume(solid, air, tool.name);
        }
        case Tool::Kind::Tubs: {
            auto *solid = new G4Tubs(tool.name, tool.innerRadius, tool.outerRadius, tool.halfLength,
                                     0., 360. * CLHEP::deg);
            return new G4LogicalVolume(solid, air, tool.name);
        }
        case Tool::Kind::GeoDetector:
            return convert(tool, top);
        }
        throw std::logic_error("world: unknown tool kind");
    }

    // Geo2G4Builder::BuildTree of Athena. A detector with one tree top is that tree top, placed
    // with its transform in the world; a detector with several is an Air envelope shaped as the
    // union of their shapes, placed at the origin, with the tree tops inside it.
    G4LogicalVolume *convert(const Tool &tool, G4Transform3D &top) {
        std::vector<TreeTop> tops;
        for (const std::string &tag : tool.treeTops) {
            const auto found = m_treeTops.find(tag);
            if (found == m_treeTops.end()) {
                throw std::runtime_error("world: the geometry database has no tree top " + tag +
                                         " for " + tool.name);
            }
            m_used.insert(tag);
            tops.insert(tops.end(), found->second.begin(), found->second.end());
        }
        if (tops.size() == 1) {
            top = G4Transform3D(
                Amg::EigenTransformToCLHEP(m_geoWorld->getXToChildVol(tops.front().index)));
            return m_builder.Build(tops.front().volume);
        }

        const GeoShape *shape = &((*tops.front().volume->getLogVol()->getShape())
                                  << m_geoWorld->getXToChildVol(tops.front().index));
        for (std::size_t i = 1; i < tops.size(); ++i) {
            shape = &shape->add((*tops[i].volume->getLogVol()->getShape())
                                << m_geoWorld->getXToChildVol(tops[i].index));
        }
        auto envelope =
            make_intrusive<GeoPhysVol>(make_intrusive<GeoLogVol>(tool.name, shape, m_air));
        m_temporary.push_back(envelope);
        G4LogicalVolume *result = m_builder.Build(envelope);

        for (const TreeTop &treeTop : tops) {
            const G4Transform3D position(
                Amg::EigenTransformToCLHEP(m_geoWorld->getXToChildVol(treeTop.index)));
            int copy = 16969;
            if (const auto id = m_geoWorld->getIdOfChildVol(treeTop.index)) {
                copy = *id;
            }
            std::string name = m_geoWorld->getNameOfChildVol(treeTop.index);
            if (name == "ANON") {
                name = treeTop.volume->getLogVol()->getName();
            }
            G4LogicalVolume *volume = m_builder.Build(treeTop.volume);
            G4ReflectionFactory::Instance()->Place(position, name, volume, result, false, copy);
        }
        return result;
    }

    // DetectorGeometryBase::PositionInParent, with the rotation of
    // GeoDetectorTool::SetInitialTransformation for the GeoModel detectors.
    void place(const Tool &tool, G4LogicalVolume *volume, const G4Transform3D &top,
               G4LogicalVolume *parent) {
        if (parent == nullptr) {
            m_world = new G4PVPlacement(nullptr, G4ThreeVector(), volume, volume->GetName(),
                                        nullptr, false, 0, false);
            return;
        }
        auto *rotation = new G4RotationMatrix();
        G4ThreeVector position;
        if (tool.kind == Tool::Kind::GeoDetector) {
            *rotation = top.getRotation().inverse();
            position = top.getTranslation();
        }
        new G4PVPlacement(rotation, position, volume, volume->GetName(), parent, false, 0);
    }

    // The material of the envelopes of several tree tops: std::Air of the GeoModel material
    // manager, found here on a volume of the tree.
    const GeoMaterial *findMaterial(const std::string &name) const {
        std::deque<PVConstLink> queue{m_geoWorld};
        std::set<const GeoVPhysVol *> seen;
        while (!queue.empty()) {
            const PVConstLink volume = queue.front();
            queue.pop_front();
            if (!seen.insert(volume.get()).second) {
                continue;
            }
            if (volume->getLogVol()->getMaterial()->getName() == name) {
                return volume->getLogVol()->getMaterial();
            }
            for (unsigned int i = 0; i < volume->getNChildVols(); ++i) {
                queue.push_back(volume->getChildVol(i));
            }
        }
        throw std::runtime_error("world: no volume of the geometry database is made of " + name);
    }

    PVConstLink m_geoWorld;
    const GeoMaterial *m_air;
    std::map<std::string, std::vector<TreeTop>> m_treeTops;
    std::set<std::string> m_used;
    std::vector<GeoIntrusivePtr<GeoPhysVol>> m_temporary;
    G4VPhysicalVolume *m_world = nullptr;
    // Athena keeps one builder and one assembly factory in Geo2G4Svc for the whole job. Destroying
    // the factory frees one Geant4 placement twice (Geo2G4AssemblyVolume destructor), so it is
    // never destroyed and the end of the process releases it, as for the volumes that Geant4 owns.
    Geo2G4AssemblyFactory *m_assemblyFactory = new Geo2G4AssemblyFactory();
    ExtParameterisedVolumeBuilder m_builder{"Extended_Parameterised_Volume_Builder",
                                            m_assemblyFactory};
};

} // namespace

G4VPhysicalVolume *buildAtlasWorld(const PVConstLink &geoWorld) {
    // G4AtlasDetectorConstructionTool: the configuration tools run before the world is built, and
    // the name notifiers stay installed while it is built.
    defineAthenaMaterials();
    static LogicalVolumeNamer logicalNamer;
    static PhysicalVolumeNamer physicalNamer;
    G4LogicalVolumeStore::GetInstance()->SetNotifier(&logicalNamer);
    G4PhysicalVolumeStore::GetInstance()->SetNotifier(&physicalNamer);
    // The builder holds the GeoModel envelopes and the builder state until the process ends.
    static auto *const builder = new WorldBuilder(geoWorld);
    return builder->buildWorld(referenceWorld());
}

} // namespace lorentzet::geometry
