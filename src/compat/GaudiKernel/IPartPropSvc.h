// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name, with the service of PartPropSvc in Gaudi: the
// HepPDT particle data table read from PDGTABLE.MeV, the table that the simulation of the
// reference reads from the share directory of AthenaExternals, found through DATAPATH. A service
// handle to PartPropSvc reaches it through instance().
#ifndef LORENTZET_COMPAT_IPARTPROPSVC_H
#define LORENTZET_COMPAT_IPARTPROPSVC_H

#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

#include "HepPDT/ParticleDataTable.hh"
#include "HepPDT/TableBuilder.hh"
#include "PathResolver/PathResolver.h"

class IPartPropSvc {
  public:
    IPartPropSvc() {
        const std::string path = PathResolver::find_file("PDGTABLE.MeV", "DATAPATH");
        std::ifstream table(path);
        if (path.empty() || !table) {
            throw std::runtime_error("PartPropSvc: cannot read PDGTABLE.MeV from DATAPATH");
        }
        m_table = std::make_unique<HepPDT::ParticleDataTable>("PDGTABLE.MeV");
        HepPDT::TableBuilder builder(*m_table);
        if (!HepPDT::addPDGParticles(table, builder)) {
            throw std::runtime_error("PartPropSvc: cannot parse " + path);
        }
    }
    virtual ~IPartPropSvc() = default;
    IPartPropSvc(const IPartPropSvc &) = delete;
    IPartPropSvc &operator=(const IPartPropSvc &) = delete;
    IPartPropSvc(IPartPropSvc &&) = delete;
    IPartPropSvc &operator=(IPartPropSvc &&) = delete;

    HepPDT::ParticleDataTable *PDT() {
        return m_table.get();
    }

    static const IPartPropSvc *instance() {
        static const IPartPropSvc service;
        return &service;
    }

  private:
    std::unique_ptr<HepPDT::ParticleDataTable> m_table;
};

#endif
