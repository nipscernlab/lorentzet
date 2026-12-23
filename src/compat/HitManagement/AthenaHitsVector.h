// Replacement for the Athena header of the same name. AthenaHitsVector is the container of old
// hits files, which TileHitVector.h names in a typedef that lorentzet does not use.
#ifndef LORENTZET_COMPAT_ATHENAHITSVECTOR_H
#define LORENTZET_COMPAT_ATHENAHITSVECTOR_H

template <typename T> class AthenaHitsVector {};

#endif
