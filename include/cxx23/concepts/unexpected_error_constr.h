// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/expected_fwd.h>
#include <cxx23/concepts/constructible.h>
#include <cxx23/concepts/not_same_as.h>
#include <concepts>
#include <type_traits>
#include <utility>

namespace cxx23::concepts
  {
///\brief unexpected<E> constructs its error from Err, which is not unexpected<E> itself
///\details A copy of unexpected<E> takes its copy constructor also from a non-const lvalue; otherwise an E that takes
/// any type, like std::any, would wrap the unexpected in itself without end.
template<typename E, typename Err>
concept unexpected_error_constr = requires {
  requires not_same_as<std::remove_cvref_t<Err>, unexpected<E>>;
  requires not_same_as<std::remove_cvref_t<Err>, std::in_place_t>;
  requires constructible<E, Err>;
};
  }  // namespace cxx23::concepts
