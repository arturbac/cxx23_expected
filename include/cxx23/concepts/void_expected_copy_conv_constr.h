// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/expected_conv_constr.h>
#include <concepts>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<void, E> constructs from expected<U, G> const & with U void
template<typename E, typename U, typename G>
concept void_expected_copy_conv_constr = requires {
  requires std::same_as<U, void>;
  requires std::is_constructible_v<E, G const &>;
  requires expected_conv_constr<void, E, U, G>;
};
  }  // namespace cxx23::concepts
