//
// Created by andy on 6/5/2026.
//

#pragma once

#include <concepts>

template <std::integral I>
constexpr I ceildiv(const I x, const I y) noexcept {
    return x % y ? x / y + 1 : x / y;
}
