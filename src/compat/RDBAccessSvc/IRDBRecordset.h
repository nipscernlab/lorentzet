// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the rows of a table of the geometry
// database (RDBAccessSvc/IRDBAccessSvc.h).
#ifndef LORENTZET_COMPAT_IRDBRECORDSET_H
#define LORENTZET_COMPAT_IRDBRECORDSET_H

#include <memory>
#include <vector>

#include "RDBAccessSvc/IRDBRecord.h"

class IRDBRecordset {
  public:
    // Iterates over the rows as pointers to records, as the Athena recordset does.
    class const_iterator {
      public:
        explicit const_iterator(std::vector<IRDBRecord>::const_iterator row) : m_row(row) {}
        const IRDBRecord *operator*() const {
            return &*m_row;
        }
        const_iterator &operator++() {
            ++m_row;
            return *this;
        }
        bool operator!=(const const_iterator &other) const {
            return m_row != other.m_row;
        }

      private:
        std::vector<IRDBRecord>::const_iterator m_row;
    };

    explicit IRDBRecordset(std::vector<IRDBRecord> rows) : m_rows(std::move(rows)) {}
    const_iterator begin() const {
        return const_iterator(m_rows.begin());
    }
    const_iterator end() const {
        return const_iterator(m_rows.end());
    }
    unsigned int size() const {
        return static_cast<unsigned int>(m_rows.size());
    }
    const IRDBRecord *operator[](unsigned int index) const {
        return &m_rows.at(index);
    }

  private:
    std::vector<IRDBRecord> m_rows;
};

using IRDBRecordset_ptr = std::shared_ptr<const IRDBRecordset>;

#endif
