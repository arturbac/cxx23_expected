// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> may convert from expected<U, G>: T does not take the whole expected<U, G>, except bool, and
/// unexpected<E> does not take it
///\details evaluated by the constructors of expected, where expected<U, G> is a complete type
template<typename T, typename E, typename U, typename G>
concept expected_conv_constr
  = requires {
      requires std::is_same_v<std::remove_cv_t<T>, bool> or (not std::is_constructible_v<T, expected<U, G> &> and not std::is_constructible_v<T, expected<U, G>> and not std::is_constructible_v<T, expected<U, G> const &> and not std::is_constructible_v<T, expected<U, G> const> and not std::is_convertible_v<expected<U, G> &, T> and not std::is_convertible_v<expected<U, G>, T> and not std::is_convertible_v<expected<U, G> const &, T> and not std::is_convertible_v<expected<U, G> const, T>);
      requires not std::is_constructible_v<unexpected<E>, expected<U, G> &>;
      requires not std::is_constructible_v<unexpected<E>, expected<U, G>>;
      requires not std::is_constructible_v<unexpected<E>, expected<U, G> const &>;
      requires not std::is_constructible_v<unexpected<E>, expected<U, G> const>;
    };
  }  // namespace cxx23::concepts
