// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name, without the track record collections that the
// entry layer tool fills: lorentzet does not write the track records at the calorimeter and muon
// system boundaries (docs/reproduce.md, D31), so registerTrackRecordCollection, the only method
// that takes them, is left out.
#ifndef LORENTZET_COMPAT_IENTRYLAYERTOOL_H
#define LORENTZET_COMPAT_IENTRYLAYERTOOL_H

#include "GaudiKernel/IAlgTool.h"
#include "ISF_Event/EntryLayer.h"

namespace ISF {

class ISFParticle;

class IEntryLayerTool : virtual public IAlgTool {
  public:
    virtual bool passesFilters(const ISFParticle &particle) = 0;
    virtual EntryLayer identifyEntryLayer(const ISFParticle &particle) = 0;
    virtual EntryLayer registerParticle(const ISFParticle &particle,
                                        EntryLayer layer = fUnsetEntryLayer) = 0;
    virtual void setupEvent() = 0;
};

} // namespace ISF

#endif
