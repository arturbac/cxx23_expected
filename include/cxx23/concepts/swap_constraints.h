// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> can swap: T (or void) and E are swappable and move constructible and one of them does not throw
template<typename T, typename E>
concept swap_constraints = requires {
  requires std::is_swappable_v<T> or std::is_void_v<T>;
  requires std::is_swappable_v<E>;
  requires std::is_move_constructible_v<T> or std::is_void_v<T>;
  requires std::is_move_constructible_v<E>;
  requires std::is_nothrow_move_constructible_v<T> or std::is_void_v<T> or std::is_nothrow_move_constructible_v<E>;
};
  }  // namespace cxx23::concepts
