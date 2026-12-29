// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the GeoModel service, from which the Tile
// calculator reads the U-shape of TileDetectorTool and the LAr calculators read the geometry tag.
#ifndef LORENTZET_COMPAT_IGEOMODELSVC_H
#define LORENTZET_COMPAT_IGEOMODELSVC_H

#include <string>

class IGeoModelTool {
  public:
    virtual ~IGeoModelTool() = default;
};

class IGeoModelSvc {
  public:
    static IGeoModelSvc *instance();
    const IGeoModelTool *getTool(const std::string &name) const;
    // The geometry tag of the reference, as the LAr tables were exported for it.
    const std::string &atlasVersion() const;
};

#endif
