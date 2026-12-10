
#pragma once

#include "s100_card.hpp"

#include <string_view>

namespace altair::s100 {

class BusMaster {
public:
    virtual ~BusMaster() = default;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
};

} // namespace altair::s100
