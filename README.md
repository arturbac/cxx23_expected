# cxx23_expected

`cxx23::expected` — an implementation of `std::expected` with the same behaviour on every compiler and every C++ library,
used by [small_vectors](https://github.com/arturbac/small_vectors) and [simple_enum](https://github.com/arturbac/simple_enum).
Header only by default (optionally a static library), C++23.

## Use

```cpp
#include <cxx23/expected.h>

auto parse(std::string_view text) -> cxx23::expected<int, std::errc>;
```

The type is marked `[[nodiscard]]`, so an ignored result gives a warning of the compiler.

As `std::expected`, `expected<T, E>` with an `E` constructible from any `expected` (`bool` through its explicit
`operator bool`, `std::any`) does not convert from another `expected<U, G>`.

One difference from the standard: `expected<T const, E>` whose `T` copies trivially but moves not trivially, with an `E`
that moves trivially but copies not trivially, has a move constructor that is not trivial (the standard makes it
trivial). The value is stored without const, so a defaulted move would move it with its move constructor, which
is not trivial.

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

The library is header-only by default. With the option `CXX23_EXPECTED_STATIC=ON` it is a static library (position
independent code, so it can go into a shared library too): `what()` and the destructor of `bad_expected_access<void>`
have one definition in the library instead of a weak copy in every translation unit that uses them. With clang and gcc
(Itanium ABI) the vtable and the typeinfo go with them into the library, which leaves no copy of them in the object
files of the users. With cl and clang-cl (MSVC ABI) the vftable, the RTTI and the deleting destructor stay in every
translation unit that uses them, as that ABI has no key function. The behaviour at run time is the same. The
target defines `CXX23_EXPECTED_STATIC_LIBRARY` for every translation unit that links it; all translation units of a
program have to see the header the same way, so the header-only form and the static library are not mixed in one
program. The installed package of the static library holds a library for one architecture; `find_package` checks only
the pointer size. A shared library form is planned; with it and hidden visibility the only difference at run time is the
number of copies of the vtable.

The unit tests are built when the library is the top project (option `CXX23_EXPECTED_ENABLE_TESTS`).

## Version of the interface

`cxx23::expected_api_version` is the version of the interface. A library that needs a newer interface checks it:

```cpp
static_assert(cxx23::expected_api_version >= 4u, "cxx23_expected 1.0.0 or newer is required");
```

The header gives a compile error when an older copy of this expected, from small_vectors or simple_enum, is included in the
same translation unit.

## Relocation

The namespace `cxx23` declares
`template<concepts::is_expected expected_type> consteval auto adl_decl_trivially_relocatable(expected_type const *) -> bool`;
the declaration also covers `expected<void, E>`. It is true when the value (or `void`) and the error relocate by copying
the memory: their move, move assignment and destruction are trivial, or the type declares the same function for itself.
A const value counts as the same type without const, because the expected stores it without const. The parameter is
deduced as the exact type, so a class derived from expected is not covered: its own members may not allow relocation by
copying the memory, and it declares the function for itself when they do. Containers that find this function by argument
dependent lookup, like those of [small_vectors](https://github.com/arturbac/small_vectors), move an expected by copying
the memory without another header.

The expected uses the same rule itself when it changes the state of an object: a swap of a value and an error, a swap of
`expected<void, E>` and an assignment that replaces a value by an error or back when both the construction and the move
of the new object may throw. The old object then moves by copying the memory instead of its move constructor and
destructor, and comes back the same way when the construction throws; in a swap both the value and the error must
relocate. In constant evaluation the expected always moves. `noexcept` and the constraints of the operations do not
change.

## Concepts

Every concept of `cxx23::concepts` is in its own header `<cxx23/concepts/NAME.h>`, which includes only what the concept
uses; code that needs only a concept does not include the whole class. Concepts that name `expected` or `unexpected`
take the declarations from `<cxx23/expected_fwd.h>`. `<cxx23/expected.h>` includes all of them.

```cpp
#include <cxx23/concepts/is_expected.h>

template<cxx23::concepts::is_expected Result>
auto log_result(Result const & result) -> void;
```

| header | the concept is true when |
|---|---|
| `is_expected.h`, `not_expected.h` | the type is (is not) a specialization of `expected` |
| `is_unexpected.h` | the type is a specialization of `unexpected` |
| `not_same_as.h` | the two types differ |
| `equal_as_bool.h` | `left == right` gives a value convertible to `bool` |
| `unexpected_constraint.h` | the type is a valid error type |
| `expected_constraint.h` | the type is a valid value type, `void` included |
| `swap_constraints.h` | `expected<T, E>` can swap |
| `explicit_trivially_relocatable.h` | the type declares relocation by copying the memory (see Relocation) |
| `trivially_relocatable.h` | the type relocates by copying the memory: trivially or by its declaration |
| `unexpected_error_constr.h` | `unexpected<E>` constructs its error from the argument |
| `expected_value_constr.h` | `expected<T, E>` constructs its value from the argument |
| `converts_from_expected.h` | `T` constructs or converts from an `expected<U, G>` |
| `expected_conv_constr.h` | `expected<T, E>` may convert from another `expected<U, G>` |
| `expected_copy_conv_constr.h`, `expected_move_conv_constr.h` | `expected<T, E>` converts from an `expected<U, G>` |
| `void_expected_copy_conv_constr.h`, `void_expected_move_conv_constr.h` | the same for `expected<void, E>` |
| `expected_equal_as_bool.h`, `void_expected_equal_as_bool.h` | `expected` compares with another `expected` |
| `value_equal_as_bool.h` | `expected` compares with a value |
| `value_operand.h` | a value compares with an `expected` by the operator of a value |
| `error_operand.h` | an `unexpected` compares with an `expected` by the operator of `unexpected` |
| `expected_default_constr.h` | `expected<T, E>` has a default constructor |
| `both_trivially_copy_constructible.h` | the copy constructor of `expected<T, E>` is trivial |
| `both_trivially_move_constructible.h` | the move constructor of `expected<T, E>` is trivial |
| `both_trivially_destructible.h` | the destructor of `expected<T, E>` is trivial |
| `expected_copy_assign.h`, `expected_move_assign.h` | `expected<T, E>` takes the copy or move assignment |
| `expected_value_assign.h`, `expected_unexpected_assign.h` | `expected<T, E>` takes a value or an `unexpected` |
| `void_expected_copy_assign.h`, `void_expected_move_assign.h` | `expected<void, E>` takes the copy or move assignment |
| `void_expected_unexpected_assign.h` | `expected<void, E>` takes an `unexpected` |
| `or_default.h` | `value_or` and `error_or` take the default |
| `nothrow_constructible_from.h` | `emplace` builds the value without an exception |
| `constructible.h` | a type is constructible from the arguments, also when its destructor may throw |

The concepts of conversion need a complete `expected<U, G>`, as in the constructors that use them.

License: [Boost Software License 1.0](LICENSE).
