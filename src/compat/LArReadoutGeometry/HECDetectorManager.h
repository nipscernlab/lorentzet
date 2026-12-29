// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the HEC longitudinal blocks that HECGeometry
// reads from HECDetectorManager, as scripts/export_lar_tables.sh exported them from the reference
// (lorentzet/athena/LArTables.h). The detector regions and cells serve only the high voltage of the
// conditions database, which the reference does not use (LArHV/HighVoltageStubs.h).
#ifndef LORENTZET_COMPAT_HECDETECTORMANAGER_H
#define LORENTZET_COMPAT_HECDETECTORMANAGER_H

#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "LArHV/HighVoltageStubs.h"

class HECRadialSegment {
  public:
    HECRadialSegment(double minVal, double maxVal) : m_minVal(minVal), m_maxVal(maxVal) {}
    double getMinVal() const {
        return m_minVal;
    }
    double getMaxVal() const {
        return m_maxVal;
    }

  private:
    double m_minVal;
    double m_maxVal;
};

class HECLongBlock {
  public:
    struct Dimensions {
        unsigned int blockNumber = 0;
        double depth = 0;
        double innerRadius = 0;
        double outerRadius = 0;
        double frontPlateThickness = 0;
    };
    HECLongBlock(const Dimensions &dimensions,
                 std::vector<std::optional<HECRadialSegment>> segments)
        : m_dimensions(dimensions), m_segments(std::move(segments)) {}
    unsigned int getBlockNumber() const {
        return m_dimensions.blockNumber;
    }
    double getDepth() const {
        return m_dimensions.depth;
    }
    double getInnerRadius() const {
        return m_dimensions.innerRadius;
    }
    double getOuterRadius() const {
        return m_dimensions.outerRadius;
    }
    double getFrontPlateThickness() const {
        return m_dimensions.frontPlateThickness;
    }
    unsigned int getNumRadialSegments() const {
        return static_cast<unsigned int>(m_segments.size());
    }
    // A segment that the block does not have is null, as in Athena.
    const HECRadialSegment *getRadialSegment(unsigned int index) const {
        const auto &segment = m_segments.at(index);
        return segment ? &*segment : nullptr;
    }

  private:
    Dimensions m_dimensions;
    std::vector<std::optional<HECRadialSegment>> m_segments;
};

class HECHVSubgap;

class HECCell {
  public:
    const HECHVSubgap &getSubgap(unsigned int /*index*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

using HECCellConstLink = const HECCell *;

class HECDetectorRegion {
  public:
    HECCellConstLink getHECCell(unsigned int /*eta*/, unsigned int /*phi*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class HECDetectorManager {
  public:
    explicit HECDetectorManager(std::vector<HECLongBlock> blocks) : m_blocks(std::move(blocks)) {}
    unsigned int getNumBlocks() const {
        return static_cast<unsigned int>(m_blocks.size());
    }
    const HECLongBlock *getBlock(unsigned int index) const {
        return &m_blocks.at(index);
    }
    const HECDetectorRegion *getDetectorRegion(unsigned int /*endcap*/, unsigned int /*sampling*/,
                                               unsigned int /*region*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const HECHVManager &getHVManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }

  private:
    std::vector<HECLongBlock> m_blocks;
};

#endif
