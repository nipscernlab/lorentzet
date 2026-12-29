// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The LAr high voltage managers, as far as the LAr calculators name them. The reference runs with
// the high voltage of the conditions database off in all four calculators (EMBHVEnable,
// EMECHVEnable, HECHVEnable and FCALHVEnable are false), so those code paths never run and
// lorentzet does not provide the managers: the detector store does not find them
// (StoreGate/StoreGateSvc.h). These declarations let the calculators compile unchanged; every
// member throws, as reaching one would mean the reference configuration changed.
#ifndef LORENTZET_COMPAT_HIGHVOLTAGESTUBS_H
#define LORENTZET_COMPAT_HIGHVOLTAGESTUBS_H

#include <cstdint>
#include <stdexcept>

namespace lorentzet::athena {
[[noreturn]] inline void highVoltageNotProvided() {
    throw std::logic_error("the LAr high voltage of the conditions database is not part of "
                           "lorentzet (it is off in the reference)");
}
} // namespace lorentzet::athena

class EMBHVElectrode {};
class EMECHVElectrode {
  public:
    double getPhi() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};
class HECHVSubgap {};
class FCALHVLine {};

class EMBHVModule {
  public:
    const EMBHVElectrode &getElectrode(unsigned int /*index*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class EMBHVManager {
  public:
    class EMBHVData {
      public:
        double voltage(const EMBHVElectrode & /*electrode*/, int /*gap*/) const {
            lorentzet::athena::highVoltageNotProvided();
        }
    };
    EMBHVData getDataSim() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMBHVModule &getHVModule(unsigned int /*side*/, unsigned int /*eta*/,
                                   unsigned int /*phi*/, unsigned int /*sector*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class EMECHVModule {
  public:
    enum IOType : std::uint8_t { OUTER = 0, INNER = 1 };
    unsigned int getNumElectrodes() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVElectrode &getElectrode(unsigned int /*index*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class EMECHVBinning {
  public:
    unsigned int getNumDivisions() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    double binCenter(unsigned int /*index*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class EMECHVDescriptor {
  public:
    const EMECHVBinning &getEtaBinning() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVBinning &getPhiBinning() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVBinning &getSectorBinning() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class EMECHVManager {
  public:
    class EMECHVData {
      public:
        double voltage(const EMECHVElectrode & /*electrode*/, int /*gap*/) const {
            lorentzet::athena::highVoltageNotProvided();
        }
    };
    EMECHVData getDataSim() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVDescriptor &getDescriptor() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int beginSideIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int endSideIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int beginEtaIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int endEtaIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int beginPhiIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int endPhiIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int beginSectorIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    unsigned int endSectorIndex() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVModule &getHVModule(unsigned int /*side*/, unsigned int /*eta*/,
                                    unsigned int /*phi*/, unsigned int /*sector*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class HECHVManager {
  public:
    class HECHVData {
      public:
        double voltage(const HECHVSubgap & /*subgap*/) const {
            lorentzet::athena::highVoltageNotProvided();
        }
    };
    HECHVData getDataSim() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class FCALHVManager {
  public:
    class FCALHVData {
      public:
        double voltage(const FCALHVLine & /*line*/) const {
            lorentzet::athena::highVoltageNotProvided();
        }
        bool hvOn(const FCALHVLine & /*line*/) const {
            lorentzet::athena::highVoltageNotProvided();
        }
    };
    FCALHVData getDataSim() const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

class LArHVManager {
  public:
    const EMBHVManager &getEMBHVManager() const {
        lorentzet::athena::highVoltageNotProvided();
    }
    const EMECHVManager &getEMECHVManager(EMECHVModule::IOType /*type*/) const {
        lorentzet::athena::highVoltageNotProvided();
    }
};

#endif
