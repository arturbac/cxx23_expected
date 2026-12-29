// The function of or_else returns std::optional with the same value type: the result must be an expected.
#include <cxx23/expected.h>
#include <optional>

auto recover(cxx23::expected<int, int> const & number) -> bool
  {
  return number
    .or_else([](int) -> std::optional<int> { return 1; })
    .has_value();
  }
