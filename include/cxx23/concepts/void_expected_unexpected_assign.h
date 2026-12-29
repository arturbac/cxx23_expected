// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#include <type_traits>

namespace cxx23::concepts
  {
///\brief expected<void, E> takes an assignment of unexpected<G> given as GF (G const & or G): E constructs from GF
/// and assigns from it
template<typename E, typename GF>
concept void_expected_unexpected_assign = requires {
  requires std::is_constructible_v<E, GF>;
  requires std::is_assignable_v<E &, GF>;
};
  }  // namespace cxx23::concepts
