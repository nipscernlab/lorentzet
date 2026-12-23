// Replacement for the Athena header of the same name: the GeoModel service, from which the Tile
// calculator reads the U-shape of TileDetectorTool.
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
};

#endif
