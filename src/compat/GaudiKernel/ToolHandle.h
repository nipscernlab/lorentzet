// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Gaudi header of the same name. In Athena a handle reaches the tools that the
// job configuration attaches to a property; in lorentzet the tools are made by lorentzet, which
// passes them to the property with lorentzet::athena::configure before it makes the tool that holds
// the handle, as a std::vector of pointers to the interface.
#ifndef LORENTZET_COMPAT_TOOLHANDLE_H
#define LORENTZET_COMPAT_TOOLHANDLE_H

#include <any>
#include <initializer_list>
#include <ostream>
#include <string>
#include <vector>

#include "AthenaBaseComps/AthService.h"

template <typename T> class ToolHandle {
  public:
    explicit ToolHandle(T *tool = nullptr) : m_tool(tool) {}
    // A handle declared by its type and name, as an empty string declares no tool; lorentzet
    // assigns the tool afterwards.
    explicit ToolHandle(const std::string & /*typeAndName*/) : m_tool(nullptr) {}
    // A handle declared as a member takes the tool configured for its property, a pointer to the
    // interface.
    template <typename Owner>
    ToolHandle(Owner * /*owner*/, const std::string &property, const std::string & /*type*/,
               const std::string & /*doc*/ = "")
        : m_tool(nullptr) {
        const auto &configured = lorentzet::athena::configuredProperties();
        const auto found = configured.find(property);
        if (found != configured.end()) {
            m_tool = std::any_cast<T *>(found->second);
        }
    }
    T *get() const {
        return m_tool;
    }
    T *operator->() const {
        return m_tool;
    }
    T &operator*() const {
        return *m_tool;
    }
    explicit operator bool() const {
        return m_tool != nullptr;
    }
    bool empty() const {
        return m_tool == nullptr;
    }
    StatusCode retrieve() const {
        return m_tool != nullptr ? StatusCode::SUCCESS : StatusCode::FAILURE;
    }
    std::string typeAndName() const {
        return m_tool != nullptr ? m_tool->name() : std::string();
    }
    std::string name() const {
        return typeAndName();
    }

  private:
    T *m_tool;
};

// A handle prints the name of its tool, as in Gaudi.
template <typename T> std::ostream &operator<<(std::ostream &out, const ToolHandle<T> &handle) {
    return out << handle.typeAndName();
}

template <typename T> class ToolHandleArray {
  public:
    using iterator = typename std::vector<ToolHandle<T>>::const_iterator;

    // The old form, a member declared later with declareProperty.
    template <typename Owner> explicit ToolHandleArray(Owner * /*owner*/) {}
    template <typename Owner>
    ToolHandleArray(Owner * /*owner*/, const std::string &property,
                    std::initializer_list<std::string> /*defaults*/,
                    const std::string & /*doc*/ = "") {
        const auto &configured = lorentzet::athena::configuredProperties();
        const auto found = configured.find(property);
        if (found != configured.end()) {
            assign(found->second);
        }
    }

    // Takes the tools configured for the property, a std::vector of pointers to the interface.
    void assign(const std::any &tools) {
        m_tools.clear();
        for (T *tool : std::any_cast<std::vector<T *>>(tools)) {
            m_tools.emplace_back(tool);
        }
    }

    StatusCode retrieve() const {
        return StatusCode::SUCCESS;
    }
    bool empty() const {
        return m_tools.empty();
    }
    std::size_t size() const {
        return m_tools.size();
    }
    const ToolHandle<T> &operator[](std::size_t index) const {
        return m_tools.at(index);
    }
    iterator begin() const {
        return m_tools.begin();
    }
    iterator end() const {
        return m_tools.end();
    }

  private:
    std::vector<ToolHandle<T>> m_tools;
};

#endif
