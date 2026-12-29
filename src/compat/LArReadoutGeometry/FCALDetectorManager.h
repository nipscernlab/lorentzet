// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena headers of the FCAL readout geometry. LArFCALCalculatorBase reads
// them only for the high voltage of the conditions database, which the reference does not use
// (LArHV/HighVoltageStubs.h); the tube map it uses is FCAL_ChannelMap, which lorentzet takes from
// Athena. The frozen showers of the reference (FCALFastSimDedicatedSD) read from them the absolute
// transform and the tube of each FCAL module, and the tube map:
// lorentzet::simulation::FastSimulation gives each module the values it reads from the Geant4
// volumes (lorentzet/geometry/FcalModules.h).
#ifndef LORENTZET_COMPAT_FCALDETECTORMANAGER_H
#define LORENTZET_COMPAT_FCALDETECTORMANAGER_H

#include <array>
#include <cstdint>
#include <numbers>
#include <optional>
#include <stdexcept>

#include "GeoModelKernel/GeoIntrusivePtr.h"
#include "GeoModelKernel/GeoTubs.h"
#include "GeoPrimitives/GeoPrimitives.h"
#include "GaudiKernel/SmartIF.h"
#include "LArHV/HighVoltageStubs.h"
#include "LArReadoutGeometry/FCAL_ChannelMap.h"

class FCALTube {
  public:
    double getXLocal() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    double getYLocal() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const FCALHVLine &getHVLine() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

using FCALTubeConstLink = const FCALTube *;

class FCALTile {
  public:
    unsigned int getNumTubes() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    FCALTubeConstLink getTube(unsigned int /*index*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class FCALModule {
  public:
    enum Module : std::uint8_t { FCAL1 = 1, FCAL2 = 2, FCAL3 = 3 };
    enum Endcap : std::uint8_t { NEG = 0, POS = 1 };

    // The volume of the module, as FCALFastSimDedicatedSD reads it:
    // getMaterialGeom()->getLogVol()->getShape() is the tube of the module.
    class Volume {
      public:
        explicit Volume(double rMin, double rMax, double zHalfLength)
            : m_tube(new GeoTubs(rMin, rMax, zHalfLength, 0., 2. * std::numbers::pi)) {}
        const Volume *getLogVol() const {
            return this;
        }
        const GeoShape *getShape() const {
            return m_tube.get();
        }

      private:
        GeoIntrusivePtr<GeoTubs> m_tube;
    };

    FCALModule(const Amg::Transform3D &transform, double rMin, double rMax, double zHalfLength)
        : m_transform(transform), m_volume(rMin, rMax, zHalfLength) {}

    // The transform from the frame of the module to the global frame.
    const Amg::Transform3D &getAbsoluteTransform() const {
        return m_transform;
    }
    const Volume *getMaterialGeom() const {
        return &m_volume;
    }
    const FCALTile *getTile(int /*phi*/, int /*eta*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }

  private:
    Amg::Transform3D m_transform;
    Volume m_volume;
};

class FCALDetectorManager {
  public:
    void setFCAL(FCALModule::Module module, FCALModule::Endcap endcap, const FCALModule &value) {
        m_modules.at(index(module, endcap)).emplace(value);
    }
    const FCALModule *getFCAL(FCALModule::Module module, FCALModule::Endcap endcap) const {
        const auto &value = m_modules.at(index(module, endcap));
        if (!value) {
            throw std::logic_error("FCAL module not given to the detector manager");
        }
        return &*value;
    }
    // The tube map that lorentzet declares in the detector store
    // (lorentzet::athena::loadLArTables).
    const FCAL_ChannelMap *getChannelMap() const {
        return lorentzet::athena::findService<FCAL_ChannelMap>("");
    }
    const FCALHVManager &getHVManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }

  private:
    static std::size_t index(FCALModule::Module module, FCALModule::Endcap endcap) {
        return 3 * static_cast<std::size_t>(endcap) + static_cast<std::size_t>(module) - 1;
    }

    std::array<std::optional<FCALModule>, 6> m_modules;
};

#endif
