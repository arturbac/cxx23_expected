// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief X is constructible from Args, as std::is_constructible_v says
///\details Unlike std::constructible_from it does not ask for a destructor that does not throw: expected<T, E> accepts
/// a T or an E whose destructor may throw, as std::expected does, and copies, moves and builds them all the same.
template<typename X, typename... Args>
concept constructible = requires { requires std::is_constructible_v<X, Args...>; };
  }  // namespace cxx23::concepts
