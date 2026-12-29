// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <cxx23/concepts/is_unexpected.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> takes an assignment of a value U: U is not the same expected and not an unexpected, T
/// constructs from U and assigns from it, and the construction or the move of T or E does not throw
///\details the first two requirements end the check before the questions about T, which could ask about the same
/// expected again
template<typename T, typename E, typename U>
concept expected_value_assign = requires {
  requires not std::is_same_v<expected<T, E>, std::remove_cvref_t<U>>;
  requires not is_unexpected<std::remove_cvref_t<U>>;
  requires std::is_constructible_v<T, U>;
  requires std::is_assignable_v<T &, U>;
  requires std::is_nothrow_constructible_v<T, U> or std::is_nothrow_move_constructible_v<T>
             or std::is_nothrow_move_constructible_v<E>;
};
  }  // namespace cxx23::concepts
