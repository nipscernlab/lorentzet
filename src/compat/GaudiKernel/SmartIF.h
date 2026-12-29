// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name, with the services that lorentzet makes in
// place of the Gaudi service manager. A service is found by its name and interface, as lorentzet
// declared it, or else through the lorentzet replacement of that interface (T::instance()).
#ifndef LORENTZET_COMPAT_SMARTIF_H
#define LORENTZET_COMPAT_SMARTIF_H

#include <map>
#include <string>
#include <type_traits>
#include <typeindex>
#include <utility>

namespace lorentzet::athena {

inline std::map<std::pair<std::string, std::type_index>, void *> &declaredServices() {
    static std::map<std::pair<std::string, std::type_index>, void *> services;
    return services;
}

// Declares a service under a name and an interface. An empty name declares the object that the
// detector store returns for that type.
template <typename T> void declareService(const std::string &name, T *service) {
    declaredServices()[{name, std::type_index(typeid(T))}] = static_cast<void *>(service);
}

template <typename T, typename = void> struct HasInstance : std::false_type {};
template <typename T>
struct HasInstance<T, std::void_t<decltype(T::instance())>> : std::true_type {};

template <typename T> T *findService(const std::string &name) {
    const auto found = declaredServices().find({name, std::type_index(typeid(T))});
    if (found != declaredServices().end()) {
        return static_cast<T *>(found->second);
    }
    if constexpr (HasInstance<T>::value) {
        // The replacements return const objects where Athena does; the callers keep them const.
        return const_cast<T *>(T::instance()); // NOLINT(cppcoreguidelines-pro-type-const-cast)
    } else {
        return nullptr;
    }
}

// What ISvcLocator::service returns: the name, resolved when it becomes a SmartIF.
struct ServiceName {
    std::string name;
};

} // namespace lorentzet::athena

template <typename T> class SmartIF {
  public:
    SmartIF() = default;
    SmartIF(const lorentzet::athena::ServiceName &service) // NOLINT(google-explicit-constructor)
        : m_service(lorentzet::athena::findService<T>(service.name)) {}
    operator T *() const { // NOLINT(google-explicit-constructor)
        return m_service;
    }
    T *operator->() const {
        return m_service;
    }
    T &operator*() const {
        return *m_service;
    }
    T *get() const {
        return m_service;
    }

  private:
    T *m_service = nullptr;
};

#endif
