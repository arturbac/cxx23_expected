// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>

namespace cxx23::concepts
  {
///\brief T is a specialization of unexpected
template<typename T>
concept is_unexpected = detail::is_unexpected_v<T>;
  }  // namespace cxx23::concepts
