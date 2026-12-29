// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/is_unexpected.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief E is a valid error type of unexpected and expected
template<typename E>
concept unexpected_constraint = requires {
  requires not std::is_array_v<E>;
  requires std::is_object_v<E>;
  requires not is_unexpected<E>;
  requires not std::is_const_v<E>;
  requires not std::is_volatile_v<E>;
  requires std::is_destructible_v<E>;
};
  }  // namespace cxx23::concepts
