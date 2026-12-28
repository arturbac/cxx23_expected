# cxx23_expected

`cxx23::expected` — an implementation of `std::expected` with the same behaviour on every compiler and every C++ library,
used by [small_vectors](https://github.com/arturbac/small_vectors) and [simple_enum](https://github.com/arturbac/simple_enum).
Header only, C++23.

## Use

```cpp
#include <cxx23/expected.h>

auto parse(std::string_view text) -> cxx23::expected<int, std::errc>;
```

The type is marked `[[nodiscard]]`, so an ignored result gives a warning of the compiler.

## CMake

The library gives the target `cxx23_expected::cxx23_expected`.

With CPM:

```cmake
cpmaddpackage(
  NAME
  cxx23_expected
  GITHUB_REPOSITORY
  arturbac/cxx23_expected
  GIT_TAG
  v1.0.0)
target_link_libraries(my_target PRIVATE cxx23_expected::cxx23_expected)
```

Installed: `find_package(cxx23_expected 1.0 CONFIG REQUIRED)`. The package version is compatible within the same major
version.

The unit tests are built when the library is the top project (option `CXX23_EXPECTED_ENABLE_TESTS`).

## Version of the interface

`cxx23::expected_api_version` is the version of the interface. A library that needs a newer interface checks it:

```cpp
static_assert(cxx23::expected_api_version >= 4u, "cxx23_expected 1.0.0 or newer is required");
```

The header gives a compile error when an older copy of this expected, from small_vectors or simple_enum, is included in the
same translation unit.

## Relocation

`cxx23::expected<T, E>` declares `consteval auto adl_decl_trivially_relocatable(expected<T, E> const *) -> bool` in the
namespace `cxx23`; the declaration also covers `expected<void, E>`. It is true when the value (or `void`) and the error
relocate by copying the memory: their move and destruction are trivial, or the type declares the same function for itself.
Containers that find this function by argument dependent lookup, like those of
[small_vectors](https://github.com/arturbac/small_vectors), move an expected by copying the memory without another header.

The expected uses the same rule itself when it changes the state of an object: a swap of a value and an error, a swap of
`expected<void, E>` and an assignment that replaces a value by an error or back when both the construction and the move of
the new object may throw. The old object then moves by copying the memory instead of its move constructor and destructor,
and comes back the same way when the construction throws; in a swap both the value and the error must relocate. In constant
evaluation the expected always moves. `noexcept` and the constraints of the operations do not change.

License: [Boost Software License 1.0](LICENSE).
