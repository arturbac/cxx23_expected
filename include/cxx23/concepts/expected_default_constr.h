// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<T, E> has a default constructor: T constructs without arguments
template<typename T>
concept expected_default_constr = requires { requires std::is_default_constructible_v<T>; };
  }  // namespace cxx23::concepts
