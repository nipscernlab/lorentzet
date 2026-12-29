// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the vector of pointers that owns its
// elements, from which Athena containers such as McEventCollection derive. lorentzet keeps the part
// that the generator converters use. A DataVector owns its elements and deletes them, the default
// in Athena, unless it is cleared to a view of elements owned elsewhere (SG::VIEW_ELEMENTS). The
// Athena header brings <set> to the files that include it, and the converters rely on that.
#ifndef LORENTZET_COMPAT_DATAVECTOR_H
#define LORENTZET_COMPAT_DATAVECTOR_H

#include <cstddef>
#include <set>
#include <vector>

namespace SG {
enum OwnershipPolicy : unsigned char { OWN_ELEMENTS, VIEW_ELEMENTS };
} // namespace SG

template <typename T> class DataVector {
  public:
    using value_type = T *;
    using iterator = typename std::vector<T *>::iterator;
    using const_iterator = typename std::vector<T *>::const_iterator;
    using size_type = std::size_t;

    DataVector() = default;
    virtual ~DataVector() {
        clear();
    }
    DataVector(const DataVector &) = delete;
    DataVector &operator=(const DataVector &) = delete;
    DataVector(DataVector &&) = delete;
    DataVector &operator=(DataVector &&) = delete;

    void push_back(T *element) {
        m_elements.push_back(element);
    }
    void reserve(size_type size) {
        m_elements.reserve(size);
    }
    void clear() {
        if (m_policy == SG::OWN_ELEMENTS) {
            for (T *element : m_elements) {
                delete element;
            }
        }
        m_elements.clear();
    }
    void clear(SG::OwnershipPolicy policy) {
        clear();
        m_policy = policy;
    }
    size_type size() const {
        return m_elements.size();
    }
    bool empty() const {
        return m_elements.empty();
    }
    T *operator[](size_type index) const {
        return m_elements[index];
    }
    T *at(size_type index) const {
        return m_elements.at(index);
    }
    T *front() const {
        return m_elements.front();
    }
    T *back() const {
        return m_elements.back();
    }
    iterator begin() {
        return m_elements.begin();
    }
    iterator end() {
        return m_elements.end();
    }
    const_iterator begin() const {
        return m_elements.begin();
    }
    const_iterator end() const {
        return m_elements.end();
    }

  private:
    std::vector<T *> m_elements;
    SG::OwnershipPolicy m_policy = SG::OWN_ELEMENTS;
};

#endif
