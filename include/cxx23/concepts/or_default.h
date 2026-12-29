// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief value_or and error_or take a default U: X constructs from XF (X const & or X, the stored object) and U
/// converts to X
template<typename X, typename XF, typename U>
concept or_default = requires {
  requires std::is_constructible_v<X, XF>;
  requires std::is_convertible_v<U, X>;
};
  }  // namespace cxx23::concepts
