// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the tag and node of a subsystem in the
// geometry database. lorentzet knows only those of the LAr, as scripts/export_lar_tables.sh
// recorded them from the reference.
#ifndef LORENTZET_COMPAT_DECODEVERSIONKEY_H
#define LORENTZET_COMPAT_DECODEVERSIONKEY_H

#include <string>

class IGeoModelSvc;

class DecodeVersionKey {
  public:
    DecodeVersionKey(const IGeoModelSvc *geoModel, const std::string &node);
    const std::string &tag() const {
        return m_tag;
    }
    const std::string &node() const {
        return m_node;
    }

  private:
    std::string m_tag;
    std::string m_node;
};

#endif
