// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief emplace of expected<T, E> builds T from Args without an exception, so the old object is not needed back
template<typename T, typename... Args>
concept nothrow_constructible_from = requires { requires std::is_nothrow_constructible_v<T, Args...>; };
  }  // namespace cxx23::concepts
