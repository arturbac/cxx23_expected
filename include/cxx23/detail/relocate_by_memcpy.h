// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/trivially_relocatable.h>
#include <cstring>

namespace cxx23::detail
  {
// the pragma is known only to clang; gcc warns about an unknown pragma (-Wunknown-pragmas)
#ifdef __clang__
#pragma clang unsafe_buffer_usage begin
#endif
// Relocation by copying the memory is outside the object model of C++23; like the containers of small_vectors it is
// used only for types that are trivial or declare it, and never in constant evaluation. Each std::memcpy copies one
// whole object of a known size, so the warning of clang about calls to memcpy is off only for this helper.

///\brief moves an object to another address by copying its memory; the source ends without its destructor
template<concepts::trivially_relocatable T>
void relocate_by_memcpy(T * target, T * source) noexcept
  { std::memcpy(static_cast<void *>(target), static_cast<void const *>(source), sizeof(T)); }
#ifdef __clang__
#pragma clang unsafe_buffer_usage end
#endif
  }  // namespace cxx23::detail
