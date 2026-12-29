// expected<void, E> takes the same error types as expected<T, E>: a const error type has to stop the compilation.
#include <cxx23/expected.h>

static_assert(sizeof(cxx23::expected<void, int const>) != 0U);
