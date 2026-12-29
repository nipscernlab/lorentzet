// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name, for the Athena files in third_party/athena.
// Athena sends these messages to the Gaudi message service; outside Athena they go to standard
// output through PortableMsgStream, the stream that Athena itself provides for builds without
// Gaudi (GeoSpecialShapes/PortableMsgStream). The default threshold is INFO, as in Athena.
#ifndef LORENTZET_COMPAT_ATHMESSAGING_H
#define LORENTZET_COMPAT_ATHMESSAGING_H

#include <cstddef>
#include <map>
#include <memory>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "CxxUtils/AthUnlikelyMacros.h"
#include "PortableMsgStream/PortableMsgStream.h"

// A class, not an alias, because Athena headers declare "class MsgStream;".
class MsgStream : public PortableMsgStream {
  public:
    using PortableMsgStream::PortableMsgStream;
    // Makes the stream operators of PortableMsgStream better matches than the free operators that
    // Athena defines for MsgStream (IdentifierHash.icc), which would make "log << MSG::DEBUG"
    // ambiguous.
    using PortableMsgStream::operator<<;
};

// Gaudi streams take the manipulators of std::ostream, as the Athena code does with std::endl; the
// template operator of PortableMsgStream cannot deduce an overloaded function, so this one does.
inline PortableMsgStream &operator<<(PortableMsgStream &stream,
                                     std::ostream &(*manipulator)(std::ostream &)) {
    std::ostringstream text;
    text << manipulator;
    return stream << text.str();
}

// Gaudi prints standard containers in messages (GaudiKernel/SerializeSTL.h), as the Athena code
// does in debug output.
template <typename T>
PortableMsgStream &operator<<(PortableMsgStream &stream, const std::vector<T> &values) {
    std::ostringstream text;
    text << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        text << (i == 0 ? "" : ", ") << values[i];
    }
    text << ']';
    return stream << text.str();
}
template <typename K, typename V>
PortableMsgStream &operator<<(PortableMsgStream &stream, const std::map<K, V> &values) {
    stream << "{";
    bool first = true;
    for (const auto &[key, value] : values) {
        std::ostringstream text;
        text << (first ? "" : ", ") << key << ": ";
        stream << text.str() << value;
        first = false;
    }
    return stream << "}";
}

class IMessageSvc;

class AthMessaging {
  public:
    explicit AthMessaging(const std::string &name)
        : m_stream(std::make_unique<MsgStream>(name + " ")) {}
    // Athena components may pass the message service, which lorentzet does not have.
    AthMessaging(IMessageSvc * /*service*/, const std::string &name) : AthMessaging(name) {}

    static bool msgLvl(MSG::Level level) {
        return level >= MSG::INFO;
    }

    static bool msgLevel(MSG::Level level) {
        return msgLvl(level);
    }

    // The threshold is INFO throughout; Gaudi lets a component set its own, which is ignored.
    static MSG::Level msgLevel() {
        return MSG::INFO;
    }
    void setLevel(MSG::Level /*level*/) {}

    MsgStream &msg() const {
        return *m_stream;
    }

    PortableMsgStream &msg(MSG::Level level) const {
        return *m_stream << level;
    }

  private:
    std::unique_ptr<MsgStream> m_stream;
};

// x is a chain of stream insertions, as in the Athena macros, so it cannot be parenthesised.
// NOLINTBEGIN(bugprone-macro-parentheses)
#define ATH_MSG_LVL(level, x)                                                                      \
    do {                                                                                           \
        if (msgLvl(level)) {                                                                       \
            msg(level) << x << endmsg;                                                             \
        }                                                                                          \
    } while (false)
// NOLINTEND(bugprone-macro-parentheses)
#define ATH_MSG_VERBOSE(x) ATH_MSG_LVL(MSG::VERBOSE, x)
#define ATH_MSG_DEBUG(x) ATH_MSG_LVL(MSG::DEBUG, x)
#define ATH_MSG_INFO(x) ATH_MSG_LVL(MSG::INFO, x)
#define ATH_MSG_WARNING(x) ATH_MSG_LVL(MSG::WARNING, x)
#define ATH_MSG_ERROR(x) ATH_MSG_LVL(MSG::ERROR, x)
#define ATH_MSG_FATAL(x) ATH_MSG_LVL(MSG::FATAL, x)

#endif
