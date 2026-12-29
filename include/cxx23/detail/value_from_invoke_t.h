// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

namespace cxx23::detail
  {
// Selects the private constructor of expected that builds the value in place from the result of a function.
struct value_from_invoke_t
  {
  explicit value_from_invoke_t() noexcept = default;
  };
  }  // namespace cxx23::detail
