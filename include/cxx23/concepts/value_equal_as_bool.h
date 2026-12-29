// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/equal_as_bool.h>
#include <cxx23/concepts/not_expected.h>

namespace cxx23::concepts
  {
///\brief the value of expected<T, E> compares with T2, which is not an expected
template<typename T, typename T2>
concept value_equal_as_bool = requires {
  requires not_expected<T2>;
  requires equal_as_bool<T, T2>;
};
  }  // namespace cxx23::concepts
