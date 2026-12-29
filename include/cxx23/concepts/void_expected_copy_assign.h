// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<void, E> takes the copy assignment: E copies and copy assigns
template<typename E>
concept void_expected_copy_assign = requires {
  requires std::is_copy_constructible_v<E>;
  requires std::is_copy_assignable_v<E>;
};
  }  // namespace cxx23::concepts
