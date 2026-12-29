// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the vector of hits that owns them, as
// LArHitContainer derives from it. It keeps the part of the interface that the LAr code uses; the
// Athena version also logs through the message service and supports other ownership policies.
#ifndef LORENTZET_COMPAT_ATHENAHITSVECTOR_H
#define LORENTZET_COMPAT_ATHENAHITSVECTOR_H

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

template <typename T> class AthenaHitsVector {
  public:
    using size_type = std::size_t;

    // Iterates over the hits as const pointers, as the Athena const_iterator does.
    class const_iterator {
      public:
        explicit const_iterator(typename std::vector<std::unique_ptr<T>>::const_iterator position)
            : m_position(position) {}
        const T *operator*() const {
            return m_position->get();
        }
        const_iterator &operator++() {
            ++m_position;
            return *this;
        }
        bool operator==(const const_iterator &other) const = default;

      private:
        typename std::vector<std::unique_ptr<T>>::const_iterator m_position;
    };

    explicit AthenaHitsVector(std::string collectionName = "DefaultCollectionName")
        : m_name(std::move(collectionName)) {}
    virtual ~AthenaHitsVector() = default;
    AthenaHitsVector(const AthenaHitsVector &) = delete;
    AthenaHitsVector &operator=(const AthenaHitsVector &) = delete;

    void push_back(std::unique_ptr<T> hit) {
        m_hits.push_back(std::move(hit));
    }
    // Takes ownership of the hit, as the Athena vector does.
    void push_back(T *hit) {
        m_hits.emplace_back(hit);
    }
    void Clear() {
        m_hits.clear();
    }
    void clear() {
        m_hits.clear();
    }
    void reserve(size_type size) {
        m_hits.reserve(size);
    }
    void setName(const std::string &name) {
        m_name = name;
    }
    size_type size() const {
        return m_hits.size();
    }
    int Size() const {
        return static_cast<int>(size());
    }
    const T *At(size_type index) const {
        return m_hits.at(index).get();
    }
    const_iterator begin() const {
        return const_iterator(m_hits.begin());
    }
    const_iterator end() const {
        return const_iterator(m_hits.end());
    }
    const std::string &Name() const {
        return m_name;
    }

  private:
    std::string m_name;
    std::vector<std::unique_ptr<T>> m_hits;
};

#endif
