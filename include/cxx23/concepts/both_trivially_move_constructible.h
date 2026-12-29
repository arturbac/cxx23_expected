// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief the move constructor of expected<T, E> is trivial: T (or cv void) and E move trivially
///\details the value is stored without const, so a defaulted move moves it; for a const T it must also move trivially
/// without const, or T and E copy trivially, and then the defaulted move is deleted and the trivial copy moves.
/// A difference from the standard: a T with a trivial copy and a move that is not trivial and an E with a trivial
/// move and a copy that is not trivial move trivially by the standard, but not here
template<typename T, typename E>
concept both_trivially_move_constructible = requires {
  requires std::is_void_v<T> or std::is_trivially_move_constructible_v<T>;
  requires std::is_trivially_move_constructible_v<E>;
  requires std::is_void_v<T> or std::is_trivially_move_constructible_v<std::remove_cv_t<T>>
             or (std::is_trivially_copy_constructible_v<T> and std::is_trivially_copy_constructible_v<E>);
};
  }  // namespace cxx23::concepts
