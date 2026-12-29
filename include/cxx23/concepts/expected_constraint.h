// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <cxx23/concepts/is_unexpected.h>
#include <concepts>
#include <type_traits>
#include <utility>

namespace cxx23::concepts
  {
///\brief T is a valid value type of expected, void included; const and volatile do not change the answer
template<typename T>
concept expected_constraint = requires {
  requires not std::is_array_v<T>;
  requires not std::is_reference_v<T>;
  requires not std::is_function_v<T>;
  requires std::is_destructible_v<T> or std::is_void_v<std::remove_cv_t<T>>;
  requires not is_unexpected<std::remove_cv_t<T>>;
  requires not std::same_as<std::remove_cv_t<T>, std::in_place_t>;
  requires not std::same_as<std::remove_cv_t<T>, unexpect_t>;
};
  }  // namespace cxx23::concepts
