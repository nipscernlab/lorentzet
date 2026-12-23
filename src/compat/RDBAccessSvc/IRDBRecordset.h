// Replacement for the Athena header of the same name: the rows of a table of the geometry
// database (RDBAccessSvc/IRDBAccessSvc.h).
#ifndef LORENTZET_COMPAT_IRDBRECORDSET_H
#define LORENTZET_COMPAT_IRDBRECORDSET_H

#include <memory>
#include <vector>

#include "RDBAccessSvc/IRDBRecord.h"

class IRDBRecordset {
  public:
    explicit IRDBRecordset(std::vector<IRDBRecord> rows) : m_rows(std::move(rows)) {}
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
