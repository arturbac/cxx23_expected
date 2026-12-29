// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/is_expected.h>

namespace cxx23::concepts
  {
///\brief T is not a specialization of expected
template<typename T>
concept not_expected = not is_expected<T>;
  }  // namespace cxx23::concepts
