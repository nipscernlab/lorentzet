// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// Replacement for the Athena header of the same name: the exception of the LAr identifier helpers,
// which the LAr sensitive detector catches for fields that make no cell.
#ifndef LORENTZET_COMPAT_LARID_EXCEPTION_H
#define LORENTZET_COMPAT_LARID_EXCEPTION_H

#include <string>
#include <utility>

class LArID_Exception {
  public:
    LArID_Exception(std::string message, int code) : m_message(std::move(message)), m_code(code) {}
    int code() const {
        return m_code;
    }
    explicit operator std::string() const {
        return m_message;
    }

  private:
    std::string m_message;
    int m_code;
};

#endif
