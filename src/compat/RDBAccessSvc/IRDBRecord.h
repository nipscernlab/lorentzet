// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: a row of a table of the geometry database,
// with the columns that were exported (RDBAccessSvc/IRDBAccessSvc.h).
#ifndef LORENTZET_COMPAT_IRDBRECORD_H
#define LORENTZET_COMPAT_IRDBRECORD_H

#include <map>
#include <stdexcept>
#include <string>
#include <utility>

class IRDBRecord {
  public:
    explicit IRDBRecord(std::map<std::string, double> columns) : m_columns(std::move(columns)) {}
    double getDouble(const std::string &column) const {
        const auto found = m_columns.find(column);
        if (found == m_columns.end()) {
            throw std::runtime_error("geometry database: column " + column + " was not exported");
        }
        return found->second;
    }

  private:
    std::map<std::string, double> m_columns;
};

#endif
