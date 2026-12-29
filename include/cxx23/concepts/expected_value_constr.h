// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <cxx23/concepts/is_expected.h>
#include <cxx23/concepts/is_unexpected.h>
#include <concepts>
#include <type_traits>
#include <utility>

namespace cxx23::concepts
  {
///\brief expected<T, E> constructs its value from U: U is not a tag of expected, the same expected or an
/// unexpected, and for T bool, also const, not an expected
template<typename T, typename E, typename U>
concept expected_value_constr = requires {
  requires not std::same_as<std::remove_cvref_t<U>, std::in_place_t>;
  requires not std::same_as<std::remove_cvref_t<U>, unexpect_t>;
  requires not std::same_as<expected<T, E>, std::remove_cvref_t<U>>;
  requires std::is_constructible_v<T, U>;
  requires not is_unexpected<std::remove_cvref_t<U>>;
  requires not std::same_as<bool, std::remove_cv_t<T>> or not is_expected<std::remove_cvref_t<U>>;
};
  }  // namespace cxx23::concepts
