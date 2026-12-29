// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <concepts>
#include <utility>
#include <cxx23/concepts/is_expected.h>
#include <cxx23/detail/error_from_invoke_t.h>
#include <cxx23/detail/value_from_invoke_t.h>

namespace cxx23::detail
  {
// Builds an expected with the result of a function as its value or its error; a friend of expected, which keeps the
// constructors private. F and Args without concepts at the parameters: the domain of F depends on Args, so it is
// std::invocable<F, Args...> in the requires-clause; Args are any arguments of the function.
struct expected_from_invoke_t
  {
  template<concepts::is_expected expected_type, typename F, typename... Args>
    requires std::invocable<F, Args...>
  static constexpr auto value(F && f, Args &&... args) -> expected_type
    { return expected_type{value_from_invoke_t{}, std::forward<F>(f), std::forward<Args>(args)...}; }

  template<concepts::is_expected expected_type, typename F, typename... Args>
    requires std::invocable<F, Args...>
  static constexpr auto error(F && f, Args &&... args) -> expected_type
    { return expected_type{error_from_invoke_t{}, std::forward<F>(f), std::forward<Args>(args)...}; }
  };
  }  // namespace cxx23::detail
