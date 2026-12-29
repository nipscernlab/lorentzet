// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name, with the part of xAOD::EventInfo that the
// looper killer of the reference names when it is set to flag an error in the event (SetError). The
// reference leaves SetError false, and lorentzet has no event store to read the EventInfo from.
#ifndef LORENTZET_COMPAT_XAODEVENTINFO_EVENTINFO_H
#define LORENTZET_COMPAT_XAODEVENTINFO_EVENTINFO_H

namespace xAOD {
class EventInfo {
  public:
    enum EventFlagSubDet { Core };
    enum EventFlagErrorState { NotSet, Warning, Error };
    static bool updateErrorState(EventFlagSubDet /*subDet*/, EventFlagErrorState /*state*/) {
        return false;
    }
};
} // namespace xAOD

#endif
