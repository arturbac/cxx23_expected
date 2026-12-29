// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<void, E> takes the move assignment: E moves and move assigns
template<typename E>
concept void_expected_move_assign = requires {
  requires std::is_move_constructible_v<E>;
  requires std::is_move_assignable_v<E>;
};
  }  // namespace cxx23::concepts
