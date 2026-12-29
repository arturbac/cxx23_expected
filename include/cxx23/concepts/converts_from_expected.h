// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief T constructs or converts from expected<U, G> of some value category, const or not
///\details evaluated by the constructors of expected, where expected<U, G> is a complete type
template<typename T, typename U, typename G>
concept converts_from_expected
  = std::is_constructible_v<T, expected<U, G> &> or std::is_constructible_v<T, expected<U, G>>
    or std::is_constructible_v<T, expected<U, G> const &> or std::is_constructible_v<T, expected<U, G> const>
    or std::is_convertible_v<expected<U, G> &, T> or std::is_convertible_v<expected<U, G>, T>
    or std::is_convertible_v<expected<U, G> const &, T> or std::is_convertible_v<expected<U, G> const, T>;
  }  // namespace cxx23::concepts
