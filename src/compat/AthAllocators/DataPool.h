// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name. In Athena a DataPool hands out objects from
// an arena that lives across events. The generator converter of lorentzet runs in the mode in which
// it allocates its objects with new (McEventCollectionCnv_p6::setPileup), so the pool here only has
// to compile: it owns what it hands out and deletes it with itself.
#ifndef LORENTZET_COMPAT_DATAPOOL_H
#define LORENTZET_COMPAT_DATAPOOL_H

#include <cstddef>
#include <memory>
#include <vector>

template <typename T, typename Clear = void> class DataPool {
  public:
    void prepareToAdd(std::size_t size) {
        m_elements.reserve(m_elements.size() + size);
    }
    T *nextElementPtr() {
        m_elements.push_back(std::make_unique<T>());
        return m_elements.back().get();
    }

  private:
    std::vector<std::unique_ptr<T>> m_elements;
};

#endif
