// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/is_unexpected.h>
#include <cxx23/concepts/value_equal_as_bool.h>
#include <concepts>

namespace cxx23::concepts
  {
///\brief T2 is compared with the value of Expected by the operator of a value: T2 derived from Expected is compared
/// by the operator of two expected, an unexpected by the operator of unexpected
template<typename T2, typename Expected>
concept value_operand = requires {
  requires not std::derived_from<T2, Expected>;
  requires not is_unexpected<T2>;
  requires value_equal_as_bool<typename Expected::value_type, T2>;
};
  }  // namespace cxx23::concepts
