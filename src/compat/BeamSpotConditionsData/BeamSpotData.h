// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the beam spot that the vertex positioner of
// the simulation reads from the conditions. lorentzet sets it once, from the beam spot of the
// reference (docs/reproduce.md), with lorentzet::athena::setBeamSpot. The Athena header brings the
// conditions handles with it, and the positioner relies on that.
#ifndef LORENTZET_COMPAT_BEAMSPOTDATA_H
#define LORENTZET_COMPAT_BEAMSPOTDATA_H

#include <array>

#include "AthenaKernel/CLASS_DEF.h"
#include "GeoPrimitives/GeoPrimitives.h"
#include "StoreGate/ReadCondHandle.h"

namespace InDet {
class BeamSpotData {
  public:
    BeamSpotData() = default;
    BeamSpotData(const Amg::Vector3D &position, const std::array<float, 3> &sigma,
                 const std::array<float, 2> &tilt)
        : m_position(position), m_sigma(sigma), m_tilt(tilt) {}
    const Amg::Vector3D &beamPos() const {
        return m_position;
    }
    float beamSigma(int i) const {
        return m_sigma.at(i);
    }
    float beamTilt(int i) const {
        return m_tilt.at(i);
    }

  private:
    Amg::Vector3D m_position = Amg::Vector3D::Zero();
    std::array<float, 3> m_sigma{};
    std::array<float, 2> m_tilt{};
};
} // namespace InDet

namespace lorentzet::athena {
inline InDet::BeamSpotData &beamSpotStore() {
    static InDet::BeamSpotData beamSpot;
    return beamSpot;
}
inline void setBeamSpot(const InDet::BeamSpotData &beamSpot) {
    beamSpotStore() = beamSpot;
}
} // namespace lorentzet::athena

template <> struct SG::CondData<InDet::BeamSpotData> {
    static const InDet::BeamSpotData &get() {
        return lorentzet::athena::beamSpotStore();
    }
};

#endif
