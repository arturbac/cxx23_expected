// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> takes the copy assignment: T and E copy and copy assign, and the move of one of them does not
/// throw, so the assignment that changes the state keeps the strong guarantee
template<typename T, typename E>
concept expected_copy_assign = requires {
  requires std::is_copy_assignable_v<T> and std::is_copy_constructible_v<T>;
  requires std::is_copy_assignable_v<E> and std::is_copy_constructible_v<E>;
  requires std::is_nothrow_move_constructible_v<T> or std::is_nothrow_move_constructible_v<E>;
};
  }  // namespace cxx23::concepts
