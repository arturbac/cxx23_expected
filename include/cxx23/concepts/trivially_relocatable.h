// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/explicit_trivially_relocatable.h>
#include <type_traits>

namespace cxx23::concepts
  {
///\brief relocation by copying the memory: trivial move and destruction or the declaration of the type
template<typename T>
concept trivially_relocatable = (std::is_trivially_move_constructible_v<T> and std::is_trivially_move_assignable_v<T>
                                 and std::is_trivially_destructible_v<T>)
                                or explicit_trivially_relocatable<T>;
  }  // namespace cxx23::concepts
