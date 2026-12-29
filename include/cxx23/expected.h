// SPDX-FileCopyrightText: 2024-2026 Artur Bać
// SPDX-License-Identifier: BSL-1.0
// SPDX-PackageHomePage: https://github.com/arturbac/cxx23_expected

#pragma once

#if defined(SMALL_VECTORS_EXPECTED) and (not defined(SMALL_VECTORS_EXPECTED_API) or SMALL_VECTORS_EXPECTED_API != 4)
#error "mixing different expected implementations in single TU"
#endif

#ifndef SMALL_VECTORS_EXPECTED
// the value 1 keeps `#if SMALL_VECTORS_EXPECTED` of older users working; it may be withdrawn in a future major version
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): users test it in #if, so it stays a macro
#define SMALL_VECTORS_EXPECTED 1
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage): users test it in #if, so it stays a macro
#define SMALL_VECTORS_EXPECTED_API 4

// Always this class and never std::expected: the same behaviour with every compiler and every C++ library.
#include <utility>
#include <concepts>
#include <type_traits>
#include <memory>
#include <new>
#include <cassert>
#include <functional>
#include <exception>
#include <initializer_list>
#include <cxx23/expected_fwd.h>
#include <cxx23/concepts/both_trivially_copy_constructible.h>
#include <cxx23/concepts/both_trivially_destructible.h>
#include <cxx23/concepts/both_trivially_move_constructible.h>
#include <cxx23/concepts/constructible.h>
#include <cxx23/concepts/converts_from_expected.h>
#include <cxx23/concepts/equal_as_bool.h>
#include <cxx23/concepts/error_operand.h>
#include <cxx23/concepts/expected_constraint.h>
#include <cxx23/concepts/expected_conv_constr.h>
#include <cxx23/concepts/expected_copy_assign.h>
#include <cxx23/concepts/expected_copy_conv_constr.h>
#include <cxx23/concepts/expected_default_constr.h>
#include <cxx23/concepts/expected_equal_as_bool.h>
#include <cxx23/concepts/expected_move_assign.h>
#include <cxx23/concepts/expected_move_conv_constr.h>
#include <cxx23/concepts/expected_unexpected_assign.h>
#include <cxx23/concepts/expected_value_assign.h>
#include <cxx23/concepts/expected_value_constr.h>
#include <cxx23/concepts/explicit_trivially_relocatable.h>
#include <cxx23/concepts/is_expected.h>
#include <cxx23/concepts/is_unexpected.h>
#include <cxx23/concepts/not_expected.h>
#include <cxx23/concepts/not_same_as.h>
#include <cxx23/concepts/nothrow_constructible_from.h>
#include <cxx23/concepts/or_default.h>
#include <cxx23/concepts/swap_constraints.h>
#include <cxx23/concepts/trivially_relocatable.h>
#include <cxx23/concepts/unexpected_constraint.h>
#include <cxx23/concepts/unexpected_error_constr.h>
#include <cxx23/concepts/value_equal_as_bool.h>
#include <cxx23/concepts/value_operand.h>
#include <cxx23/concepts/void_expected_copy_assign.h>
#include <cxx23/concepts/void_expected_copy_conv_constr.h>
#include <cxx23/concepts/void_expected_equal_as_bool.h>
#include <cxx23/concepts/void_expected_move_assign.h>
#include <cxx23/concepts/void_expected_move_conv_constr.h>
#include <cxx23/concepts/void_expected_unexpected_assign.h>
#include <cxx23/detail/error_from_invoke_t.h>
#include <cxx23/detail/expected_from_invoke_t.h>
#include <cxx23/detail/relocate_by_memcpy.h>
#include <cxx23/detail/relocation_guard_t.h>
#include <cxx23/detail/revert_address_t.h>
#include <cxx23/detail/revert_if_except_t.h>
#include <cxx23/detail/value_from_invoke_t.h>

namespace cxx23
  {
///\brief version of the interface of this expected; a library that needs a newer one checks it with static_assert
inline constexpr unsigned expected_api_version{4u};

struct unexpect_t
  {
  explicit unexpect_t() noexcept = default;
  };

inline constexpr unexpect_t unexpect;

using std::in_place;
using std::in_place_t;

namespace detail
  {
  // T and E without a concept: T may be void, and the classes of expected check both with static_assert.
  template<typename T, typename E>
  inline constexpr bool swap_no_throw
    = (std::is_nothrow_move_constructible_v<T> or std::is_void_v<T>) and std::is_nothrow_move_constructible_v<E>
      and (std::is_nothrow_swappable_v<T> or std::is_void_v<T>) and std::is_nothrow_swappable_v<E>;
  }  // namespace detail

template<typename E>
class [[clang::trivial_abi]] unexpected
  {
public:
  static_assert(concepts::unexpected_constraint<E>, "not a valid type for unexpected error type");
  using error_type = E;

private:
  error_type error_;

public:
  constexpr unexpected(unexpected const &) noexcept(std::is_nothrow_copy_constructible_v<error_type>) = default;

  constexpr unexpected(unexpected &&) noexcept(std::is_nothrow_move_constructible_v<error_type>) = default;

  constexpr auto operator=(unexpected const &) -> unexpected & = default;

  constexpr auto operator=(unexpected &&) -> unexpected & = default;

  template<typename Err = E>
    requires concepts::unexpected_error_constr<E, Err>
  constexpr explicit unexpected(Err && e) noexcept(std::is_nothrow_constructible_v<error_type, Err>) :
      error_(std::forward<Err>(e))
    {
    }

  template<typename... Args>
    requires concepts::constructible<E, Args...>
  constexpr explicit unexpected(
    std::in_place_t, Args &&... args
  ) noexcept(std::is_nothrow_constructible_v<error_type, Args...>) :
      error_(std::forward<Args>(args)...)
    {
    }

  template<typename U, typename... Args>
    requires concepts::constructible<E, std::initializer_list<U> &, Args...>
  constexpr explicit unexpected(std::in_place_t, std::initializer_list<U> il, Args &&... args) :
      error_(il, std::forward<Args>(args)...)
    {
    }

  constexpr auto error() const & noexcept [[clang::lifetimebound]] -> error_type const & { return error_; }

  constexpr auto error() & noexcept [[clang::lifetimebound]] -> error_type & { return error_; }

  constexpr auto error() const && noexcept [[clang::lifetimebound]] -> error_type const && { return std::move(error_); }

  constexpr auto error() && noexcept [[clang::lifetimebound]] -> error_type && { return std::move(error_); }

  constexpr void swap(unexpected & other) noexcept(std::is_nothrow_swappable_v<error_type>)
    requires std::swappable<error_type>
    {
    using std::swap;
    swap(error_, other.error_);
    }

  template<typename E2>
    requires concepts::equal_as_bool<error_type, E2>
  friend constexpr bool operator==(unexpected const & x, unexpected<E2> const & y) noexcept(
    noexcept(static_cast<bool>(x.error() == y.error()))
  )
    {
    return x.error() == y.error();
    }

  friend constexpr void swap(unexpected & x, unexpected & y) noexcept(std::is_nothrow_swappable_v<error_type>)
    requires std::swappable<error_type>
    {
    x.swap(y);
    }
  };

template<typename E>
unexpected(E) -> unexpected<E>;

template<typename E>
class bad_expected_access;

// CXX23_EXPECTED_STATIC_LIBRARY comes from the target cxx23_expected built with the CMake option CXX23_EXPECTED_STATIC:
// the destructor and what() are defined in source/expected.cc. With the Itanium ABI (clang, gcc) the destructor is the
// key function, so the vtable and the typeinfo of the class have one definition in the library; the MSVC ABI (cl,
// clang-cl) has no key function and emits the vftable, the RTTI and the deleting destructor in every translation unit
// that uses them. Without it the library is header-only.
#if not defined(CXX23_EXPECTED_STATIC_LIBRARY) and defined(__clang__)
#pragma clang diagnostic push
// header-only library: no translation unit for an out-of-line key function,
// the vtable is emitted inline in each translation unit and merged by the linker
#pragma clang diagnostic ignored "-Wweak-vtables"
#endif
template<>
class bad_expected_access<void> : public std::exception
  {
protected:
  bad_expected_access() = default;
  bad_expected_access(bad_expected_access const &) noexcept = default;
  bad_expected_access(bad_expected_access &&) noexcept = default;
#ifdef CXX23_EXPECTED_STATIC_LIBRARY
  ~bad_expected_access() override;
#else
  ~bad_expected_access() override = default;
#endif

  auto operator=(bad_expected_access const & r) noexcept -> bad_expected_access & = default;
  auto operator=(bad_expected_access && r) noexcept -> bad_expected_access & = default;

public:
#ifdef CXX23_EXPECTED_STATIC_LIBRARY
  [[nodiscard]]
  auto what() const noexcept -> char const * override;
#else
  [[nodiscard]]
  auto what() const noexcept -> char const * override
    {
    return "access to expected value without value";
    }
#endif
  };
#if not defined(CXX23_EXPECTED_STATIC_LIBRARY) and defined(__clang__)
#pragma clang diagnostic pop
#endif

template<typename E>
class bad_expected_access : public bad_expected_access<void>
  {
public:
  using error_type = E;

private:
  error_type error_;

public:
  explicit bad_expected_access(E e) : error_(std::move(e)) {}

  [[nodiscard]]
  auto error() const & noexcept [[clang::lifetimebound]] -> error_type const &
    {
    return error_;
    }

  [[nodiscard]]
  auto error() & noexcept [[clang::lifetimebound]] -> error_type &
    {
    return error_;
    }

  [[nodiscard]]
  auto error() const && noexcept [[clang::lifetimebound]] -> error_type const &&
    {
    return std::move(error_);
    }

  [[nodiscard]]
  auto error() && noexcept [[clang::lifetimebound]] -> error_type &&
    {
    return std::move(error_);
    }
  };

namespace detail
  {
  template<typename EX, typename F>
  constexpr auto and_then(EX && ex, F && f);

  template<typename EX, typename F>
  constexpr auto transform(EX && ex, F && f);

  template<typename EX, typename F>
  constexpr auto or_else(EX && ex, F && f);

  template<typename EX, typename F>
  constexpr auto transform_error(EX && ex, F && f);

  template<concepts::is_expected EX>
  inline constexpr void swap_dispatch(EX & l, EX & r);

  struct swap_expected_t;

  }  // namespace detail

// https://clang.llvm.org/docs/AttributeReference.html#trivial-abi
// Attribute trivial_abi has no effect when the class has a non-static data member whose type is non-trivial for the
// purposes of calls
template<typename T, typename E>
class [[nodiscard, clang::trivial_abi]] expected
  {
public:
  static_assert(concepts::unexpected_constraint<E>, "not a valid type for expected error type");
  static_assert(concepts::expected_constraint<T>, "not a valid type for expected value type");
  using value_type = T;
  using error_type = E;
  using unexpected_type = unexpected<E>;
  template<typename U>
  using rebind = expected<U, error_type>;
  friend struct detail::swap_expected_t;
  friend struct detail::expected_from_invoke_t;

private:
  using bad_access_exception = bad_expected_access<std::decay_t<error_type>>;

  static constexpr bool value_nothrow_copy_constructible = std::is_nothrow_copy_constructible_v<value_type>;
  static constexpr bool value_nothrow_copy_assignable = std::is_nothrow_copy_assignable_v<value_type>;
  static constexpr bool value_nothrow_move_constructible = std::is_nothrow_move_constructible_v<value_type>;
  static constexpr bool value_nothrow_move_assignable = std::is_nothrow_move_assignable_v<value_type>;

  static constexpr bool error_nothrow_copy_assignable = std::is_nothrow_copy_assignable_v<error_type>;
  static constexpr bool error_nothrow_copy_constructible = std::is_nothrow_copy_constructible_v<error_type>;

  static constexpr bool error_nothrow_move_constructible = std::is_nothrow_move_constructible_v<error_type>;
  static constexpr bool error_nothrow_move_assignable = std::is_nothrow_move_assignable_v<error_type>;

  static constexpr bool both_are_nothrow_move_constructible
    = value_nothrow_move_constructible and error_nothrow_move_constructible;

    // T may be const (C++23); the member is not, like in libstdc++, so std::construct_at and the relocation take its
    // address; the access returns T, so the value stays const for the user. A move takes the value as T &&, so a const
    // value is copied as the standard says (std::move(*rhs)), not moved like in libstdc++ 16
    union {
    std::remove_cv_t<T> value_;
    E error_;
    };

  bool has_value_;

  // the value as the declared T: an assignment to a const value takes the const operator the constraints ask about
  constexpr auto declared_value() noexcept [[clang::lifetimebound]] -> value_type & { return value_; }

  // The result of the function is built in the storage of the object, so its type needs neither a copy nor a move.
  // Parentheses, not braces: braces would choose a constructor from std::initializer_list.
  // F and Args without concepts at the parameters: the domain of F depends on Args, so it is std::invocable<F, Args...>
  // in the requires-clause; Args are any arguments of the function
  template<typename F, typename... Args>
    requires std::invocable<F, Args...>
  constexpr explicit expected(detail::value_from_invoke_t, F && f, Args &&... args) :
      value_(std::invoke(std::forward<F>(f), std::forward<Args>(args)...)),
      has_value_{true}
    {
    }

  // F and Args: as in the constructor above
  template<typename F, typename... Args>
    requires std::invocable<F, Args...>
  constexpr explicit expected(detail::error_from_invoke_t, F && f, Args &&... args) :
      error_(std::invoke(std::forward<F>(f), std::forward<Args>(args)...)),
      has_value_{}
    {
    }

public:
  constexpr expected() noexcept(std::is_nothrow_default_constructible_v<value_type>)
    requires concepts::expected_default_constr<T>
      : has_value_{true}
    {
    std::construct_at(std::addressof(value_));
    }

  constexpr expected(expected const &) noexcept
    requires concepts::both_trivially_copy_constructible<T, E>
  = default;

  constexpr expected(expected const & rh) noexcept(
    value_nothrow_copy_constructible and error_nothrow_copy_constructible
  )
    requires concepts::constructible<T, T const &> and concepts::constructible<E, E const &>
             and (not concepts::both_trivially_copy_constructible<T, E>)
      : has_value_(rh.has_value_)
    {
    if(has_value_) [[likely]]
      std::construct_at(std::addressof(value_), rh.value_);
    else
      std::construct_at(std::addressof(error_), rh.error_);
    }

  constexpr expected(expected &&) noexcept
    requires concepts::both_trivially_move_constructible<T, E>
  = default;

  constexpr expected(expected && rh) noexcept(both_are_nothrow_move_constructible)
    requires concepts::constructible<T, T> and concepts::constructible<E, E>
             and (not concepts::both_trivially_move_constructible<T, E>)
      : has_value_(rh.has_value_)
    {
    if(has_value_) [[likely]]
      std::construct_at(std::addressof(value_), static_cast<value_type &&>(rh.value_));
    else
      std::construct_at(std::addressof(error_), std::move(rh.error_));
    }

  // explicit unless both the value and the error convert implicitly; a name keeps the declaration readable.
  // U and G without concepts: the constructor that uses these names constrains them
  template<typename U, typename G>
  static constexpr bool copy_conv_explicit
    = not std::is_convertible_v<std::add_lvalue_reference_t<U const>, T> or not std::is_convertible_v<G const &, E>;

  // noexcept of the converting copy; U and G without concepts: the constructor that uses this name constrains them
  template<typename U, typename G>
  static constexpr bool copy_conv_nothrow
    = std::is_nothrow_constructible_v<value_type, U const &> and std::is_nothrow_constructible_v<error_type, G const &>;

  template<typename U, typename G>
    requires concepts::expected_copy_conv_constr<T, E, U, G>
  constexpr explicit(copy_conv_explicit<U, G>) expected(expected<U, G> const & rh) noexcept(copy_conv_nothrow<U, G>) :
      has_value_{rh.has_value()}
    {
    if(has_value_) [[likely]]
      std::construct_at(std::addressof(value_), *rh);
    else
      std::construct_at(std::addressof(error_), std::forward<G const &>(rh.error()));
    }

  template<typename U, typename G>
    requires concepts::expected_move_conv_constr<T, E, U, G>
  constexpr explicit(not std::is_convertible_v<U, T> or not std::is_convertible_v<G, E>) expected(
    expected<U, G> && rh
  ) noexcept(std::is_nothrow_constructible_v<value_type, U> and std::is_nothrow_constructible_v<error_type, G>) :
      has_value_{rh.has_value()}
    {
    if(has_value_) [[likely]]
      std::construct_at(std::addressof(value_), std::forward<U>(*rh));
    else
      std::construct_at(std::addressof(error_), std::forward<G>(rh.error()));
    }

  // without const, as in C++26: a braced value of a const T is moved and a move-only const T is built from braces
  // U without a concept at the parameter: expected_value_constr<T, E, U> has U last, so it cannot constrain it there
  template<typename U = std::remove_cv_t<T>>
    requires concepts::expected_value_constr<T, E, U>
  constexpr explicit(not std::is_convertible_v<U, T>) expected(
    U && v
  ) noexcept(std::is_nothrow_constructible_v<value_type, decltype(std::forward<U>(v))>) :
      has_value_{true}
    {
    std::construct_at(std::addressof(value_), std::forward<U>(v));
    }

  template<typename... Args>
    requires concepts::constructible<value_type, Args...>
  constexpr explicit expected(
    std::in_place_t, Args &&... args
  ) noexcept(std::is_nothrow_constructible_v<value_type, Args...>) :
      has_value_{true}
    {
    std::construct_at(std::addressof(value_), std::forward<Args>(args)...);
    }

  template<typename U, typename... Args>
    requires concepts::constructible<value_type, std::initializer_list<U> &, Args...>
  constexpr explicit expected(std::in_place_t, std::initializer_list<U> il, Args &&... args) : has_value_{true}
    {
    std::construct_at(std::addressof(value_), il, std::forward<Args>(args)...);
    }

  template<typename... Args>
    requires concepts::constructible<error_type, Args...>
  constexpr explicit expected(
    unexpect_t, Args &&... args
  ) noexcept(std::is_nothrow_constructible_v<error_type, Args...>) :
      has_value_{}
    {
    std::construct_at(std::addressof(error_), std::forward<Args>(args)...);
    }

  template<typename U, typename... Args>
    requires concepts::constructible<error_type, std::initializer_list<U> &, Args...>
  constexpr explicit expected(unexpect_t, std::initializer_list<U> il, Args &&... args) : has_value_{}
    {
    std::construct_at(std::addressof(error_), il, std::forward<Args>(args)...);
    }

  // G in both overloads without a concept at the parameter: concepts::constructible<E, G> has G after E, so it cannot
  // constrain it there
  template<typename G>
    requires concepts::constructible<E, G const &>
  constexpr explicit(not std::is_convertible_v<G const &, error_type>) expected(unexpected<G> const & e) : has_value_{}
    {
    std::construct_at(std::addressof(error_), e.error());
    }

  template<typename G>
    requires concepts::constructible<E, G>
  constexpr explicit(not std::is_convertible_v<G, E>) expected(unexpected<G> && e) : has_value_{}
    { std::construct_at(std::addressof(error_), std::move(e).error()); }

  constexpr ~expected()
    requires concepts::both_trivially_destructible<T, E>
  = default;

  constexpr ~expected()
    requires(not concepts::both_trivially_destructible<T, E>)
    {
    if(has_value_) [[likely]]
      {
      if constexpr(not std::is_trivially_destructible_v<value_type>)
        std::destroy_at(std::addressof(value_));
      }
    else
      {
      if constexpr(not std::is_trivially_destructible_v<error_type>)
        std::destroy_at(std::addressof(error_));
      }
    }

private:
  // new_type and old_type are the declared types of the new and the old object: a const value is kept without const,
  // but the branches ask about the declared type as reinit-expected of the standard does, so a const value whose copy
  // does not throw is built in a temporary and copied in, and it is copied out of the way and back
  // without concepts: a private helper of the assignments, whose constraints ask for the construction of new_type from
  // A and for the move of new_type or old_type; ET and EU are the types in the storage, never const
  template<typename new_type, typename old_type, typename ET, typename EU, typename A>
  static constexpr void
    reinit_expected(ET * new_value, EU * old_value, A && arg) noexcept(std::is_nothrow_constructible_v<new_type, A>)
    {
    if constexpr(std::is_nothrow_constructible_v<new_type, A>)
      {
      std::destroy_at(old_value);
      std::construct_at(new_value, std::forward<A>(arg));
      }
    else if constexpr(std::is_nothrow_move_constructible_v<new_type>)
      {
      // parentheses, not braces: braces would choose a constructor from std::initializer_list, and std::construct_at in
      // the first branch builds with parentheses too
      new_type tmp(std::forward<A>(arg));
      std::destroy_at(old_value);
      // new_type &&: a const value is copied, a value without const is moved
      std::construct_at(new_value, static_cast<new_type &&>(tmp));
      }
    else
      {
      static_assert(std::is_nothrow_move_constructible_v<old_type>);
      // EU is never const: the value is kept without const (std::remove_cv_t<T>), so a const value is relocated too
      if constexpr(concepts::trivially_relocatable<EU>)
        {
        if not consteval
          {
          detail::relocation_guard_t<EU> old_object{old_value};
          std::construct_at(new_value, std::forward<A>(arg));
          old_object.destroy_relocated();
          return;
          }
        }
      detail::revert_if_except_t<false, old_type> obj{std::move(*old_value)};
      obj.destroy_source(old_value);
      std::construct_at(new_value, std::forward<A>(arg));
      obj.release();
      }
    }

  template<typename other_value_type>
  inline constexpr void assign_value(other_value_type && v) noexcept(
    std::is_nothrow_constructible_v<value_type, other_value_type>
    and std::is_nothrow_assignable_v<value_type &, other_value_type>
  )
    {
    if(has_value_)
      declared_value() = std::forward<other_value_type>(v);
    else
      {
      reinit_expected<value_type, error_type>(
        std::addressof(value_), std::addressof(error_), std::forward<other_value_type>(v)
      );
      has_value_ = true;
      }
    }

  template<typename other_error_type>
  inline constexpr void assign_unexpected(other_error_type && v) noexcept(
    std::is_nothrow_constructible_v<error_type, other_error_type>
    and std::is_nothrow_assignable_v<error_type &, other_error_type>
  )
    {
    if(has_value_)
      {
      reinit_expected<error_type, value_type>(
        std::addressof(error_), std::addressof(value_), std::forward<other_error_type>(v)
      );
      has_value_ = false;
      }
    else
      error_ = std::forward<other_error_type>(v);
    }

public:
  constexpr auto operator=(expected const &) -> expected & = delete;

  constexpr expected & operator=(expected const & rh) noexcept(
    value_nothrow_copy_assignable and value_nothrow_copy_constructible and error_nothrow_copy_assignable
    and error_nothrow_copy_constructible
  )
    requires concepts::expected_copy_assign<T, E>
    {
    if(has_value_ and rh.has_value())
      declared_value() = rh.value_;
    else if(has_value_)
      assign_unexpected(rh.error_);
    else if(rh.has_value())
      assign_value(rh.value_);
    else
      error_ = rh.error_;
    return *this;
    }

  constexpr expected & operator=(expected && rh) noexcept(
    value_nothrow_move_assignable and value_nothrow_move_constructible and error_nothrow_move_assignable
    and error_nothrow_move_constructible
  )
    requires concepts::expected_move_assign<T, E>
    {
    if(has_value_ and rh.has_value())
      declared_value() = static_cast<value_type &&>(rh.value_);
    else if(has_value_)
      assign_unexpected(std::move(rh.error_));
    else if(rh.has_value())
      assign_value(static_cast<value_type &&>(rh.value_));
    else
      error_ = std::move(rh.error_);
    return *this;
    }

  // without const, as in C++26: a braced value of a const T is moved
  // Up without a concept at the parameter: expected_value_assign<T, E, Up> has Up last, so it cannot constrain it there
  template<typename Up = std::remove_cv_t<value_type>>
  constexpr auto operator=(Up && v) -> expected &
    requires concepts::expected_value_assign<T, E, Up>
    {
    if(has_value_)
      declared_value() = std::forward<Up>(v);
    else
      assign_value(std::forward<Up>(v));
    return *this;
    }

  // other_error in both overloads without a concept at the parameter: expected_unexpected_assign has it last
  template<typename other_error>
    requires concepts::expected_unexpected_assign<T, E, other_error const &>
  constexpr auto operator=(unexpected<other_error> const & e) -> expected &
    {
    assign_unexpected(e.error());
    return *this;
    }

  template<typename other_error>
    requires concepts::expected_unexpected_assign<T, E, other_error>
  constexpr auto operator=(unexpected<other_error> && e) -> expected &
    {
    assign_unexpected(std::move(e).error());
    return *this;
    }

public:
  [[nodiscard]]
  constexpr auto operator->() const noexcept [[clang::lifetimebound]] -> value_type const *
    {
    assert(has_value_);
    return std::addressof(value_);
    }

  [[nodiscard]]
  constexpr auto operator->() noexcept [[clang::lifetimebound]] -> value_type *
    {
    assert(has_value_);
    return std::addressof(value_);
    }

  [[nodiscard]]
  constexpr auto operator*() const & noexcept [[clang::lifetimebound]] -> value_type const &
    {
    assert(has_value_);
    return value_;
    }

  [[nodiscard]]
  constexpr auto operator*() & noexcept [[clang::lifetimebound]] -> value_type &
    {
    assert(has_value_);
    return value_;
    }

  [[nodiscard]]
  constexpr auto operator*() const && noexcept [[clang::lifetimebound]] -> value_type const &&
    {
    assert(has_value_);
    return std::move(value_);
    }

  [[nodiscard]]
  constexpr auto operator*() && noexcept [[clang::lifetimebound]] -> value_type &&
    {
    assert(has_value_);
    return std::move(value_);
    }

  [[nodiscard]]
  constexpr explicit operator bool() const noexcept
    {
    return has_value_;
    }

  [[nodiscard]]
  constexpr bool has_value() const noexcept
    {
    return has_value_;
    }

  [[nodiscard]]
  constexpr auto value() & [[clang::lifetimebound]] -> value_type &
    requires concepts::constructible<E, E const &>
    {
    if(has_value_) [[likely]]
      return value_;
    else
      // as_const: the error is copied as the constraint asks, not by a constructor that takes a non-const error
      throw bad_access_exception{std::as_const(error_)};
    }

  [[nodiscard]]
  constexpr auto value() const & [[clang::lifetimebound]] -> value_type const &
    requires concepts::constructible<E, E const &>
    {
    if(has_value_) [[likely]]
      return value_;
    else
      throw bad_access_exception{error_};
    }

  // an exception is copied when somebody asks for it, so value() needs an error that copies, also when it moves it
  [[nodiscard]]
  constexpr auto value() && [[clang::lifetimebound]] -> value_type &&
    requires concepts::constructible<E, E const &> and concepts::constructible<E, E>
    {
    if(has_value_) [[likely]]
      return std::move(value_);
    else
      throw bad_access_exception{std::move(error_)};
    }

  // a const && gives T const && and E const &&: the operations of a const rvalue ask for concepts::constructible<X, X
  // const>, a construction from them, not for a move
  [[nodiscard]]
  constexpr auto value() const && [[clang::lifetimebound]] -> value_type const &&
    requires concepts::constructible<E, E const &> and concepts::constructible<E, E const>
    {
    if(has_value_) [[likely]]
      return std::move(value_);
    else
      throw bad_access_exception{std::move(error_)};
    }

  [[nodiscard]]
  constexpr auto error() const & noexcept [[clang::lifetimebound]] -> error_type const &
    {
    assert(not has_value_);
    return error_;
    }

  [[nodiscard]]
  constexpr auto error() & noexcept [[clang::lifetimebound]] -> error_type &
    {
    assert(not has_value_);
    return error_;
    }

  [[nodiscard]]
  constexpr auto error() const && noexcept [[clang::lifetimebound]] -> error_type const &&
    {
    assert(not has_value_);
    return std::move(error_);
    }

  [[nodiscard]]
  constexpr auto error() && noexcept [[clang::lifetimebound]] -> error_type &&
    {
    assert(not has_value_);
    return std::move(error_);
    }

  // G in both overloads of error_or without a concept at the parameter: concepts::or_default has it last
  template<typename G = error_type>
  [[nodiscard]]
  constexpr auto error_or(G && default_error) const & -> error_type
    requires concepts::or_default<E, E const &, G>
    {
    if(has_value_)
      return std::forward<G>(default_error);
    return error_;
    }

  template<typename G = error_type>
  [[nodiscard]]
  constexpr auto error_or(G && default_error) && -> error_type
    requires concepts::or_default<E, E, G>
    {
    if(has_value_)
      return std::forward<G>(default_error);
    return std::move(error_);
    }

  // U in both overloads of value_or without a concept at the parameter: concepts::or_default has it last
  template<typename U = std::remove_cv_t<value_type>>
  [[nodiscard]]
  constexpr auto value_or(U && default_value) const & noexcept(
    std::is_nothrow_copy_constructible_v<value_type> and std::is_nothrow_convertible_v<U, value_type>
  ) -> value_type
    requires concepts::or_default<T, T const &, U>
    {
    if(has_value_)
      return value_;
    return static_cast<value_type>(std::forward<U>(default_value));
    }

  template<typename U = std::remove_cv_t<value_type>>
  [[nodiscard]]
  constexpr auto value_or(U && default_value) && noexcept(
    std::is_nothrow_move_constructible_v<value_type> and std::is_nothrow_convertible_v<U, value_type>
  ) -> value_type
    requires concepts::or_default<T, T, U>
    {
    if(has_value_)
      return static_cast<value_type &&>(value_);
    return static_cast<value_type>(std::forward<U>(default_value));
    }

  // F of the monadic operations without a concept: its domain depends on the value category of *this, and as in the
  // standard a function of another kind is a hard error (static_assert in detail), not a removed overload
  template<typename F>
  constexpr auto and_then(F && f) &
    requires concepts::constructible<E, E const &>
    {
    return detail::and_then(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) const &
    requires concepts::constructible<E, E const &>
    {
    return detail::and_then(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) &&
    requires concepts::constructible<E, E>
    {
    return detail::and_then(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) const &&
    requires concepts::constructible<E, E const>
    {
    return detail::and_then(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) &
    requires concepts::constructible<E, E const &>
    {
    return detail::transform(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) const &
    requires concepts::constructible<E, E const &>
    {
    return detail::transform(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) &&
    requires concepts::constructible<E, E>
    {
    return detail::transform(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) const &&
    requires concepts::constructible<E, E const>
    {
    return detail::transform(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) &
    requires concepts::constructible<T, T const &>
    {
    return detail::or_else(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) const &
    requires concepts::constructible<T, T const &>
    {
    return detail::or_else(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) &&
    requires concepts::constructible<T, T>
    {
    return detail::or_else(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) const &&
    requires concepts::constructible<T, T const>
    {
    return detail::or_else(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) &
    requires concepts::constructible<T, T const &>
    {
    return detail::transform_error(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) const &
    requires concepts::constructible<T, T const &>
    {
    return detail::transform_error(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) &&
    requires concepts::constructible<T, T>
    {
    return detail::transform_error(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) const &&
    requires concepts::constructible<T, T const>
    {
    return detail::transform_error(std::move(*this), std::forward<F>(f));
    }

  // Args and U of both emplace overloads without concepts at the parameters: nothrow_constructible_from has them
  // after T
  template<typename... Args>
  constexpr value_type & emplace(Args &&... args) noexcept [[clang::lifetimebound]]
    requires concepts::nothrow_constructible_from<T, Args...>
    {
    if(has_value_) [[likely]]
      {
      if constexpr(not std::is_trivially_destructible_v<value_type>)
        std::destroy_at(std::addressof(value_));
      }
    else
      {
      if constexpr(not std::is_trivially_destructible_v<error_type>)
        std::destroy_at(std::addressof(error_));
      has_value_ = true;
      }
    std::construct_at(std::addressof(value_), std::forward<Args>(args)...);
    return value_;
    }

  template<typename U, typename... Args>
  constexpr value_type & emplace(std::initializer_list<U> il, Args &&... args) noexcept [[clang::lifetimebound]]
    requires concepts::nothrow_constructible_from<T, std::initializer_list<U> &, Args...>
    {
    if(has_value_) [[likely]]
      {
      if constexpr(not std::is_trivially_destructible_v<value_type>)
        std::destroy_at(std::addressof(value_));
      }
    else
      {
      if constexpr(not std::is_trivially_destructible_v<error_type>)
        std::destroy_at(std::addressof(error_));
      has_value_ = true;
      }
    std::construct_at(std::addressof(value_), il, std::forward<Args>(args)...);
    return value_;
    }

  constexpr void swap(expected & other) noexcept(detail::swap_no_throw<T, E>)
    requires concepts::swap_constraints<T, E>
    {
    detail::swap_dispatch(*this, other);
    }

  template<typename T2, typename E2>
    requires concepts::expected_equal_as_bool<value_type, error_type, T2, E2>
  friend constexpr bool operator==(expected const & lhs, expected<T2, E2> const & rhs) noexcept(
    noexcept(static_cast<bool>(*lhs == *rhs)) and noexcept(static_cast<bool>(lhs.error() == rhs.error()))
  )
    {
    if(lhs.has_value() == rhs.has_value())
      if(lhs.has_value())
        return *lhs == *rhs;
      else
        return lhs.error() == rhs.error();
    else
      return false;
    }

  // X keeps a value from being converted to `expected` for this comparison, for example a function whose type names it;
  // a parameter of the type `expected` itself and not `expected<V, error_type>`: cl took the operators of
  // expected<T const, E> and expected<T, E> for one function template defined twice (C2995).
  // X derived from expected compares as std::expected does; T2 derived from this expected is compared by the operator
  // of two expected, otherwise two derived objects with errors would compare the value of one with the other; an
  // unexpected whose error compares with error_type by the operator of unexpected, which needs a conversion of X to its
  // base and so loses to this one; any other unexpected by this operator, as std::expected does.
  // The members of the base, like std::expected: X may hide has_value or operator*. X stands first: its constraint is
  // checked first, so a T2 that compares with expected through this operator does not depend on itself
  template<std::derived_from<expected> X, concepts::value_operand<expected> T2>
  friend constexpr auto operator==(X const & x, T2 const & val) noexcept(
    noexcept(static_cast<bool>(*static_cast<expected const &>(x) == val))
  ) -> bool
    {
    expected const & base{x};
    return base.has_value() and (*base == val);
    }

  template<typename E2>
    requires concepts::equal_as_bool<error_type, E2>
  friend constexpr bool operator==(expected const & x, unexpected<E2> const & e) noexcept(
    noexcept(static_cast<bool>(x.error() == e.error()))
  )
    {
    if(not x.has_value())
      return x.error() == e.error();
    return false;
    }

  friend constexpr void swap(expected & lhs, expected & rhs) noexcept(noexcept(lhs.swap(rhs)))
    requires concepts::swap_constraints<T, E>
    { lhs.swap(rhs); }
  };

template<typename T, typename E>
  requires std::is_void_v<T>
class [[nodiscard, clang::trivial_abi]] expected<T, E>
  {
public:
  static_assert(concepts::unexpected_constraint<E>, "not a valid type for expected error type");
  using value_type = T;
  using error_type = E;
  using unexpected_type = unexpected<E>;
  template<typename U>
  using rebind = expected<U, error_type>;
  friend struct detail::swap_expected_t;
  friend struct detail::expected_from_invoke_t;

private:
  using bad_access_exception = bad_expected_access<std::decay_t<error_type>>;
  static constexpr bool error_nothrow_copy_constructible = std::is_nothrow_copy_constructible_v<error_type>;
  static constexpr bool error_nothrow_move_constructible = std::is_nothrow_move_constructible_v<error_type>;
  static constexpr bool error_nothrow_move_assignable = std::is_nothrow_move_assignable_v<error_type>;

  static constexpr bool error_nothrow_copy_assignable = std::is_nothrow_copy_assignable_v<error_type>;

    union {
    E error_;
    };

  bool has_value_;

  // as in expected<T, E>: the result of the function is built in the storage of the object; F and Args without concepts
  // at the parameters for the same reason
  template<typename F, typename... Args>
    requires std::invocable<F, Args...>
  constexpr explicit expected(detail::error_from_invoke_t, F && f, Args &&... args) :
      error_(std::invoke(std::forward<F>(f), std::forward<Args>(args)...)),
      has_value_{}
    {
    }

public:
  constexpr expected() noexcept : has_value_{true} {}

  constexpr expected(expected const &) noexcept
    requires concepts::both_trivially_copy_constructible<T, E>
  = default;

  constexpr expected(expected const & rh) noexcept(error_nothrow_copy_constructible)
    requires concepts::constructible<E, E const &> and (not concepts::both_trivially_copy_constructible<T, E>)
      : has_value_(rh.has_value_)
    {
    if(not has_value_) [[unlikely]]
      std::construct_at(std::addressof(error_), rh.error_);
    }

  constexpr expected(expected &&) noexcept
    requires concepts::both_trivially_move_constructible<T, E>
  = default;

  constexpr expected(expected && rh) noexcept(error_nothrow_move_constructible)
    requires concepts::constructible<E, E> and (not concepts::both_trivially_move_constructible<T, E>)
      : has_value_(rh.has_value_)
    {
    if(not has_value_) [[unlikely]]
      std::construct_at(std::addressof(error_), std::move(rh.error_));
    }

  template<typename U, typename G>
    requires concepts::void_expected_copy_conv_constr<T, E, U, G>
  constexpr explicit(not std::is_convertible_v<G const &, E>) expected(
    expected<U, G> const & rh
  ) noexcept(std::is_nothrow_constructible_v<error_type, decltype(std::forward<G const &>(rh.error()))>) :
      has_value_{rh.has_value()}
    {
    if(not has_value_) [[unlikely]]
      std::construct_at(std::addressof(error_), std::forward<G const &>(rh.error()));
    }

  template<typename U, typename G>
    requires concepts::void_expected_move_conv_constr<T, E, U, G>
  constexpr explicit(not std::is_convertible_v<G, E>) expected(
    expected<U, G> && rh
  ) noexcept(std::is_nothrow_constructible_v<error_type, decltype(std::forward<G>(rh.error()))>) :
      has_value_{rh.has_value()}
    {
    if(not has_value_) [[unlikely]]
      std::construct_at(std::addressof(error_), std::forward<G>(rh.error()));
    }

  template<class... Args>
  constexpr explicit expected(std::in_place_t) noexcept : has_value_{true}
    {
    }

  template<typename... Args>
    requires concepts::constructible<error_type, Args...>
  constexpr explicit expected(
    unexpect_t, Args &&... args
  ) noexcept(std::is_nothrow_constructible_v<error_type, Args...>) :
      has_value_{}
    {
    std::construct_at(std::addressof(error_), std::forward<Args>(args)...);
    }

  template<typename U, typename... Args>
    requires concepts::constructible<error_type, std::initializer_list<U> &, Args...>
  constexpr explicit expected(unexpect_t, std::initializer_list<U> il, Args &&... args) : has_value_{}
    {
    std::construct_at(std::addressof(error_), il, std::forward<Args>(args)...);
    }

  // G in both overloads without a concept at the parameter: concepts::constructible<E, G> has G after E, so it cannot
  // constrain it there
  template<typename G>
    requires concepts::constructible<E, G const &>
  inline constexpr explicit(not std::is_convertible_v<G const &, error_type>) expected(unexpected<G> const & e) :
      has_value_{}
    {
    std::construct_at(std::addressof(error_), e.error());
    }

  template<typename G>
    requires concepts::constructible<E, G>
  constexpr explicit(not std::is_convertible_v<G, E>) expected(unexpected<G> && e) : has_value_{}
    { std::construct_at(std::addressof(error_), std::move(e).error()); }

private:
  template<typename other_error_type>
  inline constexpr void assign_unexpected(other_error_type && v)
    {
    if(has_value_)
      {
      std::construct_at(std::addressof(error_), std::forward<other_error_type>(v));
      has_value_ = false;
      }
    else
      error_ = std::forward<other_error_type>(v);
    }

public:
  auto operator=(expected const &) -> expected & = delete;

  constexpr auto
    operator=(expected const & rh) noexcept(error_nothrow_copy_constructible and error_nothrow_copy_assignable)
      -> expected &
    requires concepts::void_expected_copy_assign<E>
    {
    if(rh.has_value_)
      emplace();
    else
      assign_unexpected(rh.error_);
    return *this;
    }

  constexpr auto operator=(expected && rh) noexcept(error_nothrow_move_constructible and error_nothrow_move_assignable)
    -> expected &
    requires concepts::void_expected_move_assign<E>
    {
    if(rh.has_value_)
      emplace();
    else
      assign_unexpected(std::move(rh.error_));
    return *this;
    }

  // G in both overloads without a concept at the parameter: void_expected_unexpected_assign has it last
  template<typename G>
    requires concepts::void_expected_unexpected_assign<E, G const &>
  constexpr auto operator=(unexpected<G> const & ux) -> expected &
    {
    assign_unexpected(ux.error());
    return *this;
    }

  template<typename G>
    requires concepts::void_expected_unexpected_assign<E, G>
  constexpr auto operator=(unexpected<G> && ux) -> expected &
    {
    assign_unexpected(std::move(ux).error());
    return *this;
    }

  constexpr ~expected()
    requires concepts::both_trivially_destructible<T, E>
  = default;

  constexpr ~expected()
    requires(not concepts::both_trivially_destructible<T, E>)
    {
    if(not has_value_) [[unlikely]]
      std::destroy_at(std::addressof(error_));
    }

  constexpr void operator*() const noexcept { assert(has_value_); }

  [[nodiscard]]
  constexpr explicit operator bool() const noexcept
    {
    return has_value_;
    }

  [[nodiscard]]
  constexpr bool has_value() const noexcept
    {
    return has_value_;
    }

  constexpr void value() const &
    requires concepts::constructible<E, E const &>
    {
    if(not has_value_) [[unlikely]]
      throw bad_access_exception{error_};
    }

  // an exception is copied when somebody asks for it, so value() needs an error that copies, also when it moves it
  constexpr void value() &&
    requires concepts::constructible<E, E const &> and concepts::constructible<E, E>
    {
    if(not has_value_) [[unlikely]]
      throw bad_access_exception{std::move(error_)};
    }

  [[nodiscard]]
  constexpr auto error() const & noexcept [[clang::lifetimebound]] -> error_type const &
    {
    assert(not has_value_);
    return error_;
    }

  [[nodiscard]]
  constexpr auto error() & noexcept [[clang::lifetimebound]] -> error_type &
    {
    assert(not has_value_);
    return error_;
    }

  [[nodiscard]]
  constexpr auto error() const && noexcept [[clang::lifetimebound]] -> error_type const &&
    {
    assert(not has_value_);
    return std::move(error_);
    }

  [[nodiscard]]
  constexpr auto error() && noexcept [[clang::lifetimebound]] -> error_type &&
    {
    assert(not has_value_);
    return std::move(error_);
    }

  // G in both overloads of error_or without a concept at the parameter: concepts::or_default has it last
  template<typename G = error_type>
  [[nodiscard]]
  constexpr auto error_or(G && default_error) const & -> error_type
    requires concepts::or_default<E, E const &, G>
    {
    if(has_value_)
      return std::forward<G>(default_error);
    return error_;
    }

  template<typename G = error_type>
  [[nodiscard]]
  constexpr auto error_or(G && default_error) && -> error_type
    requires concepts::or_default<E, E, G>
    {
    if(has_value_)
      return std::forward<G>(default_error);
    return std::move(error_);
    }

  // F of the monadic operations without a concept: its domain depends on the value category of *this, and as in the
  // standard a function of another kind is a hard error (static_assert in detail), not a removed overload
  template<typename F>
  constexpr auto and_then(F && f) &
    requires concepts::constructible<E, E const &>
    {
    return detail::and_then(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) const &
    requires concepts::constructible<E, E const &>
    {
    return detail::and_then(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) &&
    requires concepts::constructible<E, E>
    {
    return detail::and_then(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto and_then(F && f) const &&
    requires concepts::constructible<E, E const>
    {
    return detail::and_then(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) &
    requires concepts::constructible<E, E const &>
    {
    return detail::transform(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) const &
    requires concepts::constructible<E, E const &>
    {
    return detail::transform(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) &&
    requires concepts::constructible<E, E>
    {
    return detail::transform(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform(F && f) const &&
    requires concepts::constructible<E, E const>
    {
    return detail::transform(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) &
    {
    return detail::or_else(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) const &
    {
    return detail::or_else(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) &&
    {
    return detail::or_else(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto or_else(F && f) const &&
    {
    return detail::or_else(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) &
    {
    return detail::transform_error(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) const &
    {
    return detail::transform_error(*this, std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) &&
    {
    return detail::transform_error(std::move(*this), std::forward<F>(f));
    }

  template<typename F>
  constexpr auto transform_error(F && f) const &&
    {
    return detail::transform_error(std::move(*this), std::forward<F>(f));
    }

  constexpr void emplace() noexcept
    {
    if(not has_value_) [[likely]]
      {
      if constexpr(not std::is_trivially_destructible_v<error_type>)
        std::destroy_at(std::addressof(error_));
      has_value_ = true;
      }
    }

  constexpr void swap(expected & other) noexcept(detail::swap_no_throw<void, E>)
    requires concepts::swap_constraints<void, E>
    {
    detail::swap_dispatch(*this, other);
    }

  template<typename T2, typename E2>
    requires concepts::void_expected_equal_as_bool<error_type, T2, E2>
  friend constexpr bool operator==(expected const & lhs, expected<T2, E2> const & rhs) noexcept(
    noexcept(static_cast<bool>(lhs.error() == rhs.error()))
  )
    {
    if(lhs.has_value() == rhs.has_value())
      return lhs.has_value() or lhs.error() == rhs.error();
    else
      return false;
    }

  template<typename E2>
    requires concepts::equal_as_bool<error_type, E2>
  friend constexpr auto operator==(expected const & x, unexpected<E2> const & e) noexcept(
    noexcept(static_cast<bool>(x.error() == e.error()))
  ) -> bool
    {
    if(not x.has_value())
      return x.error() == e.error();
    return false;
    }

  friend constexpr void swap(expected & lhs, expected & rhs) noexcept(noexcept(lhs.swap(rhs)))
    requires concepts::swap_constraints<void, E>
    { lhs.swap(rhs); }
  };

///\brief expected relocates by copying the memory when its value and its error do; one declaration also covers
/// expected<void, E>, a partial specialization of the same template
///\details The parameter is deduced as the exact type: a class derived from expected is not covered, because its own
/// members may not allow relocation by copying the memory.
template<concepts::is_expected expected_type>
consteval auto adl_decl_trivially_relocatable(expected_type const *) -> bool
  {
  // a const value is stored without const, so it relocates like the same type without const
  using value_type = std::remove_cv_t<typename expected_type::value_type>;
  using error_type = expected_type::error_type;
  return (std::is_void_v<value_type> or concepts::trivially_relocatable<value_type>)
         and concepts::trivially_relocatable<error_type>;
  }

namespace detail
  {
  template<typename F, typename T>
  struct and_then_invoke_result
    {
    using type = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::declval<T>())>>;
    };

  template<typename F>
  struct and_then_invoke_result<F, void>
    {
    using type = std::remove_cvref_t<std::invoke_result_t<F>>;
    };

  template<typename F, typename T>
  using and_then_invoke_result_t = typename and_then_invoke_result<F, T>::type;

  template<typename EX, typename F>
  constexpr auto and_then(EX && ex, F && f)
    {
    using expected_type = std::remove_cvref_t<EX>;
    using U = and_then_invoke_result_t<F, decltype(*std::forward<EX>(ex))>;
    static_assert(concepts::is_expected<U>, "the function of and_then returns an expected");
    static_assert(
      std::is_same_v<typename U::error_type, typename expected_type::error_type>,
      "the function of and_then returns an expected with the same error type"
    );
    if(ex.has_value())
      if constexpr(std::is_void_v<typename expected_type::value_type>)
        return std::invoke(std::forward<F>(f));
      else
        return std::invoke(std::forward<F>(f), *std::forward<EX>(ex));
    else
      return U(unexpect, std::forward<EX>(ex).error());
    }

  template<typename F, typename T>
  struct transform_invoke_result
    {
    using type = std::remove_cv_t<std::invoke_result_t<F, decltype(std::declval<T>())>>;
    };

  template<typename F>
  struct transform_invoke_result<F, void>
    {
    using type = std::remove_cv_t<std::invoke_result_t<F>>;
    };

  template<typename F, typename T>
  using transform_invoke_result_t = typename transform_invoke_result<F, T>::type;

  template<typename EX, typename F>
  constexpr auto transform(EX && ex, F && f)
    {
    using expected_type = std::remove_cvref_t<EX>;
    using U = transform_invoke_result_t<F, decltype(*std::forward<EX>(ex))>;

    using error_type = typename expected_type::error_type;
    if(ex.has_value())
      if constexpr(std::is_void_v<typename expected_type::value_type>)
        if constexpr(std::is_void_v<U>)
          {
          std::invoke(std::forward<F>(f));
          return expected<U, error_type>{std::in_place};
          }
        else
          return expected_from_invoke_t::value<expected<U, error_type>>(std::forward<F>(f));
      else if constexpr(std::is_void_v<U>)
        {
        std::invoke(std::forward<F>(f), *std::forward<EX>(ex));
        return expected<U, error_type>{std::in_place};
        }
      else
        return expected_from_invoke_t::value<expected<U, error_type>>(std::forward<F>(f), *std::forward<EX>(ex));
    else
      return expected<U, error_type>(unexpect, std::forward<EX>(ex).error());
    }

  template<typename EX, typename F>
  constexpr auto or_else(EX && ex, F && f)
    {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::forward<EX>(ex).error())>>;
    static_assert(concepts::is_expected<G>, "the function of or_else returns an expected");
    static_assert(
      std::is_same_v<typename G::value_type, typename std::remove_cvref_t<EX>::value_type>,
      "the function of or_else returns an expected with the same value type"
    );
    if(ex.has_value())
      if constexpr(std::is_void_v<typename std::remove_cvref_t<EX>::value_type>)
        return G();
      else
        return G(std::in_place, *std::forward<EX>(ex));
    else
      return std::invoke(std::forward<F>(f), std::forward<EX>(ex).error());
    }

  template<typename EX, typename F>
  constexpr auto transform_error(EX && ex, F && f)
    {
    using expected_type = std::remove_cvref_t<EX>;
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::forward<EX>(ex).error())>>;
    using value_type = typename expected_type::value_type;
    if(ex.has_value())
      if constexpr(std::is_void_v<typename expected_type::value_type>)
        return expected<value_type, G>();
      else
        return expected<value_type, G>(std::in_place, *std::forward<EX>(ex));
    else
      return expected_from_invoke_t::error<expected<value_type, G>>(std::forward<F>(f), std::forward<EX>(ex).error());
    }

  struct swap_expected_t
    {
    // Moves the value of one object to the place of the error of the other and back. V is the declared type of the
    // value: the storage keeps T without const, but a const value is copied, as the constraints of swap ask.
    // V, T and E without concepts: a private helper of swap_dispatch, whose callers constrain them by swap_constraints
    template<typename V, typename T, typename E>
    static constexpr void exchange(
      T * l_value, E * l_error, T * r_value, E * r_error
    ) noexcept(std::is_nothrow_move_constructible_v<V> and std::is_nothrow_move_constructible_v<E>)
      {
      if constexpr(concepts::trivially_relocatable<T> and concepts::trivially_relocatable<E>)
        {
        if not consteval
          {
          // the value and the error of one object share the storage: the error waits in bytes on the stack
          relocation_guard_t<E> error{r_error};
          relocate_by_memcpy(r_value, l_value);
          error.relocate_to(l_error);
          return;
          }
        }
      if constexpr(std::is_nothrow_move_constructible_v<E>)
        {
        revert_if_except_t<std::is_nothrow_move_constructible_v<V>, E> temp{std::move(*r_error)};
        temp.destroy_source(r_error);
        std::construct_at(r_value, static_cast<V &&>(*l_value));
        std::destroy_at(l_value);
        std::construct_at(l_error, temp.release());
        }
      else
        {
        revert_if_except_t<false, V> temp{static_cast<V &&>(*l_value)};
        temp.destroy_source(l_value);
        std::construct_at(l_error, std::move(*r_error));
        std::destroy_at(r_error);
        std::construct_at(r_value, temp.release());
        }
      }

    template<typename E>
    static constexpr void move_error(E * target, E * source) noexcept(std::is_nothrow_move_constructible_v<E>)
      {
      if constexpr(concepts::trivially_relocatable<E>)
        {
        if not consteval
          {
          relocate_by_memcpy(target, source);
          return;
          }
        }
      std::construct_at(target, std::move(*source));
      std::destroy_at(source);
      }

    template<typename T, typename E>
    static constexpr void operator()(expected<T, E> & l, expected<T, E> & r) noexcept(detail::swap_no_throw<T, E>)
      requires concepts::swap_constraints<T, E>
      {
      using std::swap;
      if(l.has_value() and r.has_value())
        {
        if constexpr(not std::is_void_v<T>)
          swap(*l, *r);
        }
      else if(not l.has_value() and not r.has_value())
        swap(l.error(), r.error());
      else if(not l.has_value())
        operator()(r, l);
      else
        {
        if constexpr(std::is_void_v<T>)
          move_error(std::addressof(l.error_), std::addressof(r.error_));
        else
          exchange<T>(
            std::addressof(l.value_), std::addressof(l.error_), std::addressof(r.value_), std::addressof(r.error_)
          );
        l.has_value_ = false;
        r.has_value_ = true;
        }
      }
    };

  template<concepts::is_expected EX>
  inline constexpr void swap_dispatch(EX & l, EX & r)
    {
    swap_expected_t{}(l, r);
    }
  }  // namespace detail

  }  // namespace cxx23
#endif
