// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the hit collections of the current event, by
// name. In Athena the event information of Geant4 holds it; lorentzet keeps one per event.
#ifndef LORENTZET_COMPAT_HITCOLLECTIONMAP_H
#define LORENTZET_COMPAT_HITCOLLECTIONMAP_H

#include <map>
#include <memory>
#include <string>
#include <utility>

class HitCollectionMap {
  public:
    template <typename T, typename... Args> T *Emplace(const std::string &name, Args &&...args) {
        auto collection = std::make_shared<T>(std::forward<Args>(args)...);
        T *pointer = collection.get();
        m_collections[name] = std::move(collection);
        return pointer;
    }

    template <typename T> T *Find(const std::string &name) const {
        const auto found = m_collections.find(name);
        return found == m_collections.end() ? nullptr : static_cast<T *>(found->second.get());
    }

    void Clear() {
        m_collections.clear();
    }

  private:
    std::map<std::string, std::shared_ptr<void>> m_collections;
};

#endif
