// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name, for the calculators of Athena that are Athena
// services (TileGeoG4SDCalc and the LAr calculators). Outside Athena they are plain objects: a
// property takes the value configured with lorentzet::athena::configure(), as the Athena
// configuration sets it, or the default it declares; a service handle reaches the service that
// lorentzet declared under its name (lorentzet::athena::declareService), or the lorentzet
// replacement of that service.
#ifndef LORENTZET_COMPAT_ATHSERVICE_H
#define LORENTZET_COMPAT_ATHSERVICE_H

#include <any>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <ostream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "AthenaBaseComps/AthMessaging.h"
#include "GaudiKernel/ISvcLocator.h"

class StatusCode {
  public:
    // RECOVERABLE is a failure that the caller may recover from, as in Gaudi.
    enum Code : std::uint8_t { SUCCESS, FAILURE, RECOVERABLE };
    StatusCode(Code code = SUCCESS) : m_code(code) {}
    bool isSuccess() const {
        return m_code == SUCCESS;
    }
    bool isFailure() const {
        return m_code != SUCCESS;
    }
    bool isRecoverable() const {
        return m_code == RECOVERABLE;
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

// The older form of ATH_CHECK (AthenaKernel/errorcheck.h), which some Athena tools still use.
#define CHECK(expression) ATH_CHECK(expression)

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

// The configured properties that a component has declared so far.
inline std::set<std::string> &declaredProperties() {
    static std::set<std::string> names;
    return names;
}

// The value configured for the property that a component declares, or null.
inline const std::any *findConfigured(const std::string &name) {
    const auto &configured = configuredProperties();
    const auto found = configured.find(name);
    if (found == configured.end()) {
        return nullptr;
    }
    declaredProperties().insert(name);
    return &found->second;
}

// Forgets the configured properties, before the next component is configured. A name that no
// component declared is a mistake, which Gaudi refuses too.
inline void clearConfiguration() {
    for (const auto &[name, value] : configuredProperties()) {
        if (!declaredProperties().contains(name)) {
            throw std::logic_error("no component declares the configured property " + name);
        }
    }
    configuredProperties().clear();
    declaredProperties().clear();
}

// The numbers and strings that the components hold in their properties once they are made, by
// component and property, for lorentzet::simulation::reportSettings.
inline std::map<std::string, std::string> &propertyValues() {
    static std::map<std::string, std::string> values;
    return values;
}

template <typename T> bool writeProperty(std::ostream &out, const T &value) {
    if constexpr (std::is_same_v<T, bool>) {
        out << (value ? "True" : "False");
        return true;
    } else if constexpr (std::is_arithmetic_v<T> || std::is_same_v<T, std::string>) {
        out << value;
        return true;
    } else {
        return false;
    }
}

template <typename T> bool writeProperty(std::ostream &out, const std::vector<T> &values) {
    bool first = true;
    for (const T &value : values) {
        out << (first ? "" : " ");
        first = false;
        if (!writeProperty(out, value)) {
            return false;
        }
    }
    return true;
}

// `property` is the full name, with that of the component. Code of lorentzet that does the work of
// an Athena component calls it with the values it uses.
template <typename T> void recordValue(const std::string &property, const T &value) {
    std::ostringstream text;
    if (writeProperty(text, value)) {
        propertyValues()[property] = text.str();
    }
}

template <typename Owner, typename T>
void recordProperty(const Owner *owner, const std::string &property, const T &value) {
    if constexpr (requires { std::string(owner->name()); }) {
        recordValue(std::string(owner->name()) + "." + property, value);
    }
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
    Property(Owner *owner, const std::string &name, T value, const std::string & /*doc*/ = "")
        : m_value(std::move(value)), m_configured(read(name, m_value)) {
        lorentzet::athena::recordProperty(owner, name, m_value);
    }
    // A default that only constructs the value explicitly, as the 0 that declares an empty vector,
    // which Gaudi accepts.
    template <typename Owner, typename Default>
        requires(!std::is_convertible_v<Default, T> && std::is_constructible_v<T, Default>)
    Property(Owner *owner, const std::string &name, Default value, const std::string & /*doc*/ = "")
        : m_value(value), m_configured(read(name, m_value)) {
        lorentzet::athena::recordProperty(owner, name, m_value);
    }
    template <typename Owner>
    Property(Owner *owner, const std::string &name, T value,
             void (Owner::*handler)(Details::PropertyBase &), const std::string & /*doc*/ = "")
        : m_value(std::move(value)), m_configured(read(name, m_value)) {
        lorentzet::athena::recordProperty(owner, name, m_value);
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
    void setValue(const T &value) {
        m_value = value;
    }
    const T &value() const {
        return m_value;
    }
    // The owner may change the value in its own initialisation, as Gaudi allows.
    T &value() {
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
    // A property that holds a container iterates over it, as in Gaudi, and its owner may change the
    // elements in place.
    auto begin()
        requires requires(T &value) { value.begin(); }
    {
        return m_value.begin();
    }
    auto end()
        requires requires(T &value) { value.end(); }
    {
        return m_value.end();
    }
    auto begin() const
        requires requires(const T &value) { value.begin(); }
    {
        return m_value.begin();
    }
    auto end() const
        requires requires(const T &value) { value.end(); }
    {
        return m_value.end();
    }
    auto size() const
        requires requires(const T &value) { value.size(); }
    {
        return m_value.size();
    }
    bool empty() const
        requires requires(const T &value) { value.empty(); }
    {
        return m_value.empty();
    }

  private:
    static bool read(const std::string &name, T &value) {
        const std::any *configured = lorentzet::athena::findConfigured(name);
        if (configured == nullptr) {
            return false;
        }
        value = std::any_cast<T>(*configured);
        return true;
    }

    T m_value;
    bool m_configured;
};
} // namespace Gaudi

// Gaudi lets std::numeric_limits take a property for its value type, as the Athena code does in the
// default value of a property (numeric_limits<decltype(m_property)>). The standard allows this
// specialisation for a type of the program.
template <typename T>
class std::numeric_limits<Gaudi::Property<T>> // NOLINT(bugprone-std-namespace-modification)
    : public std::numeric_limits<T> {};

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

// Gaudi lets a property stand for its value in a comparison and in an output stream, as the Athena
// code does with strings. They are in the namespace of the property, where argument-dependent
// lookup finds them from templates declared before this header.
namespace Gaudi {
template <typename T, typename U>
    requires requires(const T &value, const U &other) { value == other; }
bool operator==(const Property<T> &property, const U &other) {
    return property.value() == other;
}
template <typename T> std::ostream &operator<<(std::ostream &stream, const Property<T> &property) {
    return stream << property.value();
}
} // namespace Gaudi

using BooleanProperty = Gaudi::Property<bool>;
using IntegerProperty = Gaudi::Property<int>;
using UnsignedIntegerProperty = Gaudi::Property<unsigned int>;
using DoubleProperty = Gaudi::Property<double>;
using StringProperty = Gaudi::Property<std::string>;
using IntegerArrayProperty = Gaudi::Property<std::vector<int>>;
using DoubleArrayProperty = Gaudi::Property<std::vector<double>>;
using StringArrayProperty = Gaudi::Property<std::vector<std::string>>;

// A handle to a service. Its name is the configured value of its property, or the default type it
// declares, as in Athena.
template <typename T> class ServiceHandle {
  public:
    template <typename Owner>
    ServiceHandle(Owner * /*owner*/, const std::string &property, const std::string &type)
        : m_name(configuredName(property, type)) {}
    template <typename Owner>
    ServiceHandle(Owner * /*owner*/, const std::string &property, const std::string &type,
                  const std::string & /*doc*/)
        : m_name(configuredName(property, type)) {}
    ServiceHandle(const std::string &type, const std::string & /*parent*/) : m_name(type) {}
    const std::string &typeAndName() const {
        return m_name;
    }
    const std::string &name() const {
        return m_name;
    }
    void setName(const std::string &name) {
        m_name = name;
    }
    bool empty() const {
        return m_name.empty();
    }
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
        const std::any *configured = lorentzet::athena::findConfigured(property);
        return configured == nullptr ? type : std::any_cast<std::string>(*configured);
    }

    std::string m_name;
};

template <typename T> std::ostream &operator<<(std::ostream &out, const ServiceHandle<T> &handle) {
    return out << handle.typeAndName();
}

namespace lorentzet::athena {
// The old form of Gaudi property declaration, declareProperty(name, member): the member takes the
// configured value, if there is one, when it is declared.
template <typename T> void declareConfigured(const std::string &name, T &member) {
    if (const std::any *configured = findConfigured(name)) {
        if constexpr (requires { member.assign(*configured); }) {
            member.assign(*configured);
        } else {
            member = std::any_cast<T>(*configured);
        }
    }
}
} // namespace lorentzet::athena

// The message service of a component: its output level is the threshold of AthMessaging.
class MessageService {
  public:
    static MSG::Level outputLevel(const std::string & /*name*/) {
        return AthMessaging::msgLevel();
    }
};

class AthService : public AthMessaging {
  public:
    AthService(const std::string &name, ISvcLocator * /*locator*/)
        : AthMessaging(name), m_name(name) {}
    virtual ~AthService() = default;
    virtual StatusCode initialize() {
        return StatusCode::SUCCESS;
    }
    virtual StatusCode finalize() {
        return StatusCode::SUCCESS;
    }
    const std::string &name() const {
        return m_name;
    }
    static MessageService *msgSvc() {
        static MessageService service;
        return &service;
    }
    template <typename T>
    void declareProperty(const std::string &property, T &member, const std::string & /*doc*/ = "") {
        lorentzet::athena::declareConfigured(property, member);
        lorentzet::athena::recordProperty(this, property, member);
    }

  private:
    std::string m_name;
};

// Gaudi's extends<Base, Interfaces...>: the class derives from the base and the interfaces.
template <typename Base, typename... Interfaces> class extends : public Base, public Interfaces... {
  public:
    using base_class = extends;
    using Base::Base;
};

#endif
