// Copyright 2026 NIPS-CERN, Federal University of Juiz de Fora
// SPDX-License-Identifier: Apache-2.0

#include "lorentzet/athena/InputTable.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace lorentzet::athena {

std::istringstream openInputTable(const std::string &path, const std::string &script) {
    const std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("cannot open " + path + " (" + script + " writes it)");
    }
    std::ostringstream content;
    content << input.rdbuf();
    const std::string text = std::move(content).str();
    const auto lines = std::ranges::count(text, '\n');
    if (!text.ends_with("\n# end " + std::to_string(lines - 1) + "\n")) {
        throw std::runtime_error(path + " is not complete (" + script + " writes it again)");
    }
    return std::istringstream(text);
}

} // namespace lorentzet::athena
