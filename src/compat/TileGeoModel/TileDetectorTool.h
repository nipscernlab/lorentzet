// Replacement for the Athena header of the same name: the U-shape that TileDetectorTool reads from
// the geometry database, as scripts/export_tile_lookup.sh exported it.
#ifndef LORENTZET_COMPAT_TILEDETECTORTOOL_H
#define LORENTZET_COMPAT_TILEDETECTORTOOL_H

#include "GeoModelInterfaces/IGeoModelSvc.h"

class TileDetectorTool : public IGeoModelTool {
  public:
    explicit TileDetectorTool(int uShape) : m_uShape(uShape) {}
    int uShape() const {
        return m_uShape;
    }

  private:
    int m_uShape;
};

#endif
