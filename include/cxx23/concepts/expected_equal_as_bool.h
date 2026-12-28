// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/equal_as_bool.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> compares with expected<T2, E2> of a value type T2 other than void
template<typename T, typename E, typename T2, typename E2>
concept expected_equal_as_bool = requires {
  requires(not std::is_void_v<T2>);
  requires equal_as_bool<T, T2>;
  requires equal_as_bool<E, E2>;
};
  }  // namespace cxx23::concepts
