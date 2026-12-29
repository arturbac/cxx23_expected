// The function of and_then returns another error type: the error must not be converted silently.
#include <cxx23/expected.h>

auto widen(cxx23::expected<int, int> const & number) -> bool
  {
  return number.and_then([](int value) -> cxx23::expected<int, long> { return value; }).has_value();
  }
