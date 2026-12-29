#include <cxx23/expected.h>
#include <unit_test_core.h>
#include <any>
#include <concepts>
#include <string>
#include <string_view>

// the version of the interface that libraries check with static_assert
static_assert(cxx23::expected_api_version == 4u);

using metatests::constexpr_test;
using metatests::run_consteval_test;
using metatests::run_consteval_test_dual;
using metatests::run_constexpr_test;
using metatests::run_constexpr_test_dual;

namespace ut = boost::ut;
using ut::operator""_test;
using namespace ut::operators::terse;
using metatests::test_result;

using value_type_non_void_list
  = metatests::type_list<int32_t, uint32_t, non_trivial, non_trivial_ptr, non_trivial_ptr_except>;
using value_type_non_void_noexcept_list = metatests::type_list<int32_t, uint32_t, non_trivial, non_trivial_ptr>;
enum struct test_error
  {
  no_error,
  error1,
  error2
  };

constexpr test_error operator++(test_error v) noexcept { return static_cast<test_error>(static_cast<int>(v) + 1); }

using error_type_list = metatests::type_list<int32_t, test_error, non_trivial, non_trivial_ptr, non_trivial_ptr_except>;
using namespace cxx23;

static_assert(concepts::not_expected<int>);
static_assert(concepts::not_expected<void>);
static_assert(concepts::not_expected<non_trivial>);
static_assert(not concepts::not_expected<expected<void, int>>);
static_assert(not concepts::not_expected<expected<int, int>>);
static_assert(not concepts::not_expected<expected<non_trivial, int>>);

// every concept of the library with types inside its domain and outside it
namespace concepts_test
  {
struct no_equal_t
  {
  };

struct not_default_t
  {
  explicit not_default_t(int);
  };

struct not_movable_t
  {
  not_movable_t(not_movable_t const &) = delete;
  not_movable_t(not_movable_t &&) = delete;
  auto operator=(not_movable_t const &) -> not_movable_t & = delete;
  auto operator=(not_movable_t &&) -> not_movable_t & = delete;
  ~not_movable_t() = default;
  };

struct throwing_move_t
  {
  throwing_move_t(throwing_move_t const &) = delete;
  throwing_move_t(throwing_move_t &&) noexcept(false);
  auto operator=(throwing_move_t const &) -> throwing_move_t & = delete;
  auto operator=(throwing_move_t &&) noexcept(false) -> throwing_move_t &;
  ~throwing_move_t() = default;
  };

// a move that is not trivial, with a declaration of relocation
struct declared_t
  {
  declared_t(declared_t const &) = delete;
  declared_t(declared_t &&) noexcept;
  auto operator=(declared_t const &) -> declared_t & = delete;
  auto operator=(declared_t &&) -> declared_t & = delete;
  ~declared_t() = default;
  };

consteval auto adl_decl_trivially_relocatable(declared_t const *) -> bool { return true; }

// a move that is not trivial, with a declaration that says no
struct declared_false_t
  {
  declared_false_t(declared_false_t const &) = delete;
  declared_false_t(declared_false_t &&) noexcept;
  auto operator=(declared_false_t const &) -> declared_false_t & = delete;
  auto operator=(declared_false_t &&) -> declared_false_t & = delete;
  ~declared_false_t() = default;
  };

consteval auto adl_decl_trivially_relocatable(declared_false_t const *) -> bool { return false; }

// a result of a comparison whose conversion to bool may throw
struct throwing_bool_t
  {
  // NOLINTNEXTLINE(cppcoreguidelines-explicit-constructor) the test needs the implicit conversion of the result to bool
  explicit(false) operator bool() const noexcept(false);
  };

// compares without throwing, but its result converts to bool by a conversion that may throw
struct proxy_equal_t
  {
  friend auto operator==(proxy_equal_t const &, proxy_equal_t const &) noexcept -> throwing_bool_t;
  friend auto operator==(proxy_equal_t const &, int) noexcept -> throwing_bool_t;
  };

// noexcept of a comparison includes the conversion of the result to bool, which the operator does
static_assert(not noexcept(
  std::declval<expected<proxy_equal_t, int> const &>() == std::declval<expected<proxy_equal_t, int> const &>()
));
static_assert(not noexcept(
  std::declval<expected<int, proxy_equal_t> const &>() == std::declval<expected<int, proxy_equal_t> const &>()
));
static_assert(not noexcept(std::declval<expected<proxy_equal_t, int> const &>() == 1));
static_assert(not noexcept(
  std::declval<expected<int, proxy_equal_t> const &>() == std::declval<unexpected<proxy_equal_t> const &>()
));
static_assert(not noexcept(
  std::declval<expected<void, proxy_equal_t> const &>() == std::declval<expected<void, proxy_equal_t> const &>()
));
static_assert(not noexcept(
  std::declval<expected<void, proxy_equal_t> const &>() == std::declval<unexpected<proxy_equal_t> const &>()
));
static_assert(
  not noexcept(std::declval<unexpected<proxy_equal_t> const &>() == std::declval<unexpected<proxy_equal_t> const &>())
);
static_assert(noexcept(std::declval<expected<int, int> const &>() == std::declval<expected<int, int> const &>()));
static_assert(noexcept(std::declval<expected<int, int> const &>() == 1));
static_assert(noexcept(std::declval<expected<void, int> const &>() == std::declval<unexpected<int> const &>()));

static_assert(concepts::not_same_as<int, long>);
static_assert(not concepts::not_same_as<int, int>);

static_assert(concepts::is_unexpected<unexpected<int>>);
static_assert(not concepts::is_unexpected<int>);
static_assert(not concepts::is_unexpected<expected<int, int>>);

static_assert(concepts::is_expected<expected<int, int>>);
static_assert(concepts::is_expected<expected<void, int>>);
static_assert(not concepts::is_expected<int>);
static_assert(not concepts::is_expected<unexpected<int>>);

static_assert(concepts::unexpected_constraint<int>);
static_assert(concepts::unexpected_constraint<test_error>);
// an array type is outside the domain on purpose
static_assert(not concepts::unexpected_constraint<int[2]>);  // NOLINT(*-avoid-c-arrays)
static_assert(not concepts::unexpected_constraint<int const>);
static_assert(not concepts::unexpected_constraint<int volatile>);
static_assert(not concepts::unexpected_constraint<int &>);
static_assert(not concepts::unexpected_constraint<void>);
static_assert(not concepts::unexpected_constraint<unexpected<int>>);

static_assert(concepts::expected_constraint<int>);
static_assert(concepts::expected_constraint<void>);
static_assert(concepts::expected_constraint<void const>);
static_assert(not concepts::expected_constraint<int &>);
// an array type is outside the domain on purpose
static_assert(not concepts::expected_constraint<int[2]>);  // NOLINT(*-avoid-c-arrays)
static_assert(not concepts::expected_constraint<int()>);
static_assert(not concepts::expected_constraint<unexpected<int>>);
static_assert(not concepts::expected_constraint<std::in_place_t>);
static_assert(not concepts::expected_constraint<unexpect_t>);
static_assert(concepts::expected_constraint<int const>);
static_assert(not concepts::expected_constraint<unexpected<int> const>);
static_assert(not concepts::expected_constraint<std::in_place_t const>);
static_assert(not concepts::expected_constraint<unexpect_t const>);
static_assert(not concepts::expected_constraint<unexpect_t volatile>);

static_assert(concepts::equal_as_bool<int, long>);
static_assert(not concepts::equal_as_bool<int, no_equal_t>);

static_assert(concepts::swap_constraints<int, int>);
static_assert(concepts::swap_constraints<void, int>);
static_assert(concepts::swap_constraints<throwing_move_t, int>);
static_assert(concepts::swap_constraints<int, throwing_move_t>);
static_assert(not concepts::swap_constraints<throwing_move_t, throwing_move_t>);
static_assert(not concepts::swap_constraints<not_movable_t, int>);
static_assert(not concepts::swap_constraints<int, not_movable_t>);
static_assert(not concepts::swap_constraints<void, not_movable_t>);

static_assert(concepts::explicit_trivially_relocatable<declared_t>);
static_assert(concepts::explicit_trivially_relocatable<expected<int, int>>);
static_assert(not concepts::explicit_trivially_relocatable<int>);
static_assert(not concepts::explicit_trivially_relocatable<declared_false_t>);
static_assert(not concepts::explicit_trivially_relocatable<non_trivial>);

static_assert(concepts::trivially_relocatable<int>);
static_assert(concepts::trivially_relocatable<declared_t>);
static_assert(not concepts::trivially_relocatable<declared_false_t>);
static_assert(not concepts::trivially_relocatable<non_trivial>);

// the constructors evaluate the concepts of conversion with a complete expected<U, G>; the tests do the same
static_assert(sizeof(expected<int, int>) != 0u);
static_assert(sizeof(expected<void, int>) != 0u);

static_assert(concepts::expected_conv_constr<long, int, int, int>);
static_assert(concepts::expected_conv_constr<bool, int, int, int>);
static_assert(not concepts::expected_conv_constr<expected<long, int>, int, int, int>);

static_assert(concepts::unexpected_error_constr<int, long>);
static_assert(concepts::unexpected_error_constr<int, int const &>);
static_assert(not concepts::unexpected_error_constr<int, std::in_place_t>);
static_assert(not concepts::unexpected_error_constr<int, no_equal_t>);
// unexpected<E> itself takes the copy and move constructors, also an E that takes any type; an expected is an error
// like any other
static_assert(not concepts::unexpected_error_constr<int, unexpected<int> &>);
static_assert(not concepts::unexpected_error_constr<std::any, unexpected<std::any> &>);
static_assert(not concepts::unexpected_error_constr<std::any, unexpected<std::any> const &>);
static_assert(concepts::unexpected_error_constr<expected<int, int>, expected<int, int>>);
static_assert(std::is_constructible_v<unexpected<expected<int, int>>, expected<int, int>>);
// as std::expected: an E constructible from any expected (bool through its explicit operator bool, std::any) makes
// unexpected<E> constructible from expected<U, G>, so expected<T, E> does not convert from another expected
static_assert(not std::is_constructible_v<expected<long, bool>, expected<int, bool> const &>);
static_assert(not std::is_constructible_v<expected<long, std::any>, expected<int, std::any>>);
// the same expected with std::any as the error copies and moves also with clang
static_assert(std::is_copy_constructible_v<expected<int, std::any>>);
static_assert(std::is_move_constructible_v<expected<int, std::any>>);
static_assert(std::is_copy_constructible_v<expected<void, std::any>>);
static_assert(std::is_constructible_v<expected<long, int>, expected<int, int> const &>);

static_assert(concepts::expected_copy_conv_constr<long, int, int, int>);
static_assert(not concepts::expected_copy_conv_constr<int, int, no_equal_t, int>);
static_assert(not concepts::expected_copy_conv_constr<int, int, int, no_equal_t>);
static_assert(not concepts::expected_copy_conv_constr<expected<long, int>, int, int, int>);
static_assert(not concepts::expected_copy_conv_constr<int, int, int, int>);  // the same expected

static_assert(concepts::expected_move_conv_constr<long, int, int, int>);
static_assert(not concepts::expected_move_conv_constr<int, int, no_equal_t, int>);
static_assert(not concepts::expected_move_conv_constr<int, int, int, no_equal_t>);
static_assert(not concepts::expected_move_conv_constr<expected<long, int>, int, int, int>);
static_assert(not concepts::expected_move_conv_constr<int, int, int, int>);  // the same expected

static_assert(concepts::void_expected_copy_conv_constr<void, long, void, int>);
static_assert(not concepts::void_expected_copy_conv_constr<void, long, int, int>);
static_assert(not concepts::void_expected_copy_conv_constr<void, int, void, no_equal_t>);
static_assert(not concepts::void_expected_copy_conv_constr<void, int, void, int>);  // the same expected

static_assert(concepts::void_expected_move_conv_constr<void, long, void, int>);
static_assert(not concepts::void_expected_move_conv_constr<void, long, int, int>);
static_assert(not concepts::void_expected_move_conv_constr<void, int, void, no_equal_t>);
static_assert(not concepts::void_expected_move_conv_constr<void, int, void, int>);  // the same expected
static_assert(concepts::void_expected_copy_conv_constr<void const, int, void, int>);
static_assert(not concepts::void_expected_copy_conv_constr<void const, int, void const, int>);  // the same expected
static_assert(concepts::void_expected_move_conv_constr<void const, int, void, int>);
static_assert(not concepts::void_expected_move_conv_constr<void const, int, void const, int>);  // the same expected

static_assert(concepts::expected_value_constr<long, int, int>);
static_assert(concepts::expected_value_constr<bool, int, int>);
static_assert(not concepts::expected_value_constr<int, int, std::in_place_t>);
static_assert(not concepts::expected_value_constr<std::any, int, unexpect_t>);
static_assert(not concepts::expected_value_constr<std::any, int, unexpect_t const &>);
// std::any takes any type, also the tag of an error; without a default error nothing is left to build
static_assert(not std::is_constructible_v<expected<std::any, not_default_t>, unexpect_t const &>);
static_assert(not concepts::expected_value_constr<int, int, expected<int, int>>);
static_assert(not concepts::expected_value_constr<int, int, unexpected<int>>);
static_assert(not concepts::expected_value_constr<bool, int, expected<int, int>>);
static_assert(not concepts::expected_value_constr<bool const, int, expected<int, int> &>);
static_assert(not concepts::expected_value_constr<int, int, no_equal_t>);

static_assert(concepts::expected_equal_as_bool<int, int, long, long>);
static_assert(not concepts::expected_equal_as_bool<int, int, void, int>);
static_assert(not concepts::expected_equal_as_bool<int, int, no_equal_t, int>);
static_assert(not concepts::expected_equal_as_bool<int, int, int, no_equal_t>);

static_assert(concepts::value_equal_as_bool<int, long>);
static_assert(not concepts::value_equal_as_bool<int, expected<int, int>>);
static_assert(not concepts::value_equal_as_bool<int, no_equal_t>);

static_assert(concepts::void_expected_equal_as_bool<int, void, long>);
static_assert(not concepts::void_expected_equal_as_bool<int, int, int>);
static_assert(not concepts::void_expected_equal_as_bool<int, void, no_equal_t>);

// copies, moves and assigns, but each of them may throw
struct throwing_copyable_t
  {
  throwing_copyable_t(throwing_copyable_t const &) noexcept(false);
  throwing_copyable_t(throwing_copyable_t &&) noexcept(false);
  auto operator=(throwing_copyable_t const &) noexcept(false) -> throwing_copyable_t &;
  auto operator=(throwing_copyable_t &&) noexcept(false) -> throwing_copyable_t &;
  ~throwing_copyable_t() = default;
  };

static_assert(concepts::expected_copy_assign<int, int>);
static_assert(concepts::expected_copy_assign<std::string, int>);
static_assert(concepts::expected_copy_assign<throwing_copyable_t, int>);
static_assert(not concepts::expected_copy_assign<throwing_copyable_t, throwing_copyable_t>);
static_assert(not concepts::expected_copy_assign<throwing_move_t, int>);
static_assert(not concepts::expected_copy_assign<int, not_movable_t>);
static_assert(not concepts::expected_copy_assign<int const, int>);

static_assert(concepts::expected_move_assign<int, int>);
static_assert(concepts::expected_move_assign<throwing_move_t, int>);
static_assert(not concepts::expected_move_assign<throwing_move_t, throwing_move_t>);
static_assert(not concepts::expected_move_assign<not_movable_t, int>);
static_assert(not concepts::expected_move_assign<int const, int>);

static_assert(concepts::expected_value_assign<int, int, long>);
static_assert(concepts::expected_value_assign<throwing_copyable_t, int, throwing_copyable_t const &>);
static_assert(
  not concepts::expected_value_assign<throwing_copyable_t, throwing_copyable_t, throwing_copyable_t const &>
);
static_assert(not concepts::expected_value_assign<int, int, expected<int, int>>);
static_assert(not concepts::expected_value_assign<int, int, unexpected<int>>);
static_assert(not concepts::expected_value_assign<int const, int, int>);
static_assert(not concepts::expected_value_assign<int, int, no_equal_t>);

static_assert(concepts::expected_unexpected_assign<int, int, long const &>);
static_assert(concepts::expected_unexpected_assign<int, int, long>);
static_assert(concepts::expected_unexpected_assign<int, throwing_copyable_t, throwing_copyable_t const &>);
static_assert(
  not concepts::expected_unexpected_assign<throwing_copyable_t, throwing_copyable_t, throwing_copyable_t const &>
);
static_assert(not concepts::expected_unexpected_assign<int, int, no_equal_t>);
static_assert(not concepts::expected_unexpected_assign<int, int const, int>);

static_assert(concepts::void_expected_copy_assign<int>);
static_assert(not concepts::void_expected_copy_assign<throwing_move_t>);
static_assert(not concepts::void_expected_copy_assign<not_movable_t>);
static_assert(not concepts::void_expected_copy_assign<int const>);

static_assert(concepts::void_expected_move_assign<int>);
static_assert(concepts::void_expected_move_assign<throwing_move_t>);
static_assert(not concepts::void_expected_move_assign<not_movable_t>);
static_assert(not concepts::void_expected_move_assign<int const>);

static_assert(concepts::void_expected_unexpected_assign<int, long const &>);
static_assert(not concepts::void_expected_unexpected_assign<int, no_equal_t>);
static_assert(not concepts::void_expected_unexpected_assign<int const, int>);

static_assert(concepts::converts_from_expected<std::any, int, int>);
static_assert(concepts::converts_from_expected<bool, int, int>);
static_assert(not concepts::converts_from_expected<int, int, int>);
static_assert(not concepts::converts_from_expected<std::string, int, int>);

static_assert(concepts::expected_default_constr<int>);
static_assert(concepts::expected_default_constr<std::string>);
static_assert(not concepts::expected_default_constr<not_default_t>);

static_assert(concepts::both_trivially_copy_constructible<int, int>);
static_assert(concepts::both_trivially_copy_constructible<void, int>);
static_assert(concepts::both_trivially_copy_constructible<void const, int>);
static_assert(not concepts::both_trivially_copy_constructible<std::string, int>);
static_assert(not concepts::both_trivially_copy_constructible<int, std::string>);
static_assert(not concepts::both_trivially_copy_constructible<void, std::string>);

static_assert(concepts::both_trivially_move_constructible<int, int>);
static_assert(concepts::both_trivially_move_constructible<int const, int>);
static_assert(concepts::both_trivially_move_constructible<void, int>);
static_assert(not concepts::both_trivially_move_constructible<std::string, int>);
static_assert(not concepts::both_trivially_move_constructible<void, std::string>);
static_assert(not concepts::both_trivially_move_constructible<int, throwing_move_t>);

static_assert(concepts::both_trivially_destructible<int, int>);
static_assert(concepts::both_trivially_destructible<void, int>);
static_assert(not concepts::both_trivially_destructible<std::string, int>);
static_assert(not concepts::both_trivially_destructible<void, std::string>);

static_assert(concepts::or_default<int, int const &, long>);
static_assert(concepts::or_default<throwing_move_t, throwing_move_t, throwing_move_t>);
static_assert(not concepts::or_default<throwing_move_t, throwing_move_t const &, throwing_move_t>);
static_assert(not concepts::or_default<int, int const &, no_equal_t>);
static_assert(not concepts::or_default<not_movable_t, not_movable_t, not_movable_t>);

static_assert(concepts::nothrow_constructible_from<int, long>);
static_assert(concepts::nothrow_constructible_from<std::string>);
static_assert(not concepts::nothrow_constructible_from<std::string, char const *>);
static_assert(not concepts::nothrow_constructible_from<int, no_equal_t>);

// a copy and a move that are not trivial and a destructor that may throw: std::constructible_from rejects such a type,
// std::expected accepts it
struct throwing_destructor_t
  {
  throwing_destructor_t(throwing_destructor_t const &) noexcept;
  throwing_destructor_t(throwing_destructor_t &&) noexcept;
  auto operator=(throwing_destructor_t const &) noexcept -> throwing_destructor_t &;
  auto operator=(throwing_destructor_t &&) noexcept -> throwing_destructor_t &;
  // NOLINTNEXTLINE(cppcoreguidelines-noexcept-destructor) the test needs a destructor that may throw
  ~throwing_destructor_t() noexcept(false);
  };

static_assert(concepts::constructible<std::string, char const *>);
static_assert(concepts::constructible<throwing_destructor_t, throwing_destructor_t const &>);
static_assert(not std::constructible_from<throwing_destructor_t, throwing_destructor_t const &>);
static_assert(not concepts::constructible<int, no_equal_t>);
static_assert(not concepts::constructible<not_movable_t, not_movable_t>);

static_assert(std::is_copy_constructible_v<expected<throwing_destructor_t, int>>);
static_assert(std::is_move_constructible_v<expected<throwing_destructor_t, int>>);
static_assert(std::is_copy_constructible_v<expected<int, throwing_destructor_t>>);
static_assert(std::is_move_constructible_v<expected<int, throwing_destructor_t>>);
static_assert(std::is_constructible_v<expected<int, throwing_destructor_t>, unexpected<throwing_destructor_t> const &>);
static_assert(std::is_constructible_v<expected<int, throwing_destructor_t>, unexpected<throwing_destructor_t>>);
static_assert(std::is_copy_constructible_v<expected<void, throwing_destructor_t>>);
static_assert(std::is_move_constructible_v<expected<void, throwing_destructor_t>>);
static_assert(
  std::is_constructible_v<expected<void, throwing_destructor_t>, unexpected<throwing_destructor_t> const &>
);
static_assert(std::is_constructible_v<expected<void, throwing_destructor_t>, unexpected<throwing_destructor_t>>);
static_assert(concepts::unexpected_error_constr<throwing_destructor_t, throwing_destructor_t const &>);
static_assert(std::is_constructible_v<unexpected<throwing_destructor_t>, throwing_destructor_t const &>);
static_assert(std::is_constructible_v<unexpected<throwing_destructor_t>, std::in_place_t, throwing_destructor_t>);
  }  // namespace concepts_test

namespace relocation_test
  {
// a move that is not trivial, declared relocatable by copying the memory like the types of small_vectors
struct marked_t
  {
  int value;

  constexpr marked_t(marked_t && other) noexcept : value{other.value} {}
  };

consteval auto adl_decl_trivially_relocatable(marked_t const *) -> bool { return true; }

// the check of the containers of small_vectors (small_vectors::concepts::explicit_trivially_relocatable)
template<typename T>
concept small_vectors_marker = requires(T const * value) {
  { adl_decl_trivially_relocatable(value) } -> std::same_as<bool>;
  requires adl_decl_trivially_relocatable(static_cast<T const *>(nullptr));
};

static_assert(concepts::trivially_relocatable<marked_t>);
static_assert(not concepts::trivially_relocatable<non_trivial>);

static_assert(small_vectors_marker<expected<int, int>>);
static_assert(small_vectors_marker<expected<void, int>>);
static_assert(small_vectors_marker<expected<int const, int>>);
static_assert(small_vectors_marker<expected<void const, int>>);
static_assert(std::is_same_v<expected<void const, int>::value_type, void const>);
static_assert(small_vectors_marker<expected<marked_t const, int>>);
static_assert(small_vectors_marker<expected<marked_t, int>>);
static_assert(small_vectors_marker<expected<int, marked_t>>);
static_assert(small_vectors_marker<expected<void, marked_t>>);
static_assert(small_vectors_marker<expected<expected<marked_t, int>, test_error>>);
static_assert(not small_vectors_marker<expected<non_trivial, int>>);
static_assert(not small_vectors_marker<expected<int, non_trivial>>);
static_assert(not small_vectors_marker<expected<void, non_trivial>>);
static_assert(not small_vectors_marker<expected<marked_t, non_trivial>>);

// a class derived from expected may have members that do not allow relocation by copying the memory
struct derived_from_expected_t : expected<int, int>
  {
  std::string name;
  };

static_assert(not small_vectors_marker<derived_from_expected_t>);
static_assert(not concepts::trivially_relocatable<derived_from_expected_t>);

// declared relocatable; counts the moves, which relocation by copying the memory does not call
struct counted_moves_t
  {
  int * moves;

  constexpr explicit counted_moves_t(int & counter [[clang::lifetimebound]]) noexcept : moves{&counter} {}

  constexpr counted_moves_t(counted_moves_t && other) noexcept : moves{other.moves} { ++*moves; }

  counted_moves_t(counted_moves_t const &) = delete;
  auto operator=(counted_moves_t const &) -> counted_moves_t & = delete;
  constexpr auto operator=(counted_moves_t &&) noexcept -> counted_moves_t & = default;
  constexpr ~counted_moves_t() = default;
  };

consteval auto adl_decl_trivially_relocatable(counted_moves_t const *) -> bool { return true; }

// every move may fail, so a change of state relocates the old object out of the way
struct move_may_fail_t
  {
  constexpr move_may_fail_t() noexcept = default;

  constexpr move_may_fail_t(move_may_fail_t &&) noexcept(false) {}

  constexpr auto operator=(move_may_fail_t &&) -> move_may_fail_t & = default;
  constexpr ~move_may_fail_t() = default;
  };

// declared relocatable, a copy that cannot throw; counts the copies, which relocation by copying the memory does not
// call; a const value of it is moved out of the way by its copy
struct counted_copies_t
  {
  int * copies;

  constexpr explicit counted_copies_t(int & counter [[clang::lifetimebound]]) noexcept : copies{&counter} {}

  constexpr counted_copies_t(counted_copies_t const & other) noexcept : copies{other.copies} { ++*copies; }

  auto operator=(counted_copies_t const &) -> counted_copies_t & = delete;
  constexpr ~counted_copies_t() = default;
  };

consteval auto adl_decl_trivially_relocatable(counted_copies_t const *) -> bool { return true; }

static_assert(concepts::trivially_relocatable<counted_copies_t>);
static_assert(concepts::trivially_relocatable<counted_moves_t>);
static_assert(not concepts::trivially_relocatable<move_may_fail_t>);

// the guard of a change of state that cannot throw keeps only the value, without a hole before it
static_assert(sizeof(detail::revert_if_except_t<true, int>) == sizeof(int));
static_assert(sizeof(detail::revert_if_except_t<true, counted_moves_t>) == sizeof(counted_moves_t));

static void do_test(test_result & result)
  {
  "expected_relocation"_test = [&]
  {
    auto const fn_tmpl{
      []() -> metatests::test_result
      {
        int moves{};
        int copies{};
          {
          expected<counted_moves_t, counted_moves_t> left{in_place, moves};
          expected<counted_moves_t, counted_moves_t> right{unexpect, moves};
          left.swap(right);
          constexpr_test(
            not left.has_value() and right.has_value(), "swap of a value and an error did not exchange the states"
          );
          }
          {
          expected<void, counted_moves_t> left{};
          expected<void, counted_moves_t> right{unexpect, moves};
          left.swap(right);
          constexpr_test(
            not left.has_value() and right.has_value(), "swap of void and an error did not exchange the states"
          );
          }
          {
          expected<move_may_fail_t, counted_moves_t> target{unexpect, moves};
          target = expected<move_may_fail_t, counted_moves_t>{};
          constexpr_test(target.has_value(), "assignment of a value did not replace the error");
          }
          {
          expected<counted_copies_t const, move_may_fail_t> target{in_place, copies};
          target = unexpected<move_may_fail_t>{in_place};
          constexpr_test(not target.has_value(), "assignment of an error did not replace a const value");
          }
        // constant evaluation moves, at runtime the memory is copied
        if consteval
          {
          constexpr_test(moves != 0, "constant evaluation did not move");
          constexpr_test(copies != 0, "constant evaluation did not copy the const value");
          }
        else
          {
          constexpr_test(moves == 0, "relocation by copying the memory called a move");
          constexpr_test(copies == 0, "relocation of a const value by copying the memory called a copy");
          }
        return test_result{test_result::succeed};
      }
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };
  }
  }  // namespace relocation_test

namespace const_value_test
  {
// a copy and a move that are not trivial; no assignment, like any const value
struct copied_t
  {
  int value;

  constexpr explicit copied_t(int number) noexcept : value{number} {}

  constexpr copied_t(copied_t const & other) noexcept : value{other.value} {}

  constexpr copied_t(copied_t && other) noexcept : value{other.value} {}

  auto operator=(copied_t const &) -> copied_t & = delete;
  auto operator=(copied_t &&) -> copied_t & = delete;
  constexpr ~copied_t() = default;
  };

// C++23 allows a const value type; the access gives the value as const
static_assert(std::is_constructible_v<expected<int const, int>, std::in_place_t, int>);
static_assert(std::is_copy_constructible_v<expected<copied_t const, int>>);
static_assert(std::is_move_constructible_v<expected<copied_t const, int>>);
static_assert(not std::is_copy_assignable_v<expected<copied_t const, int>>);
static_assert(std::is_same_v<decltype(*std::declval<expected<copied_t const, int> &>()), copied_t const &>);
static_assert(std::is_same_v<decltype(std::declval<expected<copied_t const, int> &>().value()), copied_t const &>);

// counts its copies and moves; a move marks the source
struct counted_t
  {
  int copies{};
  int moves{};
  bool moved_from{};

  constexpr counted_t() noexcept = default;

  constexpr counted_t(counted_t const & other) noexcept : copies{other.copies + 1}, moves{other.moves} {}

  constexpr counted_t(counted_t && other) noexcept : copies{other.copies}, moves{other.moves + 1}
    { other.moved_from = true; }

  auto operator=(counted_t const &) -> counted_t & = delete;
  auto operator=(counted_t &&) -> counted_t & = delete;
  constexpr ~counted_t() = default;
  };

// a const object assigns from a copy and swaps through its const operators; a move of a const value copies it.
// mutable: the const operators record what happened to the object
struct const_assigned_t
  {
  mutable int value{};
  int copies{};
  int moves{};
  mutable int const_assignments{};
  int move_assignments{};
  mutable int swaps{};

  constexpr explicit const_assigned_t(int v) noexcept : value{v} {}

  constexpr const_assigned_t(const_assigned_t const & other) noexcept : value{other.value}, copies{other.copies + 1} {}

  constexpr const_assigned_t(const_assigned_t && other) noexcept : value{other.value}, moves{other.moves + 1} {}

  // the test needs an assignment of a const object, so the operator is const and returns a const reference
  // NOLINTNEXTLINE(misc-unconventional-assign-operator,cppcoreguidelines-c-copy-assignment-signature)
  constexpr auto operator=(const_assigned_t const & other) const noexcept -> const_assigned_t const &
    {
    value = other.value;
    ++const_assignments;
    return *this;
    }

  constexpr auto operator=(const_assigned_t && other) noexcept -> const_assigned_t &
    {
    value = other.value;
    ++move_assignments;
    return *this;
    }

  constexpr ~const_assigned_t() = default;

  friend constexpr void swap(const_assigned_t const & lhs, const_assigned_t const & rhs) noexcept
    {
    std::swap(lhs.value, rhs.value);
    ++lhs.swaps;
    ++rhs.swaps;
    }
  };

// an error whose copy and move may throw: swap of a value with such an error keeps the value aside, not the error
struct throwing_error_t
  {
  int code{};

  constexpr explicit throwing_error_t(int c) noexcept : code{c} {}

  constexpr throwing_error_t(throwing_error_t const & other) noexcept(false) : code{other.code} {}

  constexpr throwing_error_t(throwing_error_t && other) noexcept(false) : code{other.code} {}

  constexpr auto operator=(throwing_error_t const & other) noexcept(false) -> throwing_error_t &
    {
    code = other.code;
    return *this;
    }

  constexpr auto operator=(throwing_error_t && other) noexcept(false) -> throwing_error_t &
    {
    code = other.code;
    return *this;
    }

  constexpr ~throwing_error_t() = default;
  };

static_assert(not std::is_nothrow_move_constructible_v<throwing_error_t>);

// a trivial copy and a move that is not trivial: a const value is copied trivially, but the value is kept without
// const, so a defaulted move constructor of expected<T const, E> would move it; with an error that only moves,
// expected<T const, E> had no move constructor at all
struct trivial_copy_t
  {
  int value{};

  constexpr explicit trivial_copy_t(int v) noexcept : value{v} {}

  trivial_copy_t(trivial_copy_t const &) = default;

  constexpr trivial_copy_t(trivial_copy_t && other) noexcept : value{other.value + 1} {}

  auto operator=(trivial_copy_t const &) -> trivial_copy_t & = default;
  auto operator=(trivial_copy_t &&) -> trivial_copy_t & = default;
  ~trivial_copy_t() = default;
  };

struct move_only_error_t
  {
  int code{};

  constexpr explicit move_only_error_t(int c) noexcept : code{c} {}

  move_only_error_t(move_only_error_t const &) = delete;
  move_only_error_t(move_only_error_t &&) = default;
  auto operator=(move_only_error_t const &) -> move_only_error_t & = delete;
  auto operator=(move_only_error_t &&) -> move_only_error_t & = default;
  ~move_only_error_t() = default;
  };

static_assert(std::is_trivially_move_constructible_v<trivial_copy_t const>);
static_assert(not std::is_trivially_move_constructible_v<trivial_copy_t>);
static_assert(std::is_nothrow_move_constructible_v<expected<trivial_copy_t const, move_only_error_t>>);
// a difference from the standard, which makes this move trivial: both declared types move trivially, but the value is
// kept without const and its move is not trivial, so the defaulted move would be deleted; the move is not trivial here
static_assert(std::is_trivially_move_constructible_v<move_only_error_t>);
static_assert(not std::is_trivially_move_constructible_v<expected<trivial_copy_t const, move_only_error_t>>);
static_assert(not concepts::both_trivially_move_constructible<trivial_copy_t const, move_only_error_t>);
static_assert(concepts::both_trivially_move_constructible<trivial_copy_t const, int>);
static_assert(not concepts::both_trivially_move_constructible<trivial_copy_t, int>);
static_assert(std::is_nothrow_move_constructible_v<expected<trivial_copy_t, move_only_error_t>>);
// the move constructor of trivial_copy_t adds 1: a const value is copied, a value without const is moved
static_assert(
  []
  {
    expected<trivial_copy_t const, move_only_error_t> source{in_place, 1};
    expected<trivial_copy_t const, move_only_error_t> const target{std::move(source)};
    return target->value;
  }()
  == 1
);
static_assert(
  []
  {
    expected<trivial_copy_t, move_only_error_t> source{in_place, 1};
    expected<trivial_copy_t, move_only_error_t> const target{std::move(source)};
    return target->value;
  }()
  == 2
);
static_assert(
  []
  {
    expected<trivial_copy_t const, move_only_error_t> source{unexpect, 3};
    expected<trivial_copy_t const, move_only_error_t> const target{std::move(source)};
    return target.error().code;
  }()
  == 3
);
// with an error that copies trivially the defaulted move of expected<T const, E> is deleted and ignored, so the trivial
// copy moves the object: it stays trivially movable, as in libc++, and the const value is copied
static_assert(std::is_trivially_move_constructible_v<expected<trivial_copy_t const, int>>);
static_assert(not std::is_trivially_move_constructible_v<expected<trivial_copy_t, int>>);
static_assert(
  []
  {
    expected<trivial_copy_t const, int> source{in_place, 1};
    expected<trivial_copy_t const, int> const target{std::move(source)};
    return target->value;
  }()
  == 1
);

// expected<T const, E> and expected<T, E> in one translation unit: each defines its own operator==(expected, T2);
// cl 19.52 took them for one function defined twice (C2995)
struct compared_t
  {
  int value{};

  constexpr auto operator==(compared_t const &) const noexcept -> bool = default;
  };

static_assert(expected<compared_t const, int>{compared_t{1}} == compared_t{1});
static_assert(expected<compared_t, int>{compared_t{1}} == compared_t{1});
static_assert(compared_t{1} == expected<compared_t const, int>{compared_t{1}});
static_assert(expected<compared_t const, int>{compared_t{1}} != compared_t{2});
static_assert(expected<compared_t const, int>{unexpect, 1} != compared_t{1});

template<typename A, typename B>
concept equality_comparable_as = requires(A const & a, B const & b) { a == b; };

// a pointer to a function whose type names expected<bool, int>: the operator is found by ADL, but the pointer is not
// converted to expected<bool, int> through bool
using expected_function_t = expected<bool, int> (*)();
static_assert(not equality_comparable_as<expected_function_t, bool>);
static_assert(not equality_comparable_as<bool, expected_function_t>);
static_assert(equality_comparable_as<expected<bool, int>, bool>);
static_assert(equality_comparable_as<bool, expected<bool, int>>);

// a class derived from expected compares with a value and with an object of the same class, as std::expected does;
// int converts to expected<int, int>, so these compared also before through a temporary expected
struct derived_result_t : expected<int, int>
  {
  using expected::expected;
  };

static_assert(derived_result_t{1} == 1);
static_assert(1 == derived_result_t{1});
static_assert(derived_result_t{1} != 2);
static_assert(derived_result_t{unexpect, 1} != 1);
static_assert(derived_result_t{1} == derived_result_t{1});
static_assert(derived_result_t{unexpect, 1} == derived_result_t{unexpect, 1});
static_assert(derived_result_t{unexpect, 1} != derived_result_t{unexpect, 2});
static_assert(derived_result_t{1} != derived_result_t{unexpect, 1});
static_assert(derived_result_t{unexpect, 1} == unexpected{1});

// an unexpected and a class derived from this expected are compared by their own operators, not by the one of a value
static_assert(concepts::value_operand<int, expected<int, int>>);
static_assert(concepts::value_operand<long, expected<int, int>>);
static_assert(not concepts::value_operand<concepts_test::no_equal_t, expected<int, int>>);
static_assert(not concepts::value_operand<expected<int, int>, expected<int, int>>);
static_assert(not concepts::value_operand<derived_result_t, expected<int, int>>);
static_assert(not concepts::value_operand<unexpected<int>, expected<int, int>>);
static_assert(not concepts::value_operand<unexpected<int>, expected<expected<int, int>, int>>);

// the operator of unexpected applies only when the error compares with the error of the unexpected, as in std::expected
static_assert(concepts::error_operand<unexpected<int>, expected<int, int>>);
static_assert(concepts::error_operand<unexpected<long>, expected<int, int>>);
static_assert(not concepts::error_operand<int, expected<int, int>>);
static_assert(not concepts::error_operand<unexpected<concepts_test::no_equal_t>, expected<int, int>>);

// a value that compares with an unexpected whose type the error does not compare with: the operator of a value, as
// std::expected does; the operator of a value excluded every unexpected and this did not compile
struct no_equal_error_t
  {
  int code{};
  };

struct unexpected_operand_t
  {
  int value{};

  friend constexpr auto operator==(unexpected_operand_t const & left, unexpected<long> const & right) noexcept -> bool
    { return left.value == right.error(); }
  };

static_assert(not concepts::error_operand<unexpected<long>, expected<unexpected_operand_t, no_equal_error_t>>);
static_assert(concepts::value_operand<unexpected<long>, expected<unexpected_operand_t, no_equal_error_t>>);
static_assert(expected<unexpected_operand_t, no_equal_error_t>{unexpected_operand_t{1}} == unexpected<long>{1});
static_assert(unexpected<long>{1} == expected<unexpected_operand_t, no_equal_error_t>{unexpected_operand_t{1}});
static_assert(expected<unexpected_operand_t, no_equal_error_t>{unexpected_operand_t{1}} != unexpected<long>{2});
static_assert(expected<unexpected_operand_t, no_equal_error_t>{unexpect} != unexpected<long>{1});

// an expected as the value compares with unexpected: the derived class compares by the operator of unexpected, as
// std::expected does; the operator of a value gave false for an error equal to the unexpected
struct derived_nested_t : expected<expected<int, int>, int>
  {
  using expected::expected;
  };

static_assert(derived_nested_t{unexpect, 1} == unexpected{1});
static_assert(unexpected{1} == derived_nested_t{unexpect, 1});
static_assert(derived_nested_t{unexpect, 1} != unexpected{2});
static_assert(derived_nested_t{expected<int, int>{unexpect, 1}} != unexpected{1});

// a derived class that hides has_value and operator* compares by the members of expected, as std::expected does
struct hiding_result_t : expected<int, int>
  {
  using expected::expected;

  [[nodiscard]]
  constexpr auto has_value() const noexcept -> bool
    { return false; }

  [[nodiscard]]
  constexpr auto operator*() const noexcept -> int
    { return 0; }
  };

static_assert(hiding_result_t{1} == 1);
static_assert(1 == hiding_result_t{1});
static_assert(hiding_result_t{1} != 2);
static_assert(hiding_result_t{unexpect, 1} != 1);

// the derived class as the value of another expected compares with the value of that expected
static_assert(expected<derived_result_t, int>{derived_result_t{1}} == derived_result_t{1});
static_assert(expected<derived_result_t, int>{derived_result_t{unexpect, 1}} == derived_result_t{unexpect, 1});
static_assert(expected<derived_result_t, int>{derived_result_t{1}} != derived_result_t{unexpect, 1});
static_assert(expected<derived_result_t, int>{unexpect, 1} != derived_result_t{1});

// a key compares with compared_t, but does not convert to it: a derived class compares with the key without a temporary
struct compared_key_t
  {
  int value{};
  };

constexpr auto operator==(compared_t const & lhs, compared_key_t rhs) noexcept -> bool
  { return lhs.value == rhs.value; }

struct derived_compared_t : expected<compared_t, int>
  {
  using expected::expected;
  };

static_assert(expected<compared_t, int>{compared_t{1}} == compared_key_t{1});
static_assert(derived_compared_t{compared_t{1}} == compared_key_t{1});
static_assert(compared_key_t{1} == derived_compared_t{compared_t{1}});
static_assert(derived_compared_t{compared_t{1}} != compared_key_t{2});
static_assert(derived_compared_t{unexpect, 1} != compared_key_t{1});
static_assert(derived_compared_t{unexpect, 1} == derived_compared_t{unexpect, 1});
static_assert(derived_compared_t{compared_t{1}} == derived_compared_t{compared_t{1}});

static void do_test(test_result & result)
  {
  "expected_const_value_copied_by_move"_test = [&]
  {
    auto const fn_tmpl{
      []() -> metatests::test_result
      {
        {
        expected<counted_t const, int> source{in_place};
        expected<counted_t const, int> const moved{std::move(source)};
        constexpr_test(moved->copies == 1 and moved->moves == 0, "the move constructor did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "the move constructor changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        counted_t const result_value{std::move(source).value_or(counted_t{})};
        constexpr_test(result_value.copies == 1 and result_value.moves == 0, "value_or && did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "value_or && changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        expected<int, int> const copies{std::move(source).and_then(
          [](auto && value) -> expected<int, int>
          {
            counted_t const copy{std::forward<decltype(value)>(value)};
            return copy.copies * 10 + copy.moves;
          }
        )};
        constexpr_test(copies == 10, "and_then && did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "and_then && changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        expected<int, int> const copies{std::move(source).transform(
          [](auto && value) -> int
          {
            counted_t const copy{std::forward<decltype(value)>(value)};
            return copy.copies * 10 + copy.moves;
          }
        )};
        constexpr_test(copies == 10, "transform && did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "transform && changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        expected<counted_t const, int> const kept{
          std::move(source).or_else([](int) { return expected<counted_t const, int>{unexpect, 1}; })
        };
        constexpr_test(kept->copies == 1 and kept->moves == 0, "or_else && did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "or_else && changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        expected<counted_t const, long> const kept{std::move(source).transform_error([](int error)
                                                                                     { return long(error); })};
        constexpr_test(kept->copies == 1 and kept->moves == 0, "transform_error && did not copy a const value");
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "transform_error && changed a const value");
        }
        {
        expected<counted_t const, int> source{in_place};
        expected<counted_t, long> const converted{std::move(source)};
        constexpr_test(
          converted->copies == 1 and converted->moves == 0, "the converting constructor && did not copy a const value"
        );
        // NOLINTNEXTLINE(bugprone-use-after-move,clang-analyzer-cplusplus.Move) the const source must stay intact
        constexpr_test(not source->moved_from, "the converting constructor && changed a const value");
        }
        {
        expected<counted_t, int> source{in_place};
        expected<counted_t, int> const moved{std::move(source)};
        constexpr_test(moved->copies == 0 and moved->moves == 1, "the move constructor did not move a value");
        }
        {
        expected<const_assigned_t const, int> target{in_place, 1};
        expected<const_assigned_t const, int> source{in_place, 2};
        target = std::move(source);
        constexpr_test(
          target->value == 2 and target->const_assignments == 1 and target->move_assignments == 0,
          "the move assignment did not assign a const value as const"
        );
        }
        {
        expected<const_assigned_t const, int> target{unexpect, 1};
        expected<const_assigned_t const, int> source{in_place, 2};
        target = std::move(source);
        constexpr_test(
          target->value == 2 and target->copies == 1 and target->moves == 0,
          "the move assignment did not copy a const value in place of an error"
        );
        }
        {
        expected<const_assigned_t const, int> with_value{in_place, 1};
        expected<const_assigned_t const, int> with_error{unexpect, 2};
        with_value.swap(with_error);
        constexpr_test(
          with_error->value == 1 and with_error->copies == 1 and with_error->moves == 0 and with_value.error() == 2,
          "swap did not copy a const value in place of an error"
        );
        }
        {
        expected<const_assigned_t const, int> lhs{in_place, 1};
        expected<const_assigned_t const, int> rhs{in_place, 2};
        lhs.swap(rhs);
        constexpr_test(
          lhs->value == 2 and rhs->value == 1 and lhs->swaps == 1 and rhs->swaps == 1,
          "swap did not swap two const values through their swap"
        );
        }
        {
        expected<const_assigned_t const, throwing_error_t> with_value{in_place, 1};
        expected<const_assigned_t const, throwing_error_t> with_error{unexpect, 2};
        with_value.swap(with_error);
        constexpr_test(
          with_error->value == 1 and with_error->copies == 2 and with_error->moves == 0
            and with_value.error().code == 2,
          "swap with an error that may throw did not copy a const value aside and back"
        );
        }
        {
        expected<const_assigned_t const, int> target{in_place, 1};
        expected<const_assigned_t const, int> const source{in_place, 2};
        target = source;
        constexpr_test(
          target->value == 2 and target->const_assignments == 1 and target->move_assignments == 0,
          "the copy assignment did not assign a const value as const"
        );
        }
        {
        expected<const_assigned_t const, int> target{in_place, 1};
        target = const_assigned_t{2};
        constexpr_test(
          target->value == 2 and target->const_assignments == 1 and target->move_assignments == 0,
          "the assignment of a value did not assign a const value as const"
        );
        }
        {
        expected<const_assigned_t const, int> target{unexpect, 1};
        target = const_assigned_t{2};
        constexpr_test(
          target->value == 2 and target->moves == 1 and target->copies == 0,
          "the assignment of a value in place of an error did not build the value from it"
        );
        }
        {
        expected<const_assigned_t, int> target{in_place, 1};
        target = expected<const_assigned_t, int>{in_place, 2};
        constexpr_test(
          target->value == 2 and target->move_assignments == 1 and target->const_assignments == 0,
          "the move assignment did not move a value"
        );
        }
        // value_or makes its result in place: cl 19.52 copied or moved the result of a conditional operator once more
        {
        expected<counted_t, int> source{in_place};
        counted_t const result_value{std::move(source).value_or(counted_t{})};
        constexpr_test(result_value.copies == 0 and result_value.moves == 1, "value_or && did not move a value once");
        }
        {
        expected<counted_t, int> const source{in_place};
        counted_t const result_value{source.value_or(counted_t{})};
        constexpr_test(
          result_value.copies == 1 and result_value.moves == 0, "value_or const & did not copy a value once"
        );
        }
        {
        expected<counted_t, int> const source{unexpect, 1};
        counted_t const result_value{source.value_or(counted_t{})};
        constexpr_test(
          result_value.copies == 0 and result_value.moves == 1, "value_or did not move the default value once"
        );
        }
      return test_result{test_result::succeed};
      }
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  "expected_const_value"_test = [&]
  {
    auto const fn_tmpl{
      []() -> metatests::test_result
      {
        {
        expected<copied_t const, int> const source{in_place, 3};
        expected<copied_t const, int> copy{source};
        expected<copied_t const, int> const moved{std::move(copy)};
        constexpr_test(source->value == 3 and moved->value == 3, "a const value was not copied and moved");
        }
        {
        expected<int const, int> const number{2};
        constexpr_test(number.value() == 2, "a const value was not built from a value");
        }
        {
        expected<copied_t const, int> target{in_place, 1};
        target = unexpected{4};
        constexpr_test(
          not target.has_value() and target.error() == 4, "assignment of an error did not replace a const value"
        );
        target.emplace(5);
        constexpr_test(target.has_value() and target->value == 5, "emplace did not build a const value");
        }
      return test_result{test_result::succeed};
      }
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  // C++23 allows cv void as the value type; it takes the specialization for void
  "expected_void_const"_test = [&]
  {
    auto const fn_tmpl{
      []() -> metatests::test_result
      {
        expected<void const, int> success;
        expected<void const, int> failure{unexpect, 3};
        success.value();
        constexpr_test(success.has_value() and not failure.has_value(), "expected<void const, E> has a wrong state");
        constexpr_test(failure.error() == 3, "expected<void const, E> lost the error");
        expected<int, int> const next{success.and_then([]() { return expected<int, int>{1}; })};
        constexpr_test(next == 1, "and_then of expected<void const, E> did not call the function");
        expected<int, int> const mapped{success.transform([]() { return 2; })};
        constexpr_test(mapped == 2, "transform of expected<void const, E> did not call the function");
        auto const long_error{failure.transform_error([](int error) { return long(error); })};
        static_assert(std::is_same_v<decltype(long_error), expected<void const, long> const>);
        constexpr_test(long_error.error() == 3L, "transform_error of expected<void const, E> lost the error");
        expected<void const, int> const recovered{failure.or_else([](int) { return expected<void const, int>{}; })};
        constexpr_test(recovered.has_value(), "or_else of expected<void const, E> did not recover");
        failure = success;
        constexpr_test(failure.has_value(), "assignment of expected<void const, E> did not copy the state");
        expected<void, int> const plain_failure{unexpect, 4};
        expected<void const, int> const converted_failure{plain_failure};
        constexpr_test(converted_failure.error() == 4, "conversion from expected<void, E> const & lost the error");
        expected<void const, int> const converted_success{expected<void, int>{}};
        constexpr_test(converted_success.has_value(), "conversion from expected<void, E> && lost the state");
        return test_result{test_result::succeed};
      }
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  // void volatile and void const volatile are cv void too
  "expected_void_volatile"_test = [&]
  {
    auto const fn_tmpl{
      []() -> metatests::test_result
      {
        auto const check{
          // value_type without a concept: only void volatile and void const volatile, which the test passes
          []<typename value_type>(expected<value_type, int> success)
          {
            using expected_type = expected<value_type, int>;
            static_assert(std::is_same_v<typename expected_type::value_type, value_type>);
            expected_type failure{unexpect, 3};
            success.value();
            constexpr_test(success.has_value() and failure.error() == 3, "expected<cv void, E> has a wrong state");
            swap(success, failure);
            constexpr_test(failure.has_value() and success.error() == 3, "expected<cv void, E> did not swap");
            auto const long_error{success.transform_error([](int error) { return long(error); })};
            static_assert(std::is_same_v<decltype(long_error), expected<value_type, long> const>);
            constexpr_test(long_error.error() == 3L, "transform_error of expected<cv void, E> lost the error");
            expected_type const converted{expected<void, int>{unexpect, 4}};
            constexpr_test(converted.error() == 4, "conversion from expected<void, E> lost the error");
          }
        };
        check(expected<void volatile, int>{});
        check(expected<void const volatile, int>{});
        return test_result{test_result::succeed};
      }
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };
  }
  }  // namespace const_value_test

template<typename expected_return_type>
struct implicit_test_t
  {
  template<typename I>
  constexpr auto operator()(I && i) const noexcept -> expected_return_type
    {
    return std::forward<I>(i);
    }
  };

template<typename expected_return_type>
inline constexpr implicit_test_t<expected_return_type> implicit_test;

namespace expected_value_return_type_check
  {
consteval bool test_ref()
  {
  expected<int, int> v{};
  expected<void, int> v2{};
  return std::is_same_v<decltype(v.value()), int &> and std::is_same_v<decltype(*v), int &>
         and std::is_same_v<decltype(v2.value()), void> and std::is_same_v<decltype(*v2), void>;
  }

static_assert(test_ref());

consteval bool test_const_ref()
  {
  expected<int, int> const v{};
  return std::is_same_v<decltype(v.value()), int const &> and std::is_same_v<decltype(*v), int const &>;
  }

static_assert(test_const_ref());

consteval bool test_rref()
  {
  return std::is_same_v<decltype(expected<int, int>{}.value()), int &&>
         and std::is_same_v<decltype(*expected<int, int>{}), int &&>
         and std::is_same_v<decltype(expected<void, int>{}.value()), void>
         and std::is_same_v<decltype(*expected<void, int>{}), void>;
  }

static_assert(test_rref());

consteval bool test_const_rref()
  {
  return std::is_same_v<decltype(std::add_const_t<expected<int, int>>{}.value()), int const &&>
         and std::is_same_v<decltype(*std::add_const_t<expected<int, int>>{}), int const &&>;
  }

static_assert(test_const_rref());
  }  // namespace expected_value_return_type_check

namespace expected_error_return_type_check
  {
consteval bool test_ref()
  {
  expected<int, int> v{};
  expected<void, int> v2{};
  return std::is_same_v<decltype(v.error()), int &> and std::is_same_v<decltype(v2.error()), int &>;
  }

static_assert(test_ref());

consteval bool test_const_ref()
  {
  expected<int, int> const v{};
  expected<void, int> const v2{};
  return std::is_same_v<decltype(v.error()), int const &> and std::is_same_v<decltype(v2.error()), int const &>;
  }

static_assert(test_const_ref());

consteval bool test_rref()
  {
  return std::is_same_v<decltype(expected<int, int>{}.error()), int &&>
         and std::is_same_v<decltype(expected<void, int>{}.error()), int &&>;
  }

static_assert(test_rref());

consteval bool test_const_rref()
  {
  return std::is_same_v<decltype(std::add_const_t<expected<int, int>>{}.error()), int const &&>
         and std::is_same_v<decltype(std::add_const_t<expected<void, int>>{}.error()), int const &&>;
  }

static_assert(test_const_rref());
  }  // namespace expected_error_return_type_check

namespace unexpected_test
  {
static void do_test(test_result & result)
  {
  "unexpected_constr"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using unexpected_type = unexpected<error_type>;
        {
        unexpected un{error_type{}};
        static_assert(std::same_as<unexpected_type, decltype(un)>);
        }
        {
        unexpected un{static_cast<error_type>(2)};
        constexpr_test(un.error() == static_cast<error_type>(2));
        }
        {
        unexpected_type un{in_place, static_cast<error_type>(2)};
        constexpr_test(un.error() == static_cast<error_type>(2));
        }
        {
        unexpected const un{static_cast<error_type>(2)};
        constexpr_test(un.error() == static_cast<error_type>(2));
        }
        {
        constexpr_test(unexpected{static_cast<error_type>(2)}.error() == static_cast<error_type>(2));
        }
        {
        constexpr_test(
          std::add_const_t<unexpected_type>{static_cast<error_type>(2)}.error() == static_cast<error_type>(2)
        );
        }

      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };

  // a copy of a non-const lvalue takes the copy constructor; with the constructor of the error std::any held the copied
  // unexpected and copied it again without end
  "unexpected_copy_of_non_const"_test = []
  {
    // the test needs a non-const lvalue
    unexpected<std::any> source{in_place, 2};  // NOLINT(misc-const-correctness)
    unexpected<std::any> const copy{source};
    ut::expect(std::any_cast<int>(&copy.error()) != nullptr) << "the copy holds the unexpected instead of its error";
  };

  // a copy of expected with std::any as the error: the converting constructor of the same type is not considered
  "expected_copy_with_any_error"_test = []
  {
    expected<int, std::any> const source{unexpect, 2};
    expected<int, std::any> const copy{source};
    ut::expect(std::any_cast<int>(&copy.error()) != nullptr) << "the copy does not hold the error";
  };

  // what() of the base class comes from the header, or from source/expected.cc with the option CXX23_EXPECTED_STATIC
  "bad_expected_access_what"_test = []
  {
    expected<int, int> const source{unexpect, 2};
    try
      {
      static_cast<void>(source.value());
      ut::expect(false) << "no exception";
      }
    catch(bad_expected_access<void> const & exception)
      {
      // the exception the test expects; its text is checked
      ut::expect(std::string_view{exception.what()} == std::string_view{"access to expected value without value"})
        << "what() returned: " << exception.what();
      }
  };

  "unexpected_compare"_test = [&]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      constexpr_test(unexpected<int>{2} == unexpected<short>{short(2)});
      constexpr_test(unexpected<int>{2} != unexpected<short>{short(3)});
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };
  "unexpected_swap"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      unexpected<error_type> un1{error_type(1)};
      unexpected<error_type> un2{error_type(2)};
      un1.swap(un2);
      constexpr_test(un1.error() == error_type(2));
      constexpr_test(un2.error() == error_type(1));
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };
  }
  }  // namespace unexpected_test

namespace expected_test
  {
static void do_test(test_result & result)
  {
  "expected_constr"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using unexpected_type = unexpected<error_type>;
      using expected_type = expected<value_type, error_type>;
        {
        expected_type ex;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{});
        }
        {
        expected_type ex{value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type const sr{value_type{2}};
        expected_type ex{sr};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type const sr{in_place, value_type{2}};
        expected_type ex{sr};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type sr{in_place, value_type{2}};
        expected_type ex{std::move(sr)};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type ex{unexpect, error_type{4}};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type const ue{error_type{4}};
        expected_type ex{ue};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex{std::move(ue)};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type const ex{sr};
        constexpr_test(not ex.has_value(), "copy of an error: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error: another error");
        constexpr_test(sr.error() == error_type{4}, "the copy changed its source");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type const ex{std::move(sr)};
        constexpr_test(not ex.has_value(), "move of an error: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error: another error");
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };
  "expected_assignment"_test = [&]
    {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using unexpected_type = unexpected<error_type>;
      using expected_type = expected<value_type, error_type>;
        {
        expected_type const sr{value_type{2}};
        expected_type ex;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{});
        ex = sr;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type sr{value_type{2}};
        expected_type ex;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{});
        ex = std::move(sr);
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        unexpected_type const ue{error_type{4}};
        expected_type ex{value_type{2}};
        ex = ue;
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex{in_place, value_type{2}};
        ex = std::move(ue);
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex{unexpect, error_type{2}};
        ex = std::move(ue);
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type ue{unexpect, error_type{4}};
        expected_type ex{unexpect, error_type{2}};
        ex = std::move(ue);
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected<int, error_type> const sr{2};
        expected_type ex;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{});
        ex = sr;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        expected_type ue{unexpect, error_type{4}};
        ex = ue;
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected<int, error_type> sr{2};
        expected_type ex;
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{});
        ex = std::move(sr);
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        expected_type ue{unexpect, error_type{4}};
        ex = ue;
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type const sr{value_type{2}};
        expected_type ex{unexpect, error_type{3}};
        ex = sr;
        constexpr_test(ex.has_value(), "copy of a value over an error: no value");
        constexpr_test(ex.value() == value_type{2}, "copy of a value over an error: another value");
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type ex{value_type{2}};
        ex = sr;
        constexpr_test(not ex.has_value(), "copy of an error over a value: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error over a value: another error");
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type ex{unexpect, error_type{3}};
        ex = sr;
        constexpr_test(not ex.has_value(), "copy of an error over an error: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error over an error: another error");
        }
        {
        expected_type sr{value_type{2}};
        expected_type ex{unexpect, error_type{3}};
        ex = std::move(sr);
        constexpr_test(ex.has_value(), "move of a value over an error: no value");
        constexpr_test(ex.value() == value_type{2}, "move of a value over an error: another value");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type ex{value_type{2}};
        ex = std::move(sr);
        constexpr_test(not ex.has_value(), "move of an error over a value: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error over a value: another error");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type ex{unexpect, error_type{3}};
        ex = std::move(sr);
        constexpr_test(not ex.has_value(), "move of an error over an error: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error over an error: another error");
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test_dual<value_type_non_void_noexcept_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_noexcept_list, error_type_list>(fn_tmpl);
    };

  "expected_constr_convert"_test = [&]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      {
      expected<uint8_t, uint16_t> const ex1{uint8_t{2}};
      expected<int, int> ex2(ex1);
      constexpr_test(ex2.has_value());
      constexpr_test(ex2.value() == 2);
      constexpr_test(implicit_test<expected<int, int>>(ex1) == 2);
      }
      {
      expected<int, int> ex2(expected<uint8_t, uint16_t>{uint8_t{2}});
      constexpr_test(ex2.has_value());
      constexpr_test(ex2.value() == 2);
      constexpr_test(implicit_test<expected<int, int>>(expected<uint8_t, uint16_t>{uint8_t{2}}) == 2);
      }
      {
      unexpected const un{uint8_t(2)};
      expected<uint8_t, uint16_t> ex1{un};
      expected<int, int> ex2(ex1);
      constexpr_test(not ex2.has_value());
      constexpr_test(ex2.error() == 2);
      constexpr_test(implicit_test<expected<int, int>>(un).error() == 2);
      }
      {
      expected<uint8_t, uint16_t> ex1{unexpected(uint8_t(2))};
      expected<int, int> ex2(ex1);
      constexpr_test(not ex2.has_value());
      constexpr_test(ex2.error() == 2);
      constexpr_test(implicit_test<expected<int, int>>(unexpected(uint8_t(2))).error() == 2);
      }
      {
      uint8_t const val{2};
      expected<int, int> ex2(val);
      constexpr_test(ex2.has_value());
      constexpr_test(ex2.value() == 2);
      constexpr_test(implicit_test<expected<int, int>>(val) == 2);
      }
      {
      expected<int, int> ex2(uint8_t{2});
      constexpr_test(ex2.has_value());
      constexpr_test(ex2.value() == 2);
      constexpr_test(implicit_test<expected<int, int>>(uint8_t{2}) == 2);
      }
    return test_result{test_result::succeed};
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };
  "expected_constr_void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using unexpected_type = unexpected<error_type>;
      using expected_type = expected<void, error_type>;
        {
        expected_type ex;
        constexpr_test(ex.has_value());
        }
        {
        expected_type ex{in_place};
        constexpr_test(ex.has_value());
        }
        {
        expected_type const sr{in_place};
        expected_type ex{sr};
        constexpr_test(ex.has_value());
        }
        {
        expected_type sr{in_place};
        expected_type ex{std::move(sr)};
        constexpr_test(ex.has_value());
        }
        {
        expected_type ex{unexpect, error_type{4}};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type const ue{error_type{4}};
        expected_type ex{ue};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex{std::move(ue)};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type const ex{sr};
        constexpr_test(not ex.has_value(), "copy of an error: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error: another error");
        constexpr_test(sr.error() == error_type{4}, "the copy changed its source");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type const ex{std::move(sr)};
        constexpr_test(not ex.has_value(), "move of an error: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error: another error");
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };
  "expected_assignment_void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using unexpected_type = unexpected<error_type>;
      using expected_type = expected<void, error_type>;
        {
        expected_type const sr{in_place};
        expected_type ex;
        constexpr_test(ex.has_value());
        ex = sr;
        constexpr_test(ex.has_value());
        }
        {
        expected_type sr{in_place};
        expected_type ex;
        ex = std::move(sr);
        constexpr_test(ex.has_value());
        }
        {
        expected_type const sr{in_place};
        expected_type ex{unexpect, error_type{4}};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        ex = sr;
        constexpr_test(ex.has_value());
        }
        {
        expected_type sr{in_place};
        expected_type ex{unexpect, error_type{4}};
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        ex = std::move(sr);
        constexpr_test(ex.has_value());
        }
        {
        unexpected_type const ue{error_type{4}};
        expected_type ex;
        constexpr_test(ex.has_value());
        ex = ue;
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex;
        constexpr_test(ex.has_value());
        ex = std::move(ue);
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        unexpected_type ue{error_type{4}};
        expected_type ex{unexpect, error_type{2}};
        constexpr_test(not ex.has_value());
        ex = std::move(ue);
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type ex{in_place};
        unexpected_type ue{error_type{4}};
        constexpr_test(ex.has_value());
        ex = ue;
        constexpr_test(not ex.has_value());
        constexpr_test(ex.error() == error_type{4});
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type ex;
        ex = sr;
        constexpr_test(not ex.has_value(), "copy of an error over no error: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error over no error: another error");
        }
        {
        expected_type const sr{unexpect, error_type{4}};
        expected_type ex{unexpect, error_type{3}};
        ex = sr;
        constexpr_test(not ex.has_value(), "copy of an error over an error: no error");
        constexpr_test(ex.error() == error_type{4}, "copy of an error over an error: another error");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type ex;
        ex = std::move(sr);
        constexpr_test(not ex.has_value(), "move of an error over no error: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error over no error: another error");
        }
        {
        expected_type sr{unexpect, error_type{4}};
        expected_type ex{unexpect, error_type{3}};
        ex = std::move(sr);
        constexpr_test(not ex.has_value(), "move of an error over an error: no error");
        constexpr_test(ex.error() == error_type{4}, "move of an error over an error: another error");
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };
  
  "expected_operator->"_test = [&]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      using expected_type = expected<non_trivial_ptr_except, int>;
        {
        non_trivial_ptr_except v{2};
        expected_type ex{in_place, std::move(v)};
        constexpr_test(ex.has_value());
        constexpr_test(ex->value() == 2);
        }
        {
        non_trivial_ptr_except v{2};
        expected_type const ex{in_place, std::move(v)};
        constexpr_test(ex.has_value());
        constexpr_test(ex->value() == 2);
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  "expected_operator*"_test = [&]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, int>;
        {
        expected_type ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(*ex == value_type{2});
        }
        {
        expected_type const ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(*ex == value_type{2});
        }
        {
        expected_type ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(*std::move(ex) == value_type{2});
        }
        {
        constexpr_test(*std::add_const_t<expected_type>{in_place, value_type{2}} == value_type{2});
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<value_type_non_void_list>(fn_tmpl);
    result |= run_constexpr_test<value_type_non_void_list>(fn_tmpl);
  };

  "expected_operator_bool"_test = [&]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      {
      using expected_type = expected<int, int>;
      expected_type ex{in_place, 2};
      constexpr_test(static_cast<bool>(ex));
      }
      {
      using expected_type = expected<void, int>;
      expected_type ex{in_place};
      constexpr_test(static_cast<bool>(ex));
      }
      {
      using expected_type = expected<int, int>;
      expected_type ex{unexpect, 4};
      constexpr_test(not static_cast<bool>(ex));
      }
      {
      using expected_type = expected<void, int>;
      expected_type ex{unexpect, 4};
      constexpr_test(not static_cast<bool>(ex));
      }
    return test_result{test_result::succeed};
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  "expected_value()"_test = [&]
  {
    auto fn_tmpl = []<typename value_type>(value_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, int>;
        {
        expected_type ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type const ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(ex.value() == value_type{2});
        }
        {
        expected_type ex{in_place, value_type{2}};
        constexpr_test(ex.has_value());
        constexpr_test(std::move(ex).value() == value_type{2});
        }
        {
        constexpr_test(std::add_const_t<expected_type>{in_place, value_type{2}}.value() == value_type{2});
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<value_type_non_void_list>(fn_tmpl);
    result |= run_constexpr_test<value_type_non_void_list>(fn_tmpl);
  };

  "expected_value() void"_test = [&]
  {
    auto fn_tmpl = []() -> metatests::test_result
    {
      using expected_type = expected<void, int>;
        {
        expected_type const ex{in_place};
        constexpr_test(ex.has_value());
        ex.value();  // if throws not a valid const eval expresion
        }
        {
        expected_type ex{in_place};
        constexpr_test(ex.has_value());
        std::move(ex).value();  // if throws not a valid const eval expresion
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test(fn_tmpl);
    result |= run_constexpr_test(fn_tmpl);
  };

  "expected_error()"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      {
      using expected_type = expected<int, error_type>;
      expected_type ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      }
      {
      using expected_type = expected<int, error_type>;
      expected_type const ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      }
      {
      using expected_type = expected<int, error_type>;
      constexpr_test(expected_type{unexpect, error_type{4}}.error() == error_type{4});
      }
      {
      using expected_type = expected<int, error_type>;
      constexpr_test(std::add_const_t<expected_type>{unexpect, error_type{4}}.error() == error_type{4});
      }
      {
      using expected_type = expected<void, error_type>;
      expected_type ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      }
      {
      using expected_type = expected<void, error_type>;
      expected_type const ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      }
      {
      using expected_type = expected<void, error_type>;
      constexpr_test(expected_type{unexpect, error_type{4}}.error() == error_type{4});
      }
      {
      using expected_type = expected<void, error_type>;
      constexpr_test(std::add_const_t<expected_type>{unexpect, error_type{4}}.error() == error_type{4});
      }
    return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };

  "expected_emplace()"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      {
      using expected_type = expected<value_type, error_type>;
      expected_type ex{in_place, value_type{2}};
      constexpr_test(ex.has_value());
      constexpr_test(ex.value() == value_type{2});
      ex.emplace(value_type{4});
      constexpr_test(ex.has_value());
      constexpr_test(ex.value() == value_type{4});
      }
      {
      using expected_type = expected<value_type, error_type>;
      expected_type ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      ex.emplace(value_type{4});
      constexpr_test(ex.has_value());
      constexpr_test(ex.value() == value_type{4});
      }
    return test_result{test_result::succeed};
    };
    result |= run_consteval_test_dual<value_type_non_void_noexcept_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_noexcept_list, error_type_list>(fn_tmpl);
  };

  "expected_emplace() void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      {
      using expected_type = expected<void, error_type>;
      expected_type ex{in_place};
      constexpr_test(ex.has_value());
      ex.emplace();
      constexpr_test(ex.has_value());
      }
      {
      using expected_type = expected<void, error_type>;
      expected_type ex{unexpect, error_type{4}};
      constexpr_test(not ex.has_value());
      constexpr_test(ex.error() == error_type{4});
      ex.emplace();
      constexpr_test(ex.has_value());
      }
    return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };

  "expected_swap()"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      // exclude <non_trivial_ptr_except,non_trivial_ptr_except>
      if constexpr(
        not std::same_as<value_type, non_trivial_ptr_except> or not std::same_as<error_type, non_trivial_ptr_except>
      )
        {
        using expected_type = expected<value_type, error_type>;
          {
          expected_type ex1{in_place, value_type{2}};
          expected_type ex2{in_place, value_type{4}};
          constexpr_test(ex1.has_value());
          constexpr_test(ex2.has_value());
          constexpr_test(ex1.value() == value_type{2});
          constexpr_test(ex2.value() == value_type{4});
          ex1.swap(ex2);
          constexpr_test(ex1.has_value());
          constexpr_test(ex2.has_value());
          constexpr_test(ex1.value() == value_type{4});
          constexpr_test(ex2.value() == value_type{2});
          }
          {
          expected_type ex1{unexpect, error_type{2}};
          expected_type ex2{unexpect, error_type{4}};
          constexpr_test(not ex1.has_value());
          constexpr_test(not ex2.has_value());
          constexpr_test(ex1.error() == error_type{2});
          constexpr_test(ex2.error() == error_type{4});
          ex1.swap(ex2);
          constexpr_test(not ex1.has_value());
          constexpr_test(not ex2.has_value());
          constexpr_test(ex1.error() == error_type{4});
          constexpr_test(ex2.error() == error_type{2});
          }
          {
          expected_type ex1{in_place, value_type{2}};
          expected_type ex2{unexpect, error_type{4}};
          constexpr_test(ex1.has_value());
          constexpr_test(not ex2.has_value());
          constexpr_test(ex1.value() == value_type{2});
          constexpr_test(ex2.error() == error_type{4});
          ex1.swap(ex2);
          constexpr_test(not ex1.has_value());
          constexpr_test(ex2.has_value());
          constexpr_test(ex1.error() == error_type{4});
          constexpr_test(ex2.value() == value_type{2});
          }
          {
          expected_type ex2{in_place, value_type{2}};
          expected_type ex1{unexpect, error_type{4}};
          constexpr_test(ex2.has_value());
          constexpr_test(not ex1.has_value());
          constexpr_test(ex2.value() == value_type{2});
          constexpr_test(ex1.error() == error_type{4});
          ex2.swap(ex1);
          constexpr_test(not ex2.has_value());
          constexpr_test(ex1.has_value());
          constexpr_test(ex2.error() == error_type{4});
          constexpr_test(ex1.value() == value_type{2});
          }
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };

  "expected_swap() void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using expected_type = expected<void, error_type>;
        {
        expected_type ex1{in_place};
        expected_type ex2{in_place};
        constexpr_test(ex1.has_value());
        constexpr_test(ex2.has_value());
        ex1.swap(ex2);
        constexpr_test(ex1.has_value());
        constexpr_test(ex2.has_value());
        }
        {
        expected_type ex1{unexpect, error_type{2}};
        expected_type ex2{unexpect, error_type{4}};
        constexpr_test(not ex1.has_value());
        constexpr_test(not ex2.has_value());
        constexpr_test(ex1.error() == error_type{2});
        constexpr_test(ex2.error() == error_type{4});
        ex1.swap(ex2);
        constexpr_test(not ex1.has_value());
        constexpr_test(not ex2.has_value());
        constexpr_test(ex1.error() == error_type{4});
        constexpr_test(ex2.error() == error_type{2});
        }
        {
        expected_type ex1{in_place};
        expected_type ex2{unexpect, error_type{4}};
        constexpr_test(ex1.has_value());
        constexpr_test(not ex2.has_value());
        constexpr_test(ex2.error() == error_type{4});
        ex1.swap(ex2);
        constexpr_test(not ex1.has_value());
        constexpr_test(ex2.has_value());
        constexpr_test(ex1.error() == error_type{4});
        }
        {
        expected_type ex2{in_place};
        expected_type ex1{unexpect, error_type{4}};
        constexpr_test(ex2.has_value());
        constexpr_test(not ex1.has_value());
        constexpr_test(ex1.error() == error_type{4});
        ex2.swap(ex1);
        constexpr_test(not ex2.has_value());
        constexpr_test(ex1.has_value());
        constexpr_test(ex2.error() == error_type{4});
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };
  "expected_operator=="_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, error_type>;

      expected_type ex1{in_place, value_type{2}};
      expected_type ex2{in_place, value_type{4}};
      expected_type ex3{unexpect, error_type{2}};
      expected_type ex4{unexpect, error_type{4}};
      unexpected ux{error_type{4}};
      constexpr_test(ex1 == value_type{2});
      constexpr_test(ex2 == value_type{4});
      constexpr_test(ex2 != ex1);
      constexpr_test(ex2 != ex3);
      constexpr_test(ex3 != ex4);
      constexpr_test(ex3 == ex3);
      constexpr_test(ex3 != ux);
      constexpr_test(ex4 == ux);

      return test_result{test_result::succeed};
    };
    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };

  "expected_operator== void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using expected_type = expected<void, error_type>;
        {
        expected_type ex1{in_place};
        expected_type ex2{in_place};
        expected_type ex3{unexpect, error_type{2}};
        expected_type ex4{unexpect, error_type{4}};
        unexpected ux{error_type{4}};
        constexpr_test(ex1 == ex2);
        constexpr_test(ex2 != ex3);
        constexpr_test(ex3 != ex4);
        constexpr_test(ex3 == ex3);
        constexpr_test(ex3 != ux);
        constexpr_test(ex4 == ux);
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };

  "expected and_then"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, error_type>;
      auto f = [](value_type v) noexcept { return expected_type{in_place, ++v}; };
        {
        expected_type const ex{in_place, value_type{2}};
        auto res{ex.and_then([](value_type v) { return expected_type{in_place, ++v}; })};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{3});
        }
        {
        expected_type const ex{in_place, value_type{2}};
        auto res{ex.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{3});
        }
        {
        auto res{expected_type{in_place, value_type{2}}.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{3});
        }
        {
        expected_type const ex{unexpect, error_type{2}};
        auto res{ex.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
        {
        auto res{expected_type{unexpect, error_type{2}}.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };

  "expected and_then void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using expected_type = expected<void, error_type>;
      auto f = []() noexcept { return expected_type{in_place}; };
        {
        expected_type const ex{in_place};
        auto res{ex.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res.has_value());
        }
        {
        auto res{expected_type{in_place}.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res.has_value());
        }
        {
        auto res{expected_type{unexpect, error_type{2}}.and_then(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
      return test_result{test_result::succeed};
    };
    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };

  "expected or_else"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, error_type>;
      auto f = [](error_type v) noexcept { return expected_type{unexpect, ++v}; };
        {
        auto res{expected_type{unexpect, error_type{2}}.or_else(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected(error_type{3}));
        }
        {
        auto res{expected_type{in_place, value_type{2}}.or_else(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type(2));
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };

  "expected transform"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, error_type>;
      auto f = [](auto && v) noexcept
      {
        value_type vx{v};
        return ++vx;
      };
        {
        expected_type const ex{in_place, value_type{2}};
        auto res{ex.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{3});
        }
        {
        auto res{expected_type{in_place, value_type{2}}.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{3});
        }
        {
        expected_type const ex{unexpect, error_type{2}};
        auto res{ex.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
        {
        auto res{expected_type{unexpect, error_type{2}}.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };

  "expected transform void"_test = [&]
  {
    auto fn_tmpl = []<typename error_type>(error_type const *) -> metatests::test_result
    {
      using expected_type = expected<void, error_type>;
      auto f = []() noexcept {};
        {
        expected_type const ex{in_place};
        auto res{ex.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res.has_value());
        }
        {
        auto res{expected_type{in_place}.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res.has_value());
        }
        {
        expected_type const ex{unexpect, error_type{2}};
        auto res{ex.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
        {
        auto res{expected_type{unexpect, error_type{2}}.transform(f)};
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(2)});
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test<error_type_list>(fn_tmpl);
    result |= run_constexpr_test<error_type_list>(fn_tmpl);
  };
  // transform_error keeps a value and makes the error of the result from the error by the function: the result has
  // a value only when the source has one
  "expected transform_error"_test = [&]
  {
    auto fn_tmpl
      = []<typename value_type, typename error_type>(value_type const *, error_type const *) -> metatests::test_result
    {
      using expected_type = expected<value_type, error_type>;
      auto f = [](auto v) noexcept { return ++v; };
        {
        expected_type const ex{in_place, value_type{2}};
        auto res{ex.transform_error(f)};
        constexpr_test(res.has_value());
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{2});
        }
        {
        auto res{expected_type{in_place, value_type{2}}.transform_error(f)};
        constexpr_test(res.has_value());
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == value_type{2});
        }
        {
        expected_type const ex{unexpect, error_type{2}};
        auto res{ex.transform_error(f)};
        constexpr_test(not res.has_value());
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(3)});
        }
        {
        auto res{expected_type{unexpect, error_type{2}}.transform_error(f)};
        constexpr_test(not res.has_value());
        constexpr_test(std::same_as<decltype(res), expected_type>);
        constexpr_test(res == unexpected{error_type(3)});
        }
      return test_result{test_result::succeed};
    };

    result |= run_consteval_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
    result |= run_constexpr_test_dual<value_type_non_void_list, error_type_list>(fn_tmpl);
  };
  }
  }  // namespace expected_test

int main()
  {
  test_result result{test_result::succeed};
  unexpected_test::do_test(result);
  expected_test::do_test(result);
  relocation_test::do_test(result);
  const_value_test::do_test(result);

  return result ? EXIT_SUCCESS : EXIT_FAILURE;
  }
