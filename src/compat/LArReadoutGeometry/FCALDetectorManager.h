// Replacement for the Athena headers of the FCAL readout geometry. LArFCALCalculatorBase reads
// them only for the high voltage of the conditions database, which the reference does not use
// (LArHV/HighVoltageStubs.h); the tube map it uses is FCAL_ChannelMap, which lorentzet takes from
// Athena.
#ifndef LORENTZET_COMPAT_FCALDETECTORMANAGER_H
#define LORENTZET_COMPAT_FCALDETECTORMANAGER_H

#include <cstdint>

#include "LArHV/HighVoltageStubs.h"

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
    const FCALTile *getTile(int /*phi*/, int /*eta*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class FCALDetectorManager {
  public:
    const FCALModule *getFCAL(FCALModule::Module /*module*/, FCALModule::Endcap /*endcap*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const FCALHVManager &getHVManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

#endif
