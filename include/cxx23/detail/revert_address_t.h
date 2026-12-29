// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::detail
  {
// The address to build the value again at. Only revert_if_except_t<false, T> has it; the empty base of the other
// takes no space. A T aligned above a pointer leaves a hole after the address in revert_if_except_t<false, T>.
// T may be const: then the storage is not, like in expected, and the value is copied and not moved.
// T without a concept: it is the parameter of revert_if_except_t, which the swap and the assignment of expected
// constrain.
template<bool use_noexcept, typename T>
struct revert_address_t
  {
  std::remove_cv_t<T> * release_address{};
  };

template<typename T>
struct revert_address_t<true, T>
  {
  };
  }  // namespace cxx23::detail
