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
///\details the same expected takes its copy or move constructor; the first requirement ends the check before an E
/// like std::any asks whether the same expected is copyable, which clang 23 reports as a recursion of the constraint
template<typename E, typename U, typename G>
concept void_expected_copy_conv_constr = requires {
  requires not std::is_same_v<expected<U, G>, expected<void, E>>;
  requires std::same_as<U, void>;
  requires std::is_constructible_v<E, G const &>;
  requires expected_conv_constr<void, E, U, G>;
};
  }  // namespace cxx23::concepts
