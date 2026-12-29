// The class against the C++23 standard: the same cases pass with std::expected.
#include <cxx23/expected.h>
#include <boost/ut.hpp>
#include <any>
#include <concepts>
#include <functional>
#include <initializer_list>
#include <memory>
#include <new>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

using namespace boost::ut;
using cxx23::expected;
using cxx23::unexpect;
using cxx23::unexpected;

// Functions for the questions which operations a result has; they take anything and also nothing.
struct to_number_t
  {
  template<typename... Args>
  constexpr auto operator()(Args &&...) const noexcept -> int
    { return 1; }
  };

template<cxx23::concepts::is_expected result_type>
struct to_result_t
  {
  // Args: anything, as said above
  template<typename... Args>
  constexpr auto operator()(Args &&...) const noexcept -> result_type
    { return result_type{}; }
  };

template<typename X>
concept has_and_then = requires(X && x) {
  std::forward<X>(x).and_then(to_result_t<expected<int, typename std::remove_cvref_t<X>::error_type>>{});
};

template<typename X>
concept has_transform = requires(X && x) { std::forward<X>(x).transform(to_number_t{}); };

template<typename X>
concept has_or_else = requires(X && x) {
  std::forward<X>(x).or_else(to_result_t<expected<typename std::remove_cvref_t<X>::value_type, long>>{});
};

template<typename X>
concept has_transform_error = requires(X && x) { std::forward<X>(x).transform_error(to_number_t{}); };

template<typename X>
concept has_value_function = requires(X && x) { std::forward<X>(x).value(); };

template<typename X>
concept has_public_error_member = requires(X const & x) { x.error_; };

template<typename X, typename... Args>
concept has_emplace = requires(X & x, Args... args) { x.emplace(args...); };

// Not in an anonymous namespace: there the compiler reports the functions that only the traits use.
namespace expected_conformance
  {
// a public member error_: the type for which has_public_error_member holds
struct public_error_t
  {
  int error_{};
  };

inline void fail_when(bool fails)
  {
  if(fails)
    throw std::bad_alloc{};
  }

// A copy fails like the copy of a string without memory; a move never fails.
struct copy_fails_t
  {
  bool fails{true};

  copy_fails_t() = default;

  copy_fails_t(copy_fails_t const & other) : fails{other.fails} { fail_when(fails); }

  copy_fails_t(copy_fails_t &&) = default;

  auto operator=(copy_fails_t const & other) -> copy_fails_t &
    {
    fail_when(other.fails);
    fails = other.fails;
    return *this;
    }

  auto operator=(copy_fails_t &&) -> copy_fails_t & = default;

  ~copy_fails_t() = default;
  };

struct construction_fails_t
  {
  explicit construction_fails_t(int value) { fail_when(value != 0); }
  };

struct move_only_t
  {
  std::unique_ptr<int> value;
  };

struct transfers_t
  {
  int copies;
  int moves;
  };

// Counts its copies and moves.
struct counted_transfers_t
  {
  transfers_t * transfers;

  explicit counted_transfers_t(transfers_t & counter [[clang::lifetimebound]]) noexcept : transfers{&counter} {}

  counted_transfers_t(counted_transfers_t const & other) : transfers{other.transfers} { ++transfers->copies; }

  counted_transfers_t(counted_transfers_t && other) noexcept : transfers{other.transfers} { ++transfers->moves; }

  auto operator=(counted_transfers_t const &) -> counted_transfers_t & = default;
  auto operator=(counted_transfers_t &&) noexcept -> counted_transfers_t & = default;

  ~counted_transfers_t() = default;
  };

// Copies and moves, but not from a const temporary.
struct no_const_move_t
  {
  no_const_move_t() = default;
  no_const_move_t(no_const_move_t const &) = default;
  no_const_move_t(no_const_move_t &&) = default;
  no_const_move_t(no_const_move_t const &&) = delete;
  auto operator=(no_const_move_t const &) -> no_const_move_t & = default;
  auto operator=(no_const_move_t &&) -> no_const_move_t & = default;
  ~no_const_move_t() = default;
  };

// Counts the living objects; the move does not fail.
struct counted_t
  {
  int * living;

  explicit counted_t(int & counter [[clang::lifetimebound]]) noexcept : living{&counter} { ++*living; }

  counted_t(counted_t const & other) : living{other.living} { ++*living; }

  counted_t(counted_t && other) noexcept : living{other.living} { ++*living; }

  auto operator=(counted_t const &) -> counted_t & = default;
  auto operator=(counted_t &&) noexcept -> counted_t & = default;

  ~counted_t() { --*living; }
  };

struct every_move_may_fail_t
  {
  every_move_may_fail_t() = default;

  every_move_may_fail_t(every_move_may_fail_t const &) noexcept(false) {}

  every_move_may_fail_t(every_move_may_fail_t &&) noexcept(false) {}

  auto operator=(every_move_may_fail_t const &) -> every_move_may_fail_t & = default;
  auto operator=(every_move_may_fail_t &&) -> every_move_may_fail_t & = default;
  ~every_move_may_fail_t() = default;
  };

// The move fails when the object says so; it is told after the construction.
struct move_fails_t
  {
  bool fails{};

  move_fails_t() = default;

  move_fails_t(move_fails_t const &) = default;

  move_fails_t(move_fails_t && other) noexcept(false) : fails{other.fails} { fail_when(fails); }

  auto operator=(move_fails_t const &) -> move_fails_t & = default;
  auto operator=(move_fails_t &&) -> move_fails_t & = default;
  ~move_fails_t() = default;
  };

// The copy never fails, every move does.
struct copy_is_safe_t
  {
  int value;

  explicit copy_is_safe_t(int number) noexcept : value{number} {}

  copy_is_safe_t(copy_is_safe_t const & other) noexcept = default;

  copy_is_safe_t(copy_is_safe_t && other) noexcept(false) : value{other.value} { fail_when(true); }

  auto operator=(copy_is_safe_t const &) -> copy_is_safe_t & = delete;
  auto operator=(copy_is_safe_t &&) -> copy_is_safe_t & = delete;
  ~copy_is_safe_t() = default;
  };

// Built from a number, which fails for a negative one; the copy never fails, every move does. The const assignment from
// a number lets a const value of expected take a number. mutable: the const operator changes the object
struct built_may_fail_t
  {
  mutable int value;

  // the construction from a negative number throws on purpose: the test needs a value whose construction fails
  // NOLINTNEXTLINE(bugprone-unsafe-to-allow-exceptions)
  explicit built_may_fail_t(int number) noexcept(false) : value{number} { fail_when(number < 0); }

  built_may_fail_t(built_may_fail_t const & other) noexcept = default;

  built_may_fail_t(built_may_fail_t && other) noexcept(false) : value{other.value} { fail_when(true); }

  auto operator=(built_may_fail_t const &) -> built_may_fail_t & = delete;
  auto operator=(built_may_fail_t &&) -> built_may_fail_t & = delete;

  // the test needs an assignment of a const object, so the operator is const and returns a const reference
  // NOLINTNEXTLINE(misc-unconventional-assign-operator,cppcoreguidelines-c-copy-assignment-signature)
  auto operator=(int number) const noexcept -> built_may_fail_t const &
    {
    value = number;
    return *this;
    }

  ~built_may_fail_t() = default;
  };

// Records the first copy: 1 from a non-const object, 2 from a const object. The move records nothing.
struct copy_kind_t
  {
  int * first;

  explicit copy_kind_t(int & record [[clang::lifetimebound]]) noexcept : first{&record} {}

  // the test needs a constructor from a non-const object beside the copy constructor
  // NOLINTNEXTLINE(misc-non-copyable-objects,cppcoreguidelines-special-member-functions)
  copy_kind_t(copy_kind_t & other) noexcept : first{other.first}
    {
    if(*first == 0)
      *first = 1;
    }

  copy_kind_t(copy_kind_t const & other) noexcept : first{other.first}
    {
    if(*first == 0)
      *first = 2;
    }

  copy_kind_t(copy_kind_t && other) noexcept = default;
  auto operator=(copy_kind_t const &) -> copy_kind_t & = default;
  auto operator=(copy_kind_t &&) -> copy_kind_t & = default;
  ~copy_kind_t() = default;
  };

// Moves, but takes no assignment, so std::swap does not take it either.
struct no_assignment_t
  {
  no_assignment_t() = default;

  no_assignment_t(no_assignment_t const &) = delete;
  no_assignment_t(no_assignment_t &&) = default;
  auto operator=(no_assignment_t const &) -> no_assignment_t & = delete;
  auto operator=(no_assignment_t &&) -> no_assignment_t & = delete;
  ~no_assignment_t() = default;
  };

// Neither copies nor moves: a function can only build it at its place.
struct stays_in_place_t
  {
  int value;

  constexpr explicit stays_in_place_t(int number) noexcept : value{number} {}

  stays_in_place_t(stays_in_place_t const &) = delete;
  stays_in_place_t(stays_in_place_t &&) = delete;
  auto operator=(stays_in_place_t const &) -> stays_in_place_t & = delete;
  auto operator=(stays_in_place_t &&) -> stays_in_place_t & = delete;
  constexpr ~stays_in_place_t() = default;
  };

// The construction from a number does not fail, the assignment does.
struct assignment_fails_t
  {
  assignment_fails_t() = default;

  explicit(false) assignment_fails_t(int) noexcept {}

  auto operator=(int) -> assignment_fails_t &
    {
    fail_when(true);
    return *this;
    }
  };

struct own_swap_t
  {
  int value{};
  int swaps{};

  explicit own_swap_t(int number) noexcept : value{number} {}

  friend void swap(own_swap_t & left, own_swap_t & right) noexcept
    {
    std::swap(left.value, right.value);
    ++left.swaps;
    }
  };

struct from_list_t
  {
  std::size_t size;

  explicit from_list_t(std::initializer_list<int> list) noexcept : size{list.size()} {}
  };

struct only_from_number_t
  {
  int value;

  explicit only_from_number_t(int number) noexcept : value{number} {}
  };

// The move is not trivial and does not fail; the type declares relocation by copying the memory like the types of
// small_vectors, so cxx23::expected may move it that way. Counts the living objects.
struct relocated_t
  {
  int * living;
  int value;

  constexpr explicit relocated_t(int & counter [[clang::lifetimebound]], int number) noexcept :
      living{&counter},
      value{number}
    { ++*living; }

  constexpr relocated_t(relocated_t const & other) noexcept : living{other.living}, value{other.value} { ++*living; }

  constexpr relocated_t(relocated_t && other) noexcept : living{other.living}, value{other.value} { ++*living; }

  constexpr auto operator=(relocated_t const &) -> relocated_t & = default;
  constexpr auto operator=(relocated_t &&) noexcept -> relocated_t & = default;

  constexpr ~relocated_t() { --*living; }
  };

consteval auto adl_decl_trivially_relocatable(relocated_t const *) -> bool { return true; }

// Every move may fail and none does; usable in constant evaluation.
struct constant_move_may_fail_t
  {
  int value;

  constexpr explicit constant_move_may_fail_t(int number) noexcept : value{number} {}

  constexpr constant_move_may_fail_t(constant_move_may_fail_t const &) = default;

  constexpr constant_move_may_fail_t(constant_move_may_fail_t && other) noexcept(false) : value{other.value} {}

  constexpr auto operator=(constant_move_may_fail_t const &) -> constant_move_may_fail_t & = default;
  constexpr auto operator=(constant_move_may_fail_t &&) -> constant_move_may_fail_t & = default;
  constexpr ~constant_move_may_fail_t() = default;
  };
  }  // namespace expected_conformance

namespace
  {
// Tells how an operation passed its argument to the function.
struct category_t
  {
  constexpr auto operator()(int &) const noexcept -> int { return 1; }

  constexpr auto operator()(int const &) const noexcept -> int { return 2; }

  constexpr auto operator()(int &&) const noexcept -> int { return 3; }

  constexpr auto operator()(int const &&) const noexcept -> int { return 4; }
  };

template<cxx23::concepts::is_expected result_type>
struct category_as_value_t
  {
  constexpr auto operator()(auto && argument) const noexcept -> result_type
    { return result_type{category_t{}(std::forward<decltype(argument)>(argument))}; }
  };

// The four ways to call an operation of one object; true when each gives the number expected for it.
template<cxx23::concepts::is_expected X>
constexpr auto in_each_category(X const & source, std::invocable<X &> auto const & operation, int first, int step)
  -> bool
  {
  X object{source};
  X const constant{source};
  return operation(object) == first and operation(constant) == first + step
         and operation(std::move(object)) == first + 2 * step and operation(std::move(constant)) == first + 3 * step;
  }

using expected_conformance::assignment_fails_t;
using expected_conformance::built_may_fail_t;
using expected_conformance::constant_move_may_fail_t;
using expected_conformance::construction_fails_t;
using expected_conformance::copy_fails_t;
using expected_conformance::copy_is_safe_t;
using expected_conformance::copy_kind_t;
using expected_conformance::counted_t;
using expected_conformance::counted_transfers_t;
using expected_conformance::every_move_may_fail_t;
using expected_conformance::from_list_t;
using expected_conformance::move_fails_t;
using expected_conformance::move_only_t;
using expected_conformance::no_assignment_t;
using expected_conformance::no_const_move_t;
using expected_conformance::only_from_number_t;
using expected_conformance::own_swap_t;
using expected_conformance::relocated_t;
using expected_conformance::stays_in_place_t;
using expected_conformance::transfers_t;

// Storage without an object; the test builds it, relocates it to other storage and destroys it there. T without a
// concept: any object type, the test chooses it.
template<typename T>
struct storage_t
  {
    union {
    T object;
    };

  // neither the constructor nor the destructor touches the object
  storage_t() noexcept {}  // NOLINT(modernize-use-equals-default)

  storage_t(storage_t const &) = delete;
  storage_t(storage_t &&) = delete;
  auto operator=(storage_t const &) -> storage_t & = delete;
  auto operator=(storage_t &&) -> storage_t & = delete;

  ~storage_t() {}  // NOLINT(modernize-use-equals-default)
  };

using text_t = expected<std::string, int>;
using number_t = expected<int, int>;
using nothing_t = expected<void, int>;
using copied_text_t = expected<std::string, std::error_code>;
using copied_number_t = expected<int, std::error_code>;

static_assert(std::is_trivially_copy_constructible_v<copied_number_t>);
static_assert(std::is_trivially_destructible_v<copied_number_t>);
static_assert(not std::is_nothrow_copy_constructible_v<copied_text_t>);
static_assert(std::is_nothrow_move_constructible_v<copied_text_t>);
static_assert(std::is_copy_assignable_v<copied_text_t>);
static_assert(not std::is_copy_constructible_v<expected<move_only_t, int>>);
static_assert(not std::is_copy_assignable_v<expected<move_only_t, int>>);
static_assert(std::is_copy_assignable_v<unexpected<int>>);
static_assert(std::is_move_assignable_v<unexpected<move_only_t>>);
static_assert(not std::is_copy_assignable_v<unexpected<move_only_t>>);

// The constructor from a list exists only when the error takes the list.
static_assert(std::is_constructible_v<unexpected<std::vector<int>>, std::in_place_t, std::initializer_list<int>>);
static_assert(not std::is_constructible_v<unexpected<int>, std::in_place_t, std::initializer_list<int>>);
static_assert(
  not std::is_constructible_v<unexpected<std::vector<int>>, std::in_place_t, std::initializer_list<move_only_t>>
);

static_assert(
  []
  {
    number_t result{1};
    result = unexpected{2};
    return result.error() == 2;
  }()
);

// The question whether expected swaps has an answer and not an error of the compiler.
static_assert(std::is_swappable_v<expected<int, int>>);
static_assert(std::is_swappable_v<expected<void, int>>);
static_assert(not std::is_swappable_v<expected<no_assignment_t, int>>);
static_assert(not std::is_swappable_v<expected<int, no_assignment_t>>);
static_assert(not std::is_swappable_v<expected<void, no_assignment_t>>);
static_assert(not std::is_swappable_v<expected<every_move_may_fail_t, every_move_may_fail_t>>);

// A const temporary gives a const value and a const error: an operation that has to pass on a type that only moves is
// not there, and the question about it is not an error of the compiler.
static_assert(has_and_then<expected<int, move_only_t>>);
static_assert(not has_and_then<expected<int, move_only_t> const>);
static_assert(not has_and_then<expected<int, move_only_t> &>);
static_assert(has_and_then<expected<int, int> const>);
static_assert(has_and_then<expected<void, move_only_t>>);
static_assert(not has_and_then<expected<void, move_only_t> const>);
static_assert(has_and_then<expected<void, int> const>);
static_assert(has_transform<expected<int, move_only_t>>);
static_assert(not has_transform<expected<int, move_only_t> const>);
static_assert(not has_transform<expected<int, move_only_t> &>);
static_assert(has_transform<expected<int, int> const>);
static_assert(has_transform<expected<void, move_only_t>>);
static_assert(not has_transform<expected<void, move_only_t> const>);
static_assert(has_transform<expected<void, int> const>);
static_assert(has_or_else<expected<move_only_t, int>>);
static_assert(not has_or_else<expected<move_only_t, int> const>);
static_assert(not has_or_else<expected<move_only_t, int> &>);
static_assert(has_or_else<expected<int, int> const>);
static_assert(has_or_else<expected<void, move_only_t> const>);
static_assert(has_transform_error<expected<move_only_t, int>>);
static_assert(not has_transform_error<expected<move_only_t, int> const>);
static_assert(not has_transform_error<expected<move_only_t, int> &>);
static_assert(not has_transform_error<expected<move_only_t, int> const &>);
static_assert(has_transform_error<expected<int, int> const>);
static_assert(has_transform_error<expected<void, move_only_t> const>);

// value() throws an exception with the error and an exception has to copy: no category takes an error that only moves.
static_assert(has_value_function<expected<move_only_t, int>>);
static_assert(has_value_function<expected<int, int> &>);
static_assert(has_value_function<expected<int, int> const &>);
static_assert(has_value_function<expected<int, int>>);
static_assert(has_value_function<expected<int, int> const>);
static_assert(not has_value_function<expected<int, move_only_t> &>);
static_assert(not has_value_function<expected<int, move_only_t> const &>);
static_assert(not has_value_function<expected<int, move_only_t>>);
static_assert(not has_value_function<expected<int, move_only_t> const>);
static_assert(has_value_function<expected<int, no_const_move_t>>);
// a const temporary whose error cannot be built from E const && takes value() const & and copies the error
static_assert(std::is_same_v<decltype(std::declval<expected<int, no_const_move_t> const>().value()), int const &>);
static_assert(has_value_function<expected<void, int> const &>);
static_assert(has_value_function<expected<void, int>>);
static_assert(not has_value_function<expected<void, move_only_t> const &>);
static_assert(not has_value_function<expected<void, move_only_t>>);

// The error of the exception is reached only through error().
static_assert(not has_public_error_member<cxx23::bad_expected_access<int>>);
static_assert(has_public_error_member<expected_conformance::public_error_t>);

// A comparison with an error does not throw when the comparison of the errors does not.
static_assert(noexcept(std::declval<number_t const &>() == std::declval<unexpected<int> const &>()));
static_assert(noexcept(std::declval<nothing_t const &>() == std::declval<unexpected<int> const &>()));

// Copy and move assignment: both types take them and the move of one of the types cannot throw.
static_assert(std::is_copy_assignable_v<expected<every_move_may_fail_t, int>>);
static_assert(std::is_copy_assignable_v<expected<int, every_move_may_fail_t>>);
static_assert(not std::is_copy_assignable_v<expected<every_move_may_fail_t, every_move_may_fail_t>>);
static_assert(not std::is_copy_assignable_v<expected<no_assignment_t, int>>);
static_assert(not std::is_copy_assignable_v<expected<int, no_assignment_t>>);
static_assert(not std::is_copy_assignable_v<expected<void, no_assignment_t>>);
static_assert(std::is_copy_assignable_v<expected<void, every_move_may_fail_t>>);
static_assert(std::is_move_assignable_v<expected<move_only_t, int>>);
static_assert(std::is_move_assignable_v<expected<void, move_only_t>>);
static_assert(std::is_move_assignable_v<expected<every_move_may_fail_t, int>>);
static_assert(not std::is_move_assignable_v<expected<every_move_may_fail_t, every_move_may_fail_t>>);
static_assert(not std::is_move_assignable_v<expected<no_assignment_t, int>>);
static_assert(not std::is_move_assignable_v<expected<int, no_assignment_t>>);
static_assert(not std::is_move_assignable_v<expected<void, no_assignment_t>>);

// Assignment of a value and of an error.
static_assert(std::is_assignable_v<number_t &, long>);
static_assert(not std::is_assignable_v<number_t &, std::string>);
static_assert(not std::is_assignable_v<expected<no_assignment_t, int> &, no_assignment_t>);
static_assert(
  not std::is_assignable_v<expected<every_move_may_fail_t, every_move_may_fail_t> &, every_move_may_fail_t>
);
static_assert(std::is_assignable_v<number_t &, unexpected<long>>);
static_assert(std::is_assignable_v<number_t &, unexpected<long> const &>);
static_assert(not std::is_assignable_v<number_t &, unexpected<std::string>>);
static_assert(not std::is_assignable_v<number_t &, unexpected<std::string> const &>);
static_assert(not std::is_assignable_v<nothing_t &, unexpected<std::string>>);
static_assert(
  not std::is_assignable_v<expected<every_move_may_fail_t, every_move_may_fail_t> &, unexpected<every_move_may_fail_t>>
);
static_assert(not std::is_assignable_v<
              expected<every_move_may_fail_t, every_move_may_fail_t> &,
              unexpected<every_move_may_fail_t> const &>);

// emplace destroys the old object first, so it takes only a construction that cannot throw.
static_assert(has_emplace<number_t, int>);
static_assert(not has_emplace<number_t, std::string>);
static_assert(not has_emplace<expected<construction_fails_t, int>, int>);
static_assert(has_emplace<expected<from_list_t, int>, std::initializer_list<int>>);
static_assert(not has_emplace<expected<std::vector<int>, int>, std::initializer_list<int>>);

// An explicit constructor of the value or of the error stays explicit.
static_assert(std::is_convertible_v<int, expected<long, int>>);
static_assert(std::is_constructible_v<expected<only_from_number_t, int>, int>);
static_assert(not std::is_convertible_v<int, expected<only_from_number_t, int>>);
static_assert(std::is_convertible_v<unexpected<int>, number_t>);
static_assert(std::is_constructible_v<expected<int, only_from_number_t>, unexpected<int>>);
static_assert(not std::is_convertible_v<unexpected<int>, expected<int, only_from_number_t>>);
static_assert(not std::is_convertible_v<unexpected<int> const &, expected<int, only_from_number_t>>);
static_assert(std::is_constructible_v<expected<void, only_from_number_t>, unexpected<int>>);
static_assert(not std::is_convertible_v<unexpected<int>, expected<void, only_from_number_t>>);
static_assert(not std::is_convertible_v<unexpected<int> const &, expected<void, only_from_number_t>>);
static_assert(std::is_convertible_v<number_t, expected<long, long>>);
static_assert(std::is_constructible_v<expected<only_from_number_t, int>, number_t>);
static_assert(not std::is_convertible_v<number_t, expected<only_from_number_t, int>>);
static_assert(not std::is_convertible_v<number_t const &, expected<only_from_number_t, int>>);
static_assert(not std::is_convertible_v<number_t, expected<int, only_from_number_t>>);
static_assert(std::is_constructible_v<expected<void, only_from_number_t>, nothing_t>);
static_assert(not std::is_convertible_v<nothing_t, expected<void, only_from_number_t>>);
static_assert(not std::is_convertible_v<nothing_t const &, expected<void, only_from_number_t>>);

// The copy, the move and the destructor are trivial exactly when those of both types are.
static_assert(std::is_trivially_move_constructible_v<number_t>);
static_assert(std::is_trivially_copy_constructible_v<nothing_t>);
static_assert(std::is_trivially_move_constructible_v<nothing_t>);
static_assert(std::is_trivially_destructible_v<nothing_t>);
static_assert(not std::is_trivially_copy_constructible_v<text_t>);
static_assert(not std::is_trivially_move_constructible_v<text_t>);
static_assert(not std::is_trivially_destructible_v<text_t>);
static_assert(not std::is_trivially_copy_constructible_v<expected<int, std::string>>);
static_assert(not std::is_trivially_move_constructible_v<expected<int, std::string>>);
static_assert(not std::is_trivially_destructible_v<expected<int, std::string>>);
static_assert(not std::is_trivially_copy_constructible_v<expected<void, std::string>>);
static_assert(not std::is_trivially_move_constructible_v<expected<void, std::string>>);
static_assert(not std::is_trivially_destructible_v<expected<void, std::string>>);

// noexcept follows both types.
static_assert(std::is_nothrow_copy_constructible_v<number_t>);
static_assert(not std::is_nothrow_copy_constructible_v<expected<int, std::string>>);
static_assert(not std::is_nothrow_copy_constructible_v<expected<void, std::string>>);
static_assert(not std::is_nothrow_move_constructible_v<expected<every_move_may_fail_t, int>>);
static_assert(not std::is_nothrow_move_constructible_v<expected<int, every_move_may_fail_t>>);
static_assert(std::is_nothrow_move_constructible_v<expected<void, std::string>>);
static_assert(not std::is_nothrow_move_constructible_v<expected<void, every_move_may_fail_t>>);
static_assert(std::is_nothrow_move_assignable_v<text_t>);
static_assert(not std::is_nothrow_copy_assignable_v<text_t>);
static_assert(not std::is_nothrow_move_assignable_v<expected<void, every_move_may_fail_t>>);
static_assert(std::is_nothrow_default_constructible_v<number_t>);
static_assert(not std::is_nothrow_swappable_v<expected<int, every_move_may_fail_t>>);
static_assert(not std::is_nothrow_swappable_v<expected<void, every_move_may_fail_t>>);

// The default constructor builds a value, so only the value type decides.
static_assert(not std::is_default_constructible_v<expected<only_from_number_t, int>>);
static_assert(std::is_default_constructible_v<expected<int, only_from_number_t>>);
static_assert(std::is_nothrow_default_constructible_v<expected<void, only_from_number_t>>);

// A type that neither copies nor moves is a value and an error; the expected with it stays in place too.
static_assert(not std::is_copy_constructible_v<expected<stays_in_place_t, int>>);
static_assert(not std::is_move_constructible_v<expected<stays_in_place_t, int>>);
static_assert(not std::is_copy_assignable_v<expected<stays_in_place_t, int>>);
static_assert(not std::is_move_assignable_v<expected<stays_in_place_t, int>>);
static_assert(not std::is_swappable_v<expected<stays_in_place_t, int>>);
static_assert(not std::is_move_constructible_v<expected<int, stays_in_place_t>>);
static_assert(not std::is_move_assignable_v<expected<int, stays_in_place_t>>);
static_assert(not std::is_move_constructible_v<expected<void, stays_in_place_t>>);
static_assert(not std::is_move_assignable_v<expected<void, stays_in_place_t>>);
static_assert(not std::is_swappable_v<expected<void, stays_in_place_t>>);
static_assert(expected<stays_in_place_t, int>{std::in_place, 3}->value == 3);
static_assert(expected<int, stays_in_place_t>{unexpect, 4}.error().value == 4);
static_assert(expected<void, stays_in_place_t>{unexpect, 5}.error().value == 5);

// A const value is built and read, but neither assigned nor swapped.
static_assert(not std::is_copy_assignable_v<expected<int const, int>>);
static_assert(not std::is_move_assignable_v<expected<int const, int>>);
static_assert(not std::is_assignable_v<expected<int const, int> &, int>);
static_assert(not std::is_swappable_v<expected<int const, int>>);
static_assert(std::is_assignable_v<expected<int const, int> &, unexpected<int>>);

// Relocation does not change what may throw.
static_assert(std::is_nothrow_swappable_v<expected<relocated_t, relocated_t>>);
static_assert(std::is_nothrow_swappable_v<expected<void, relocated_t>>);
static_assert(not std::is_nothrow_move_assignable_v<expected<move_fails_t, relocated_t>>);
static_assert(not std::is_nothrow_assignable_v<expected<relocated_t, move_fails_t> &, unexpected<move_fails_t>>);

// In constant evaluation the same results without relocation.
static_assert(
  []
  {
    int living{};
    bool swapped{};
      {
      expected<relocated_t, relocated_t> left{std::in_place, living, 1};
      expected<relocated_t, relocated_t> right{unexpect, living, 2};
      left.swap(right);
      swapped = not left.has_value() and left.error().value == 2 and right.value().value == 1 and living == 2;
      }
    return swapped and living == 0;
  }()
);

static_assert(
  []
  {
    int living{};
    bool swapped{};
      {
      expected<void, relocated_t> left{};
      expected<void, relocated_t> right{unexpect, living, 3};
      left.swap(right);
      swapped = not left.has_value() and left.error().value == 3 and right.has_value() and living == 1;
      }
    return swapped and living == 0;
  }()
);

static_assert(
  []
  {
    int living{};
    bool assigned{};
      {
      expected<constant_move_may_fail_t, relocated_t> target{unexpect, living, 4};
      target = expected<constant_move_may_fail_t, relocated_t>{std::in_place, 7};
      assigned = target.has_value() and target.value().value == 7 and living == 0;
      }
    return assigned and living == 0;
  }()
);

suite<"expected: exceptions reach the caller"> const exceptions_suite{
  []
  {
    "copy of a value"_test = []
    {
      expected<copy_fails_t, int> const source;
      expect(throws<std::bad_alloc>([&source] { expected<copy_fails_t, int> const copy{source}; })) << "no exception";
    };

    "copy of an error"_test = []
    {
      expected<int, copy_fails_t> const source{unexpect};
      expect(throws<std::bad_alloc>([&source] { expected<int, copy_fails_t> const copy{source}; })) << "no exception";
    };

    "copy of an error without a value type"_test = []
    {
      expected<void, copy_fails_t> const source{unexpect};
      expect(throws<std::bad_alloc>([&source] { expected<void, copy_fails_t> const copy{source}; })) << "no exception";
    };

    "construction in place"_test = []
    {
      expect(throws<std::bad_alloc>([] { expected<construction_fails_t, int> const result{std::in_place, 1}; }))
        << "no exception of the value";
      expect(throws<std::bad_alloc>([] { expected<int, construction_fails_t> const result{unexpect, 1}; }))
        << "no exception of the error";
      expect(throws<std::bad_alloc>([] { expected<void, construction_fails_t> const result{unexpect, 1}; }))
        << "no exception of the error without a value type";
    };

    "construction of unexpected"_test = []
    {
      expect(throws<std::bad_alloc>([] { unexpected<construction_fails_t> const error{1}; })) << "no exception";
      expect(throws<std::bad_alloc>([] { unexpected<construction_fails_t> const error{std::in_place, 1}; }))
        << "no exception in place";
    };

    "a failed assignment keeps the old error"_test = []
    {
      expected<copy_fails_t, int> target{unexpect, 1};
      expected<copy_fails_t, int> const source;
      expect(throws<std::bad_alloc>([&target, &source] { target = source; })) << "no exception";
      expect(fatal(not target.has_value())) << "the error is lost";
      expect(target.error() == 1_i) << "error" << target.error();
    };

    "a failed assignment of an error keeps the old value"_test = []
    {
      int living{};
        {
        expected<counted_t, move_fails_t> target{std::in_place, living};
        unexpected<move_fails_t> source{move_fails_t{}};
        source.error().fails = true;
        expect(throws<std::bad_alloc>([&target, &source] { target = std::move(source); })) << "no exception";
        expect(fatal(target.has_value())) << "the value is lost";
        expect(target->living == &living) << "another value";
        expect(living == 1_i) << "living values after the exception" << living;
        }
      expect(living == 0_i) << "living values" << living;
    };

    "a failed swap keeps the value and the error"_test = []
    {
      int living{};
        {
        expected<counted_t, move_fails_t> left{std::in_place, living};
        expected<counted_t, move_fails_t> right{unexpect};
        right.error().fails = true;
        expect(throws<std::bad_alloc>([&left, &right] { left.swap(right); })) << "no exception";
        expect(fatal(left.has_value() and not right.has_value())) << "the states changed";
        expect(left->living == &living and right.error().fails) << "another value or error";
        expect(living == 1_i) << "living values after the exception" << living;
        }
      expect(living == 0_i) << "living values" << living;
    };

    "a failed swap keeps the value whose move fails and the error"_test = []
    {
      int living{};
        {
        expected<move_fails_t, counted_t> left{std::in_place};
        expected<move_fails_t, counted_t> right{unexpect, living};
        left->fails = true;
        expect(throws<std::bad_alloc>([&left, &right] { left.swap(right); })) << "no exception";
        expect(fatal(left.has_value() and not right.has_value())) << "the states changed";
        expect(left->fails and right.error().living == &living) << "another value or error";
        expect(throws<std::bad_alloc>([&left, &right] { right.swap(left); })) << "no exception in the other order";
        expect(fatal(left.has_value() and not right.has_value())) << "the states changed in the other order";
        expect(living == 1_i) << "living errors after the exceptions" << living;
        left->fails = false;
        left.swap(right);
        expect(not left.has_value() and right.has_value()) << "not swapped without an exception";
        expect(living == 1_i) << "living errors after the swap" << living;
        }
      expect(living == 0_i) << "living errors" << living;
    };

    "a failed swap without a value type keeps the error"_test = []
    {
      expected<void, move_fails_t> left;
      expected<void, move_fails_t> right{unexpect};
      right.error().fails = true;
      expect(throws<std::bad_alloc>([&left, &right] { left.swap(right); })) << "no exception";
      expect(fatal(left.has_value() and not right.has_value())) << "the states changed";
      expect(throws<std::bad_alloc>([&left, &right] { right.swap(left); })) << "no exception in the other order";
      expect(fatal(left.has_value() and not right.has_value())) << "the states changed in the other order";
      expect(right.error().fails) << "another error";
    };

    "a failed assignment of a value keeps an error that does not relocate"_test = []
    {
      int living{};
        {
        expected<move_fails_t, counted_t> target{unexpect, living};
        expected<move_fails_t, counted_t> source{std::in_place};
        source->fails = true;
        expect(throws<std::bad_alloc>([&target, &source] { target = std::move(source); })) << "no exception";
        expect(fatal(not target.has_value())) << "the error is lost";
        expect(target.error().living == &living) << "another error";
        expect(living == 1_i) << "living errors after the exception" << living;
        target = expected<move_fails_t, counted_t>{std::in_place};
        expect(target.has_value()) << "no value without an exception";
        expect(living == 0_i) << "living errors after the assignment" << living;
        }
      expect(living == 0_i) << "living errors" << living;
    };

    "a failed assignment without a value type keeps the state"_test = []
    {
      expected<void, copy_fails_t> target;
      expected<void, copy_fails_t> const source{unexpect};
      expect(throws<std::bad_alloc>([&target, &source] { target = source; })) << "no exception";
      expect(target.has_value()) << "the state changed";
    };

    "an assignment of an error copies a const value out of the way"_test = []
    {
      expected<copy_is_safe_t const, move_fails_t> target{std::in_place, 5};
      unexpected<move_fails_t> source{std::in_place};
      source.error().fails = true;
      expect(throws<std::bad_alloc>([&target, &source] { target = std::move(source); })) << "no exception";
      expect(fatal(target.has_value())) << "the value is lost";
      expect(target->value == 5_i) << "value" << target->value;
      target = unexpected<move_fails_t>{std::in_place};
      expect(not target.has_value()) << "no error";
    };

    "a move-only const value is built from braces"_test = []
    {
      // parentheses around the braces on purpose: the case is a braced argument {nullptr}, which only the default
      // U = std::remove_cv_t<T> of the converting constructor turns into a std::unique_ptr<int>
      expected<std::unique_ptr<int> const, int> const from_braces({nullptr});
      expect(fatal(from_braces.has_value())) << "no value";
      expect(*from_braces == nullptr) << "another value";
    };

    "an assignment of a value in place of an error builds a const value aside and copies it"_test = []
    {
      expected<built_may_fail_t const, move_fails_t> target{unexpect};
      target = 5;
      expect(fatal(target.has_value())) << "no value";
      expect(target->value == 5_i) << "value" << target->value;
      target = 6;
      expect(target->value == 6_i) << "value after the const assignment" << target->value;
      expected<built_may_fail_t const, move_fails_t> failing{unexpect};
      expect(throws<std::bad_alloc>([&failing] { failing = -1; })) << "no exception";
      expect(not failing.has_value()) << "the error is lost";
    };

    "assignment of an error that fails"_test = []
    {
      expected<int, assignment_fails_t> target{unexpect};
      expect(throws<std::bad_alloc>([&target] { target = unexpected{1}; })) << "no exception";
      expect(not target.has_value()) << "the state changed";
    };

    "the exception has the error and not a list with it"_test = []
    {
      expected<int, std::vector<std::any>> const result{unexpect, 2U, std::any{1}};
      try
        {
        static_cast<void>(result.value());
        expect(false) << "no exception";
        }
      catch(cxx23::bad_expected_access<std::vector<std::any>> const & exception)
        {
        // the exception the test expects; its error is checked
        expect(exception.error().size() == 2_ul) << "size" << exception.error().size();
        }
    };

    "value() of a non-const object copies the error as a const object"_test = []
    {
      int first{};
      expected<int, copy_kind_t> result{unexpect, first};
      expect(throws<cxx23::bad_expected_access<copy_kind_t>>([&result] { static_cast<void>(result.value()); }))
        << "no exception";
      expect(first == 2_i) << "the first copy of the error" << first;
    };

    "value() of each category throws the error"_test = []
    {
      auto const thrown_error{
        [](auto && x) -> int
        {
          try
            {
            static_cast<void>(std::forward<decltype(x)>(x).value());
            }
          catch(cxx23::bad_expected_access<int> const & exception)
            {
            // the exception the test expects; the operation returns its error
            return exception.error();
            }
          return 0;
        }
      };
      auto const thrown_nothing{
        [](auto && x) -> int
        {
          try
            {
            std::forward<decltype(x)>(x).value();
            }
          catch(cxx23::bad_expected_access<int> const & exception)
            {
            // the exception the test expects; the operation returns its error
            return exception.error();
            }
          return 0;
        }
      };
      expect(in_each_category(number_t{unexpect, 3}, thrown_error, 3, 0)) << "with a value type";
      expect(in_each_category(nothing_t{unexpect, 3}, thrown_nothing, 3, 0)) << "without a value type";
    };

    "value() of a temporary moves the error to the exception"_test = []
    {
      transfers_t with_value{};
      try
        {
        static_cast<void>(expected<int, counted_transfers_t>{unexpect, with_value}.value());
        expect(false) << "no exception";
        }
      catch(cxx23::bad_expected_access<counted_transfers_t> const & exception)
        {
        // the exception the test expects; its error has to come from the object
        expect(exception.error().transfers == &with_value) << "another error";
        }
      expect(with_value.copies == 0_i) << "copies" << with_value.copies;
      expect(with_value.moves > 0_i) << "moves" << with_value.moves;

      transfers_t without_value{};
      try
        {
        expected<void, counted_transfers_t>{unexpect, without_value}.value();
        expect(false) << "no exception";
        }
      catch(cxx23::bad_expected_access<counted_transfers_t> const & exception)
        {
        // the exception the test expects; its error has to come from the object
        expect(exception.error().transfers == &without_value) << "another error";
        }
      expect(without_value.copies == 0_i) << "copies" << without_value.copies;
      expect(without_value.moves > 0_i) << "moves" << without_value.moves;
    };

    "value() without a value"_test = []
    {
      expect(
        throws<cxx23::bad_expected_access<int>>(
          []
          {
            number_t const result{unexpect, 3};
            static_cast<void>(result.value());
          }
        )
      ) << "no exception of the class";
      expect(
        throws<std::exception>(
          []
          {
            nothing_t const result{unexpect, 3};
            result.value();
          }
        )
      ) << "no std::exception";
    };
  }
};

suite<"expected: construction and assignment"> const construction_suite{
  []
  {
    "in place with any number of arguments"_test = []
    {
      expect(text_t{std::in_place}.value().empty()) << "no arguments";
      expect(text_t{std::in_place, 3U, 'A'}.value() == "AAA") << "two arguments";
      expect(expected<int, std::string>{unexpect, 3U, 'A'}.error() == "AAA") << "two arguments of the error";
      expect(expected<std::vector<int>, int>{std::in_place, {1, 2}}.value().size() == 2_ul) << "a list";
      expect(expected<int, std::vector<int>>{unexpect, {1, 2, 3}}.error().size() == 3_ul) << "a list of the error";
      expect(expected<void, std::vector<int>>{unexpect, {1, 2, 3}}.error().size() == 3_ul)
        << "a list of the error without a value type";
    };

    "unexpected in place takes a constructor and not a list"_test = []
    {
      unexpected<std::string> const error{std::in_place, 3U, 'A'};
      expect(error.error() == "AAA") << error.error();
    };

    "unexpected in place takes a list"_test = []
    {
      unexpected<std::vector<int>> const error{std::in_place, {1, 2, 3}};
      expect(error.error().size() == 3_ul) << "size" << error.error().size();
    };

    "assignment in the same state assigns and does not build"_test = []
    {
      expected<long, long> value{1};
      value = 5;
      expect(value.value() == 5_l) << "value" << value.value();
      expected<own_swap_t, int> object{std::in_place, 1};
      object = own_swap_t{2};
      expect(object->value == 2_i) << "value of a class" << object->value;
      expected<int, long> failed{unexpect, 1};
      unexpected<int> const error{6};
      failed = error;
      expect(failed.error() == 6_l) << "error" << failed.error();
      expected<void, long> nothing{unexpect, 1};
      nothing = error;
      expect(nothing.error() == 6_l) << "error without a value type" << nothing.error();
    };

    "conversion of another expected"_test = []
    {
      expect(expected<long, long>{number_t{1}}.value() == 1_l) << "a value";
      expect(expected<long, long>{number_t{unexpect, 4}}.error() == 4_l) << "an error";
      expect(expected<void, long>{nothing_t{unexpect, 4}}.error() == 4_l) << "an error without a value type";
    };

    "conversion with an error that only moves"_test = []
    {
      using source_t = expected<int, std::unique_ptr<int>>;
      using target_t = expected<long, std::unique_ptr<int const>>;
      expect(target_t{source_t{1}}.has_value()) << "no value";
      expect(target_t{source_t{unexpect, std::make_unique<int>(3)}}.error() != nullptr) << "no error";
    };

    "unexpected can be assigned"_test = []
    {
      unexpected<int> target{1};
      unexpected<int> const source{2};
      target = source;
      expect(target.error() == 2_i) << "error" << target.error();
    };

    "the old object is destroyed when the state changes"_test = []
    {
      int living{};
        {
        expected<counted_t, every_move_may_fail_t> target{std::in_place, living};
        every_move_may_fail_t const error;
        target = unexpected<every_move_may_fail_t>{error};
        expect(not target.has_value()) << "no error";
        expect(living == 0_i) << "living values after the change" << living;
        }
      expect(living == 0_i) << "living values" << living;
    };

    "emplace of a list"_test = []
    {
      expected<from_list_t, int> target{unexpect, 1};
      expect(target.emplace({1, 2, 3}).size == 3_ul) << "a wrong size";
    };

    "conversion to bool takes the value and not has_value()"_test = []
    {
      expected<bool, int> const result{number_t{0}};
      expect(fatal(result.has_value())) << "no value";
      expect(not result.value()) << "has_value() was taken";
    };

    "conversion to a const bool keeps the error"_test = []
    {
      number_t failed{unexpect, 3};
      number_t const constant{unexpect, 3};
      expected<bool const, int> const from_variable{failed};
      expected<bool const, int> const from_constant{constant};
      expected<bool const, int> const from_temporary{number_t{unexpect, 3}};
      expect(fatal(not from_variable.has_value())) << "has_value() of a variable was taken as the value";
      expect(from_variable.error() == 3_i) << "error" << from_variable.error();
      expect(fatal(not from_constant.has_value())) << "has_value() of a constant was taken as the value";
      expect(fatal(not from_temporary.has_value())) << "has_value() of a temporary was taken as the value";
      expected<bool const, int> const from_value{number_t{0}};
      expect(fatal(from_value.has_value())) << "no value";
      expect(not from_value.value()) << "has_value() was taken";
    };

    "unexpect alone is an error and not a value"_test = []
    {
      expected<std::any, int> const result{unexpect};
      expect(fatal(not result.has_value())) << "the tag was taken as the value";
      expect(result.error() == 0_i) << "error" << result.error();
    };

    "return of a value and of an error"_test = []
    {
      auto const find{
        [](bool found) -> copied_text_t
        {
          if(found)
            return "text";
          return unexpected{std::make_error_code(std::errc::io_error)};
        }
      };
      expect(find(true).value() == "text") << "no value";
      expect(find(false).error() == std::errc::io_error) << "no error";
    };

    "emplace of a type that stays in place"_test = []
    {
      expected<stays_in_place_t, int> target{unexpect, 1};
      target.emplace(3);
      expect(target->value == 3_i) << "value over an error" << target->value;
      target.emplace(4);
      expect(target->value == 4_i) << "value over a value" << target->value;
      target = unexpected{5};
      expect(target.error() == 5_i) << "error" << target.error();
    };

    "a value that only moves"_test = []
    {
      expected<std::unique_ptr<int>, int> source{std::make_unique<int>(3)};
      expected<std::unique_ptr<int>, int> const target{std::move(source)};
      expect(*target.value() == 3_i) << "value" << *target.value();
    };

    "assignment changes between a value and an error"_test = []
    {
      text_t target{"first"};
      target = unexpected{3};
      expect(target.error() == 3_i) << "error" << target.error();
      target = "second";
      expect(target.value() == "second") << "no value";
      text_t const source{unexpect, 4};
      target = source;
      expect(target.error() == 4_i) << "error" << target.error();
    };

    "emplace after an error"_test = []
    {
      expected<std::unique_ptr<int>, int> target{unexpect, 1};
      target.emplace(std::make_unique<int>(3));
      expect(*target.value() == 3_i) << "value" << *target.value();
    };

    "swap of a value and an error"_test = []
    {
      text_t left{"text"};
      text_t right{unexpect, 3};
      swap(left, right);
      expect(left.error() == 3_i and right.value() == "text") << "not swapped";
      nothing_t empty;
      nothing_t failed{unexpect, 3};
      empty.swap(failed);
      expect(empty.error() == 3_i and failed.has_value()) << "not swapped without a value type";
    };

    "swap with an error that only moves"_test = []
    {
      expected<int, move_only_t> left{1};
      expected<int, move_only_t> right{2};
      left.swap(right);
      expect(*left == 2_i and *right == 1_i) << "values not swapped";
      expected<int, move_only_t> failed{unexpect, std::make_unique<int>(3)};
      left.swap(failed);
      expect(fatal(not left.has_value() and failed.has_value())) << "states not swapped";
      expect(*left.error().value == 3_i and *failed == 2_i) << "a value and an error not swapped";
    };

    "swap when the move of the error may fail"_test = []
    {
      int living{};
        {
        expected<counted_t, every_move_may_fail_t> left{std::in_place, living};
        expected<counted_t, every_move_may_fail_t> right{unexpect};
        left.swap(right);
        expect(not left.has_value() and right.has_value()) << "not swapped";
        expect(living == 1_i) << "living values after the swap" << living;
        }
      expect(living == 0_i) << "living values" << living;
    };

    "swap takes the swap of the type"_test = []
    {
      expected<own_swap_t, int> left{std::in_place, 1};
      expected<own_swap_t, int> right{std::in_place, 2};
      left.swap(right);
      expect(left->value == 2_i and left->swaps == 1_i) << "std::swap was taken";
      unexpected<own_swap_t> first{std::in_place, 1};
      unexpected<own_swap_t> second{std::in_place, 2};
      first.swap(second);
      expect(first.error().value == 2_i and first.error().swaps == 1_i) << "std::swap was taken for unexpected";
    };

    "comparison of a function whose type names expected"_test = []
    {
      using callback_t = std::function<int(expected<std::string_view, int>)>;
      callback_t const callback{[](expected<std::string_view, int> const & text) { return text.error_or(0); }};
      expect(callback != nullptr) << "an empty function";
      expect(callback(unexpected{3}) == 3_i) << "a wrong error";
    };

    "comparison with an error that only moves"_test = []
    {
      expected<int, move_only_t> const result{1};
      expect(result == 1) << "a value and a number";
    };

    "comparison"_test = []
    {
      expect(number_t{1} == number_t{1}) << "equal values";
      expect(number_t{1} == 1) << "a value and a number";
      expect(number_t{1} != unexpected{1}) << "a value and an error";
      expect(nothing_t{} == nothing_t{}) << "without a value type";
    };
  }
};

suite<"expected: change of state of types that declare relocation"> const relocation_suite{
  []
  {
    "swap of a value and an error"_test = []
    {
      int living{};
        {
        expected<relocated_t, relocated_t> left{std::in_place, living, 1};
        expected<relocated_t, relocated_t> right{unexpect, living, 2};
        left.swap(right);
        expect(fatal(not left.has_value() and right.has_value())) << "states not swapped";
        expect(left.error().value == 2_i and right->value == 1_i) << "a value and an error not swapped";
        expect(living == 2_i) << "living objects after the swap" << living;
        left.swap(right);
        expect(fatal(left.has_value() and not right.has_value())) << "states not swapped back";
        expect(left->value == 1_i and right.error().value == 2_i) << "a value and an error not swapped back";
        expect(living == 2_i) << "living objects after the second swap" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "a whole expected relocates by copying the memory"_test = []
    {
      using both_t = expected<relocated_t, relocated_t>;
      using error_only_t = expected<void, relocated_t>;
      int living{};
      storage_t<both_t> source;
      storage_t<both_t> target;
      std::construct_at(&source.object, std::in_place, living, 1);
      cxx23::detail::relocate_by_memcpy(&target.object, &source.object);
      expect(fatal(target.object.has_value())) << "the value is lost";
      expect(target.object->value == 1_i and living == 1_i) << "value" << target.object->value << "living" << living;
      std::destroy_at(&target.object);
      expect(living == 0_i) << "living objects after a value" << living;
      std::construct_at(&source.object, unexpect, living, 2);
      cxx23::detail::relocate_by_memcpy(&target.object, &source.object);
      expect(fatal(not target.object.has_value())) << "the error is lost";
      expect(target.object.error().value == 2_i and living == 1_i) << "error" << target.object.error().value;
      std::destroy_at(&target.object);
      expect(living == 0_i) << "living objects after an error" << living;
      storage_t<error_only_t> void_source;
      storage_t<error_only_t> void_target;
      std::construct_at(&void_source.object, unexpect, living, 3);
      cxx23::detail::relocate_by_memcpy(&void_target.object, &void_source.object);
      expect(fatal(not void_target.object.has_value())) << "the error is lost without a value type";
      expect(void_target.object.error().value == 3_i) << "error" << void_target.object.error().value;
      std::destroy_at(&void_target.object);
      expect(living == 0_i) << "living objects without a value type" << living;
    };

    "swap when only one of the types declares relocation"_test = []
    {
      int values{};
      int errors{};
        {
        expected<relocated_t, counted_t> left{std::in_place, values, 1};
        expected<relocated_t, counted_t> right{unexpect, errors};
        left.swap(right);
        expect(fatal(not left.has_value() and right.has_value())) << "states not swapped, the value relocates";
        expect(right->value == 1_i and left.error().living == &errors) << "another value or error";
        expect(values == 1_i and errors == 1_i) << "living values" << values << "living errors" << errors;
        }
      expect(values == 0_i and errors == 0_i) << "living values" << values << "living errors" << errors;
        {
        expected<counted_t, relocated_t> left{std::in_place, values};
        expected<counted_t, relocated_t> right{unexpect, errors, 2};
        left.swap(right);
        expect(fatal(not left.has_value() and right.has_value())) << "states not swapped, the error relocates";
        expect(left.error().value == 2_i and right->living == &values) << "another value or error";
        expect(values == 1_i and errors == 1_i) << "living values" << values << "living errors" << errors;
        }
      expect(values == 0_i and errors == 0_i) << "living values" << values << "living errors" << errors;
    };

    "a failed swap keeps a value that declares relocation"_test = []
    {
      int living{};
        {
        expected<relocated_t, move_fails_t> left{std::in_place, living, 5};
        expected<relocated_t, move_fails_t> right{unexpect};
        right.error().fails = true;
        expect(throws<std::bad_alloc>([&left, &right] { left.swap(right); })) << "no exception";
        expect(fatal(left.has_value() and not right.has_value())) << "the states changed";
        expect(left->value == 5_i and living == 1_i) << "value" << left->value << "living" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "swap without a value type"_test = []
    {
      int living{};
        {
        expected<void, relocated_t> left{};
        expected<void, relocated_t> right{unexpect, living, 3};
        left.swap(right);
        expect(fatal(not left.has_value() and right.has_value())) << "states not swapped";
        expect(left.error().value == 3_i) << "error" << left.error().value;
        expect(living == 1_i) << "living objects after the swap" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "assignment of a value in place of an error"_test = []
    {
      int living{};
        {
        expected<move_fails_t, relocated_t> target{unexpect, living, 4};
        expected<move_fails_t, relocated_t> source{};
        target = std::move(source);
        expect(fatal(target.has_value())) << "no value";
        expect(living == 0_i) << "the error was not destroyed" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "a failed assignment of a value keeps the error"_test = []
    {
      int living{};
        {
        expected<move_fails_t, relocated_t> target{unexpect, living, 4};
        expected<move_fails_t, relocated_t> source{};
        source->fails = true;
        expect(throws<std::bad_alloc>([&target, &source] { target = std::move(source); })) << "no exception";
        expect(fatal(not target.has_value())) << "the error is lost";
        expect(target.error().value == 4_i and target.error().living == &living) << "another error";
        expect(living == 1_i) << "living objects after the exception" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "assignment of an error in place of a value"_test = []
    {
      int living{};
        {
        expected<relocated_t, move_fails_t> target{std::in_place, living, 5};
        target = unexpected<move_fails_t>{move_fails_t{}};
        expect(fatal(not target.has_value())) << "no error";
        expect(living == 0_i) << "the value was not destroyed" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };

    "a failed assignment of an error keeps the value"_test = []
    {
      int living{};
        {
        expected<relocated_t, move_fails_t> target{std::in_place, living, 5};
        unexpected<move_fails_t> source{move_fails_t{}};
        source.error().fails = true;
        expect(throws<std::bad_alloc>([&target, &source] { target = std::move(source); })) << "no exception";
        expect(fatal(target.has_value())) << "the value is lost";
        expect(target->value == 5_i and target->living == &living) << "another value";
        expect(living == 1_i) << "living objects after the exception" << living;
        }
      expect(living == 0_i) << "living objects" << living;
    };
  }
};

suite<"expected: other results from a result"> const monadic_suite{
  []
  {
    "value_or and error_or"_test = []
    {
      text_t const failed{unexpect, 1};
      expect(failed.value_or("other") == "other") << "value_or";
      expect(failed.value_or({}).empty()) << "value_or of braces";
      expect(failed.error_or(5) == 1_i) << "error_or of an error";
      expect(number_t{1}.error_or(5) == 5_i) << "error_or of a value";
      expect(nothing_t{}.error_or(5) == 5_i) << "error_or without a value type";
      expect(nothing_t{unexpect, 1}.error_or(5) == 1_i) << "error_or of an error without a value type";
    };

    "or_else of a variable and of a temporary"_test = []
    {
      auto const recover{[](int error) -> expected<int, long> { return error + 1; }};
      number_t failed{unexpect, 1};
      number_t const constant{unexpect, 1};
      expect(failed.or_else(recover).value() == 2_i) << "a variable";
      expect(constant.or_else(recover).value() == 2_i) << "a constant";
      expect(number_t{unexpect, 1}.or_else(recover).value() == 2_i) << "a temporary";
      nothing_t const nothing;
      expect(nothing.or_else([](int) -> nothing_t { return {}; }).has_value()) << "without a value type";
    };

    "transform"_test = []
    {
      number_t const one{1};
      int seen{};
      expect(one.transform([](int value) { return value + 1; }).value() == 2_i) << "to a value";
      expect(one.transform([&seen](int value) { seen = value; }).has_value()) << "to void";
      expect(seen == 1_i) << "the function was not called" << seen;
      expect(nothing_t{}.transform([] { return 7; }).value() == 7_i) << "to a value without a value type";
      expect(nothing_t{}.transform([] { return only_from_number_t{7}; })->value == 7_i)
        << "to a type without a default";
      expect(nothing_t{unexpect, 3}.transform([] { return 7; }).error() == 3_i) << "an error without a value type";
    };

    "or_else and transform_error of a variable with an error that only moves"_test = []
    {
      expected<int, move_only_t> result{5};
      expect(result.transform_error([](move_only_t &) { return 1; }).value() == 5_i) << "transform_error";
      expect(
        result
          .or_else([](move_only_t &) -> expected<int, int> { return 1; })
          .value()
        == 5_i
      ) << "or_else";
    };

    // for each operation: the category that the function gets, then the state that the operation only passes on
    "each category of the object reaches the function"_test = []
    {
      number_t const value{5};
      number_t const error{unexpect, 6};
      nothing_t const nothing;
      nothing_t const failed{unexpect, 6};
      auto const and_then{[](auto && x)
                          { return *std::forward<decltype(x)>(x).and_then(category_as_value_t<number_t>{}); }};
      auto const and_then_error{
        [](auto && x) { return std::forward<decltype(x)>(x).and_then(category_as_value_t<number_t>{}).error(); }
      };
      expect(in_each_category(value, and_then, 1, 1)) << "and_then of a value";
      expect(in_each_category(error, and_then_error, 6, 0)) << "and_then of an error";
      auto const transform{[](auto && x) { return *std::forward<decltype(x)>(x).transform(category_t{}); }};
      auto const transform_failed{[](auto && x)
                                  { return std::forward<decltype(x)>(x).transform(category_t{}).error(); }};
      expect(in_each_category(value, transform, 1, 1)) << "transform of a value";
      expect(in_each_category(error, transform_failed, 6, 0)) << "transform of an error";
      auto const or_else{[](auto && x)
                         { return *std::forward<decltype(x)>(x).or_else(category_as_value_t<number_t>{}); }};
      expect(in_each_category(error, or_else, 1, 1)) << "or_else of an error";
      expect(in_each_category(value, or_else, 5, 0)) << "or_else of a value";
      auto const transform_error{[](auto && x)
                                 { return std::forward<decltype(x)>(x).transform_error(category_t{}).error(); }};
      auto const transform_error_value{[](auto && x)
                                       { return *std::forward<decltype(x)>(x).transform_error(category_t{}); }};
      expect(in_each_category(error, transform_error, 1, 1)) << "transform_error of an error";
      expect(in_each_category(value, transform_error_value, 5, 0)) << "transform_error of a value";

      auto const void_and_then{[](auto && x)
                               { return *std::forward<decltype(x)>(x).and_then([] { return number_t{7}; }); }};
      auto const void_and_then_error{
        [](auto && x) { return std::forward<decltype(x)>(x).and_then([] { return number_t{7}; }).error(); }
      };
      expect(in_each_category(nothing, void_and_then, 7, 0)) << "and_then without a value type";
      expect(in_each_category(failed, void_and_then_error, 6, 0)) << "and_then of an error without a value type";
      auto const void_transform{[](auto && x) { return *std::forward<decltype(x)>(x).transform([] { return 7; }); }};
      auto const void_transform_failed{[](auto && x)
                                       { return std::forward<decltype(x)>(x).transform([] { return 7; }).error(); }};
      expect(in_each_category(nothing, void_transform, 7, 0)) << "transform without a value type";
      expect(in_each_category(failed, void_transform_failed, 6, 0)) << "transform of an error without a value type";
      auto const void_or_else{
        [](auto && x)
        {
          return std::forward<decltype(x)>(x)
            .or_else([](auto && error_value)
                     { return nothing_t{unexpect, category_t{}(std::forward<decltype(error_value)>(error_value))}; })
            .error();
        }
      };
      auto const void_or_else_value{
        [](auto && x)
        { return int(std::forward<decltype(x)>(x).or_else([](int) { return nothing_t{unexpect, 1}; }).has_value()); }
      };
      expect(in_each_category(failed, void_or_else, 1, 1)) << "or_else of an error without a value type";
      expect(in_each_category(nothing, void_or_else_value, 1, 0)) << "or_else without a value type";
      auto const void_transform_value{
        [](auto && x) { return int(std::forward<decltype(x)>(x).transform_error(category_t{}).has_value()); }
      };
      expect(in_each_category(failed, transform_error, 1, 1)) << "transform_error of an error without a value type";
      expect(in_each_category(nothing, void_transform_value, 1, 0)) << "transform_error without a value type";
    };

    "value_or and error_or of a temporary"_test = []
    {
      using owner_t = expected<std::unique_ptr<int>, std::unique_ptr<long>>;
      expect(*owner_t{std::make_unique<int>(1)}.value_or(std::make_unique<int>(2)) == 1_i) << "value_or of a value";
      expect(*owner_t{unexpect, std::make_unique<long>(3)}.value_or(std::make_unique<int>(2)) == 2_i)
        << "value_or of an error";
      expect(*owner_t{unexpect, std::make_unique<long>(3)}.error_or(std::make_unique<long>(4)) == 3_l)
        << "error_or of an error";
      expect(*owner_t{std::make_unique<int>(1)}.error_or(std::make_unique<long>(4)) == 4_l) << "error_or of a value";
      using nothing_owner_t = expected<void, std::unique_ptr<long>>;
      expect(*nothing_owner_t{unexpect, std::make_unique<long>(3)}.error_or(std::make_unique<long>(4)) == 3_l)
        << "error_or of an error without a value type";
      expect(*nothing_owner_t{}.error_or(std::make_unique<long>(4)) == 4_l) << "error_or without a value type";
    };

    "transform and transform_error to a type that stays in place"_test = []
    {
      auto const make{[](int number) { return stays_in_place_t{number}; }};
      auto const make_seven{[] { return stays_in_place_t{7}; }};
      expect(number_t{1}.transform(make)->value == 1_i) << "a value";
      expect(number_t{unexpect, 2}.transform(make).error() == 2_i) << "an error passed on";
      expect(nothing_t{}.transform(make_seven)->value == 7_i) << "a value without a value type";
      expect(number_t{unexpect, 3}.transform_error(make).error().value == 3_i) << "an error";
      expect(*number_t{4}.transform_error(make) == 4_i) << "a value passed on";
      expect(nothing_t{unexpect, 5}.transform_error(make).error().value == 5_i) << "an error without a value type";
      static_assert(number_t{6}.transform([](int number) { return stays_in_place_t{number}; })->value == 6);
    };

    "transform_error"_test = []
    {
      number_t const failed{unexpect, 1};
      expect(failed.transform_error([](int error) { return error + 1; }).error() == 2_i) << "a copy";
      auto const moved{failed.transform_error([](int error) { return move_only_t{std::make_unique<int>(error)}; })};
      expect(*moved.error().value == 1_i) << "an error that only moves";
    };

    "and_then"_test = []
    {
      expect(
        number_t{1}
          .and_then([](int value) -> expected<long, int> { return value + 1; })
          .value()
        == 2_l
      ) << "a value";
      expect(
        nothing_t{}
          .and_then([]() -> expected<long, int> { return 7; })
          .value()
        == 7_l
      ) << "without a value type";
    };
  }
};
  }  // namespace

auto main() -> int {}
