// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief the copy constructor of expected<T, E> is trivial: T (or cv void) and E copy trivially
template<typename T, typename E>
concept both_trivially_copy_constructible = requires {
  requires std::is_void_v<T> or std::is_trivially_copy_constructible_v<T>;
  requires std::is_trivially_copy_constructible_v<E>;
};
  }  // namespace cxx23::concepts
