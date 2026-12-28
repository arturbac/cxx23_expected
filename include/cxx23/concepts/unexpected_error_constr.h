// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <cxx23/concepts/not_expected.h>
#include <cxx23/concepts/not_same_as.h>
#include <concepts>
#include <type_traits>
#include <utility>

namespace cxx23::concepts
  {
///\brief unexpected<E> constructs its error from Err
template<typename E, typename Err>
concept unexpected_error_constr = requires {
  requires not_expected<std::remove_cvref_t<Err>>;
  requires not_same_as<std::remove_cvref_t<Err>, std::in_place_t>;
  requires std::constructible_from<E, Err>;
};
  }  // namespace cxx23::concepts
