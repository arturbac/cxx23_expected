// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/expected_conv_constr.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> constructs from expected<U, G> &&
template<typename T, typename E, typename U, typename G>
concept expected_move_conv_constr = requires {
  requires std::is_constructible_v<T, U>;
  requires std::is_constructible_v<E, G>;
  requires expected_conv_constr<T, E, U, G>;
};
  }  // namespace cxx23::concepts
