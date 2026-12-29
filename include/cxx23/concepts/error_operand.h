// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/equal_as_bool.h>
#include <cxx23/concepts/is_unexpected.h>

namespace cxx23::concepts
  {
///\brief T2 is an unexpected whose error compares with the error of Expected, so the operator of unexpected applies to
/// it, as std::expected chooses that operator only when its constraint holds
template<typename T2, typename Expected>
concept error_operand = requires {
  requires is_unexpected<T2>;
  requires equal_as_bool<typename Expected::error_type, typename T2::error_type>;
};
  }  // namespace cxx23::concepts
