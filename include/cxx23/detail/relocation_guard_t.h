// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/trivially_relocatable.h>
#include <cstring>
#include <memory>

namespace cxx23::detail
  {
// the pragma is known only to clang; gcc warns about an unknown pragma (-Wunknown-pragmas)
#ifdef __clang__
#pragma clang unsafe_buffer_usage begin
#endif
// Relocation by copying the memory is outside the object model of C++23; like the containers of small_vectors it is
// used only for types that are trivial or declare it, and never in constant evaluation. Each std::memcpy copies one
// whole object of a known size, so the warning of clang about calls to memcpy is off only for this helper.

///\brief takes an object out of its storage by its bytes; puts them back unless the object goes elsewhere or ends
template<concepts::trivially_relocatable T>
class relocation_guard_t
  {
  T * storage_;

    // a member of a union: neither built nor destroyed by the guard, it gets the bytes of the object taken out
    union {
    T relocated_;
    };

public:
  explicit relocation_guard_t(T * object [[clang::lifetimebound]]) noexcept : storage_{object}
    { std::memcpy(static_cast<void *>(std::addressof(relocated_)), static_cast<void const *>(object), sizeof(T)); }

  relocation_guard_t(relocation_guard_t const &) = delete;
  relocation_guard_t(relocation_guard_t &&) = delete;
  auto operator=(relocation_guard_t const &) -> relocation_guard_t & = delete;
  auto operator=(relocation_guard_t &&) -> relocation_guard_t & = delete;

  /// The object taken out goes to another storage.
  void relocate_to(T * target) noexcept
    {
    storage_ = nullptr;
    std::memcpy(static_cast<void *>(target), static_cast<void const *>(std::addressof(relocated_)), sizeof(T));
    }

  /// The storage holds another object now; the object taken out ends here.
  void destroy_relocated() noexcept
    {
    storage_ = nullptr;
    std::destroy_at(std::addressof(relocated_));
    }

  ~relocation_guard_t()
    {
    if(storage_ != nullptr)
      std::memcpy(static_cast<void *>(storage_), static_cast<void const *>(std::addressof(relocated_)), sizeof(T));
    }
  };
#ifdef __clang__
#pragma clang unsafe_buffer_usage end
#endif
  }  // namespace cxx23::detail
