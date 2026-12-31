// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0
//
// The text tables that the export scripts write in inputs/.
#ifndef LORENTZET_ATHENA_INPUTTABLE_H
#define LORENTZET_ATHENA_INPUTTABLE_H

#include <sstream>
#include <string>

namespace lorentzet::athena {

// The text of the table `path`, which `script` writes. Each table ends with "# end N", N being the
// number of lines before it; a table that is cut short, or that lost lines, throws.
std::istringstream openInputTable(const std::string &path, const std::string &script);

} // namespace lorentzet::athena

#endif
