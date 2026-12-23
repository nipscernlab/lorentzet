// Replacement for the Athena header of the same name, for the Tile calculator of Athena
// (TileGeoG4SDCalc), which is an Athena service. Outside Athena it is a plain object: a property
// takes the value configured with lorentzet::athena::configure(), as the Athena configuration sets
// it, or the default it declares; its service handles reach the lorentzet replacements of the
// services it reads (StoreGateSvc, IGeoModelSvc).
#ifndef LORENTZET_COMPAT_ATHSERVICE_H
#define LORENTZET_COMPAT_ATHSERVICE_H

#include <any>
#include <cstdint>
#include <map>
#include <string>
#include <utility>

#include "AthenaBaseComps/AthMessaging.h"
#include "GaudiKernel/ISvcLocator.h"

class StatusCode {
  public:
    enum Code : std::uint8_t { SUCCESS, FAILURE };
    StatusCode(Code code = SUCCESS) : m_code(code) {}
    bool isSuccess() const {
        return m_code == SUCCESS;
    }
    bool isFailure() const {
        return m_code != SUCCESS;
    }

  private:
    Code m_code;
};

#define ATH_CHECK(expression)                                                                      \
    do {                                                                                           \
        if ((expression).isFailure()) {                                                            \
            return StatusCode::FAILURE;                                                            \
        }                                                                                          \
    } while (false)

namespace lorentzet::athena {
// The configured properties, by name, as the job options of Athena hold them.
inline std::map<std::string, std::any> &configuredProperties() {
    static std::map<std::string, std::any> properties;
    return properties;
}

// Sets a property before the component that declares it is made.
template <typename T> void configure(const std::string &name, T value) {
    configuredProperties()[name] = std::move(value);
}
} // namespace lorentzet::athena

namespace Gaudi {
// A property: the configured value if there is one, the declared default otherwise.
template <typename T> class Property {
  public:
    template <typename Owner>
    Property(Owner * /*owner*/, const std::string &name, T value, const std::string & /*doc*/ = "")
        : m_value(std::move(value)) {
        const auto &configured = lorentzet::athena::configuredProperties();
        const auto found = configured.find(name);
        if (found != configured.end()) {
            m_value = std::any_cast<T>(found->second);
        }
    }
    const T &value() const {
        return m_value;
    }
    operator const T &() const {
        return m_value;
    }
    const T *operator->() const {
        return &m_value;
    }
    template <typename Index> decltype(auto) operator[](Index index) const {
        return m_value[index];
    }

  private:
    T m_value;
};
} // namespace Gaudi

// A handle to a service: T::instance() is the lorentzet replacement of that service.
template <typename T> class ServiceHandle {
  public:
    template <typename Owner>
    ServiceHandle(Owner * /*owner*/, const std::string & /*name*/, const std::string & /*type*/) {}
    StatusCode retrieve() const {
        return T::instance() != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
    T *operator->() const {
        return T::instance();
    }
    T &operator*() const {
        return *T::instance();
    }
};

class AthService : public AthMessaging {
  public:
    AthService(const std::string &name, ISvcLocator * /*locator*/) : AthMessaging(name) {}
    virtual ~AthService() = default;
    virtual StatusCode initialize() {
        return StatusCode::SUCCESS;
    }
};

// Gaudi's extends<Base, Interfaces...>: the class derives from the base and the interfaces.
template <typename Base, typename... Interfaces> class extends : public Base, public Interfaces... {
  public:
    using base_class = extends;
    using Base::Base;
};

#endif
