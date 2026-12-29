// A translation unit of a user that throws and catches bad_expected_access<E>: it needs the vtable and the typeinfo of
// bad_expected_access<void>. With the option CXX23_EXPECTED_STATIC and the Itanium ABI (clang, gcc) it only references
// them, the test expected_static_symbols_user checks it with nm.
#include <cxx23/expected.h>

auto value_or_error(cxx23::expected<int, int> const & result) -> int;

auto value_or_error(cxx23::expected<int, int> const & result) -> int
  {
  try
    {
    return result.value();
    }
  catch(cxx23::bad_expected_access<int> const & failure)
    {
    return failure.error();
    }
  }
