// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

// Built only with the CMake option CXX23_EXPECTED_STATIC, which defines CXX23_EXPECTED_STATIC_LIBRARY: the destructor
// is the key function of bad_expected_access<void>, so its vtable and typeinfo are emitted only here.
#include <cxx23/expected.h>

#ifndef CXX23_EXPECTED_STATIC_LIBRARY
#error "source/expected.cc is built only by the target cxx23_expected with the CMake option CXX23_EXPECTED_STATIC"
#endif

namespace cxx23
  {
bad_expected_access<void>::~bad_expected_access() = default;

auto bad_expected_access<void>::what() const noexcept -> char const *
  {
  return "access to expected value without value";
  }
  }  // namespace cxx23
