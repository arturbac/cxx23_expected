// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/detail/revert_address_t.h>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace cxx23::detail
  {
// T without a concept: only the swap and the assignment of expected use it, and their constraints already require the
// move of T; a concept here would repeat them
template<bool use_noexcept, typename T>
struct revert_if_except_t : revert_address_t<use_noexcept, T>
  {
  T value;

  // parentheses, not braces: braces would choose a constructor of T from std::initializer_list
  constexpr explicit revert_if_except_t(T && v) : value(std::move(v)) {}

  revert_if_except_t(revert_if_except_t const &) = delete;
  revert_if_except_t(revert_if_except_t &&) = delete;
  auto operator=(revert_if_except_t const &) -> revert_if_except_t & = delete;
  auto operator=(revert_if_except_t &&) -> revert_if_except_t & = delete;

  /// Destroys the object the value was moved from; from now on the destructor builds it again at the same address.
  constexpr void destroy_source(std::remove_cv_t<T> * source) noexcept
    {
    if constexpr(not use_noexcept)
      this->release_address = std::launder(source);  // the address of the storage, it outlives the object
    std::destroy_at(source);
    }

  constexpr ~revert_if_except_t()
    requires use_noexcept
  = default;

  constexpr auto release() noexcept [[clang::lifetimebound]] -> T &&
    {
    if constexpr(not use_noexcept)
      this->release_address = nullptr;
    return std::move(value);
    }

  constexpr ~revert_if_except_t()
    {
    if constexpr(not use_noexcept)
      if(this->release_address != nullptr)
        std::construct_at(this->release_address, std::move(value));
    }
  };
  }  // namespace cxx23::detail
