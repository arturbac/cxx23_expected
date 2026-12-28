// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <concepts>

namespace cxx23::concepts
  {
///\brief `left == right` gives a value convertible to bool
///\details Only the comparison that the operator makes: std::equality_comparable_with also compares each type with
/// itself and comes back to the same operator.
template<typename T, typename U>
concept equal_as_bool = requires(T const & left, U const & right) {
  { left == right } -> std::convertible_to<bool>;
};
  }  // namespace cxx23::concepts
