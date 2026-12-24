// Replacement for the Athena header of the same name, for the calculators of Athena that are Athena
// services (TileGeoG4SDCalc and the LAr calculators). Outside Athena they are plain objects: a
// property takes the value configured with lorentzet::athena::configure(), as the Athena
// configuration sets it, or the default it declares; a service handle reaches the service that
// lorentzet declared under its name (lorentzet::athena::declareService), or the lorentzet
// replacement of that service.
#ifndef LORENTZET_COMPAT_ATHSERVICE_H
#define LORENTZET_COMPAT_ATHSERVICE_H

#include <any>
#include <cstdint>
#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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
    bool operator==(const StatusCode &other) const = default;
    void ignore() const {}

  private:
    Code m_code;
};

#define ATH_CHECK(expression)                                                                      \
    do {                                                                                           \
        if ((expression).isFailure()) {                                                            \
            return StatusCode::FAILURE;                                                            \
        }                                                                                          \
    } while (false)

// Gaudi's exception, thrown by the Athena code on a configuration it does not accept.
class GaudiException : public std::runtime_error {
  public:
    GaudiException(const std::string &message, const std::string &tag, StatusCode /*code*/)
        : std::runtime_error(tag + ": " + message) {}
};

namespace lorentzet::athena {
// The configured properties, by name, as the job options of Athena hold them.
inline std::map<std::string, std::any> &configuredProperties() {
    static std::map<std::string, std::any> properties;
    return properties;
}

// Sets a property before the component that declares it is made. The value must have the type
// of the property.
template <typename T> void configure(const std::string &name, T value) {
    configuredProperties()[name] = std::move(value);
}

// Forgets the configured properties, before the next component is configured.
inline void clearConfiguration() {
    configuredProperties().clear();
}

// The update handlers of the configured properties that declare one, waiting for the component to
// be complete. Gaudi calls a handler when the job options set the property, after the component is
// made and before it is initialised; invokeUpdateHandlers does it at that point.
inline std::vector<std::function<void()>> &pendingUpdateHandlers() {
    static std::vector<std::function<void()>> handlers;
    return handlers;
}

inline void invokeUpdateHandlers() {
    std::vector<std::function<void()>> handlers;
    handlers.swap(pendingUpdateHandlers());
    for (const auto &handler : handlers) {
        handler();
    }
}
} // namespace lorentzet::athena

namespace Gaudi {
namespace Details {
class PropertyBase {
  public:
    virtual ~PropertyBase() = default;
};
} // namespace Details

// A property: the configured value if there is one, the declared default otherwise.
template <typename T> class Property : public Details::PropertyBase {
  public:
    template <typename Owner>
    Property(Owner * /*owner*/, const std::string &name, T value, const std::string & /*doc*/ = "")
        : m_value(std::move(value)), m_configured(read(name, m_value)) {}
    template <typename Owner>
    Property(Owner *owner, const std::string &name, T value,
             void (Owner::*handler)(Details::PropertyBase &), const std::string & /*doc*/ = "")
        : m_value(std::move(value)), m_configured(read(name, m_value)) {
        if (m_configured) {
            lorentzet::athena::pendingUpdateHandlers().emplace_back(
                [owner, handler, this] { (owner->*handler)(*this); });
        }
    }
    Property(const Property &) = delete;
    Property &operator=(const Property &) = delete;
    // The Athena code may set a property in its own initialisation, as Gaudi allows.
    Property &operator=(const T &value) {
        m_value = value;
        return *this;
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
    bool empty() const
        requires requires(const T &value) { value.empty(); }
    {
        return m_value.empty();
    }

  private:
    static bool read(const std::string &name, T &value) {
        const auto &configured = lorentzet::athena::configuredProperties();
        const auto found = configured.find(name);
        if (found == configured.end()) {
            return false;
        }
        value = std::any_cast<T>(found->second);
        return true;
    }

    T m_value;
    bool m_configured;
};
} // namespace Gaudi

// Gaudi lets a property stand for its value in an addition, as the Athena code does with strings.
template <typename T, typename U>
auto operator+(const Gaudi::Property<T> &property, const U &other)
    -> decltype(property.value() + other) {
    return property.value() + other;
}
template <typename T, typename U>
auto operator+(const U &other, const Gaudi::Property<T> &property)
    -> decltype(other + property.value()) {
    return other + property.value();
}

using BooleanProperty = Gaudi::Property<bool>;
using IntegerProperty = Gaudi::Property<int>;
using UnsignedIntegerProperty = Gaudi::Property<unsigned int>;
using DoubleProperty = Gaudi::Property<double>;
using StringProperty = Gaudi::Property<std::string>;

// A handle to a service. Its name is the configured value of its property, or the default type it
// declares, as in Athena.
template <typename T> class ServiceHandle {
  public:
    template <typename Owner>
    ServiceHandle(Owner * /*owner*/, const std::string &property, const std::string &type)
        : m_name(configuredName(property, type)) {}
    ServiceHandle(const std::string &type, const std::string & /*parent*/) : m_name(type) {}
    StatusCode retrieve() const {
        return get() != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
    T *get() const {
        return lorentzet::athena::findService<T>(m_name);
    }
    T *operator->() const {
        return get();
    }
    T &operator*() const {
        return *get();
    }

  private:
    static std::string configuredName(const std::string &property, const std::string &type) {
        const auto &configured = lorentzet::athena::configuredProperties();
        const auto found = configured.find(property);
        return found == configured.end() ? type : std::any_cast<std::string>(found->second);
    }

    std::string m_name;
};

class AthService : public AthMessaging {
  public:
    AthService(const std::string &name, ISvcLocator * /*locator*/) : AthMessaging(name) {}
    virtual ~AthService() = default;
    virtual StatusCode initialize() {
        return StatusCode::SUCCESS;
    }
    virtual StatusCode finalize() {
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
