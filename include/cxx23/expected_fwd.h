// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

// Declarations for the concepts of cxx23::concepts, without the classes; the classes are in <cxx23/expected.h>.

namespace cxx23
  {
// The parameters without concepts: the declarations repeat the definitions in <cxx23/expected.h>, which check them, and
// the traits below take any type by design.
template<typename T, typename E>
class expected;
template<typename E>
class unexpected;
struct unexpect_t;

namespace detail
  {
  // By specialization and not by the members of T: a constraint of a constructor that asks for them depends on itself.
  template<typename T>
  inline constexpr bool is_unexpected_v = false;
  template<typename E>
  inline constexpr bool is_unexpected_v<unexpected<E>> = true;
  template<typename T>
  inline constexpr bool is_expected_v = false;
  template<typename T, typename E>
  inline constexpr bool is_expected_v<expected<T, E>> = true;
  }  // namespace detail
  }  // namespace cxx23
