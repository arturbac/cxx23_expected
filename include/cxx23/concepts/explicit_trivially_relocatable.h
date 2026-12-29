// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <concepts>

namespace cxx23::concepts
  {
///\brief the type declares relocation by copying the memory, the protocol of the containers of small_vectors
///\details `consteval auto adl_decl_trivially_relocatable(T const *) -> bool` found by argument dependent lookup
template<typename T>
concept explicit_trivially_relocatable = requires(T const * value) {
  { adl_decl_trivially_relocatable(value) } -> std::same_as<bool>;
  requires adl_decl_trivially_relocatable(static_cast<T const *>(nullptr));
};
  }  // namespace cxx23::concepts
