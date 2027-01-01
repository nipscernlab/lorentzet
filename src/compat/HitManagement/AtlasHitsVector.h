// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// Adapted from Athena 25.0.62, Copyright CERN for the benefit of the ATLAS collaboration
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the hit container of the simulation, with the
// interface of Athena 25.0.62 (HitManagement/AtlasHitsVector.h). Athena adds a debug message in the
// constructor and the StoreGate type registration, which have no use outside Athena.
#ifndef LORENTZET_COMPAT_ATLASHITSVECTOR_H
#define LORENTZET_COMPAT_ATLASHITSVECTOR_H

#include <string>
#include <utility>
#include <vector>

template <typename T> class AtlasHitsVector {
  public:
    using base_value_type = T;
    using CONT = std::vector<T>;
    using value_type = typename CONT::value_type;
    using pointer = typename CONT::pointer;
    using const_pointer = typename CONT::const_pointer;
    using iterator = typename CONT::iterator;
    using const_iterator = typename CONT::const_iterator;
    using reference = typename CONT::reference;
    using const_reference = typename CONT::const_reference;
    using size_type = typename CONT::size_type;
    using difference_type = typename CONT::difference_type;

    explicit AtlasHitsVector(const std::string &collectionName = "DefaultCollectionName",
                             const unsigned int mySize = 100)
        : m_name(collectionName) {
        m_hitvector.reserve(mySize);
    }
    virtual ~AtlasHitsVector() = default;
    AtlasHitsVector(const AtlasHitsVector &) = default;
    AtlasHitsVector(AtlasHitsVector &&) noexcept = default;
    AtlasHitsVector &operator=(const AtlasHitsVector &) = default;
    AtlasHitsVector &operator=(AtlasHitsVector &&) noexcept = default;

    void Clear() {
        m_hitvector.clear();
        std::vector<T>().swap(m_hitvector);
    }
    void Insert(const T &h) {
        m_hitvector.push_back(h);
    }
    void Insert(T &&h) {
        m_hitvector.push_back(std::move(h));
    }
    template <class... Args> void Emplace(Args &&...args) {
        m_hitvector.emplace_back(std::forward<Args>(args)...);
    }
    int Size() const {
        return static_cast<int>(size());
    }
    const std::string &Name() const {
        return m_name;
    }
    void setName(const std::string &name) {
        m_name = name;
    }
    const std::vector<T> &getVector() const {
        return m_hitvector;
    }
    bool empty() const {
        return m_hitvector.empty();
    }
    const_iterator begin() const {
        return m_hitvector.begin();
    }
    const_iterator end() const {
        return m_hitvector.end();
    }
    iterator begin() {
        return m_hitvector.begin();
    }
    iterator end() {
        return m_hitvector.end();
    }
    size_type size() const {
        return m_hitvector.size();
    }
    void push_back(const T &t) {
        m_hitvector.push_back(t);
    }
    T At(unsigned int pos) const {
        return m_hitvector.at(pos);
    }
    const T operator[](size_type n) const {
        return m_hitvector[n];
    }
    void clear() {
        Clear();
    }
    void reserve(size_type n) {
        m_hitvector.reserve(n);
    }
    void resize(size_type n) {
        m_hitvector.resize(n);
    }

  protected:
    std::string m_name;
    std::vector<T> m_hitvector;
};

#endif
