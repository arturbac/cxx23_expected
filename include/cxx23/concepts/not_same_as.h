// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <concepts>

namespace cxx23::concepts
  {
///\brief T is another type than V
template<typename T, typename V>
concept not_same_as = not std::same_as<T, V>;
  }  // namespace cxx23::concepts
