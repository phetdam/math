/**
 * @file functional.h
 * @author Derek Huang
 * @brief C++ header for general functional algorithms
 * @copyright MIT License
 */

#ifndef PDMATH_FUNCTIONAL_H_
#define PDMATH_FUNCTIONAL_H_

#include <type_traits>
#include <utility>

#include "pdmath/type_traits.h"

namespace pdmath {

/**
 * CPO type for returning the minimum element in a range.
 *
 * This is a `constexpr` reimplementation of `std::min_element()` with reduced
 * iterator + sentinel requirements for C++17.  Prefer using this over
 * `std::min_element()` due to the reduced type requirements.
 */
struct min_of_cpo {
  /**
   * Return an iterator to the minimum element in a range.
   *
   * The elements of the range must be inequality comparable.
   *
   * @tparam I `std::forward_iterator` or *LegacyForwardIterator* type
   *
   * @param it Starting iterator
   * @param st Ending iterator
   */
  template <typename I>
  constexpr auto operator()(
    I it,
    I st,
    constraint_t<
      is_forward_iterator_v<I> &&
      is_less_than_supported_v<iter_value_t<I>> > = {}) const
  {
    // iterator to return
    auto ret = it;
    // note: only operator== needs to be implemented
    while (!(it == st)) {
      if (*it < *ret)
        ret = it;
      ++it;
    }
    // done
    return ret;
  }

  /**
   * Return an iterator to the minimum element in a range.
   *
   * The elements of the range must be inequality comparable.
   *
   * @tparam T Forward range
   *
   * @param vs Range of values
   */
  template <typename T>
  constexpr auto operator()(
    T&& vs,
    constraint_t<
      is_forward_range_v<T> &&
      is_less_than_supported_v<range_value_t<T>> > = {}) const
  {
    using std::begin;
    using std::end;
    return (*this)(begin(vs), end(vs));
  }
};

/**
 * Customization point object for returning the minimum element in a range.
 */
constexpr min_of_cpo min_of{};

/**
 * CPO type for returning the maximum element in a range.
 *
 * This is a `constexpr` reimplementation of `std::max_element()` with reduced
 * iterator + sentinel requirements for C++17.  Prefer using this over
 * `std::max_element()` due to the reduced type requirements.
 */
struct max_of_cpo {
  /**
   * Return an iterator to the maximum element in a range.
   *
   * The elements of the range must be inequality comparable.
   *
   * @tparam I `std::forward_iterator` or *LegacyForwardIterator* type
   *
   * @param it Starting iterator
   * @param st Ending iterator
   */
  template <typename I>
  constexpr auto operator()(
    I it,
    I st,
    constraint_t<
      is_forward_iterator_v<I> &&
      is_less_than_supported_v<iter_value_t<I>> > = {}) const
  {
    // iterator to return
    auto ret = it;
    // note: only operator== needs to be implemented
    while (!(it == st)) {
      if (*ret < *it)
        ret = it;
      ++it;
    }
    // done
    return ret;
  }

  /**
   * Return an iterator to the maximum element in a range.
   *
   * The elements in the range must be inequality comparable.
   *
   * @tparam T Forward range
   *
   * @param vs Range of values
   */
  template <typename T>
  constexpr auto operator()(
    T&& vs,
    constraint_t<
      is_forward_range_v<T> &&
      is_less_than_supported_v<range_value_t<T>> > = {}) const
  {
    using std::begin;
    using std::end;
    return (*this)(begin(vs), end(vs));
  }
};

/**
 * Customization point object for returning the maximum element in a range.
 */
constexpr max_of_cpo max_of{};

/**
 * CPO type for invoking a callable on each element of a range.
 *
 * This is a reimplementation of `std::for_each()` with reduced requirements on
 * the iterator and invocable. Furthermore, the `operator()` is `constexpr`.
 * Prefer using this over `std::for_each()` due to this increased flexibility.
 */
struct for_each_cpo {
  /**
   * Invoke the unary callable on each element of the range.
   *
   * @note It is required that the callable must operate on a reference.
   *
   * @tparam I `std::input_iterator` or *LegacyInputIterator* type
   * @tparam S Sentinel type for `I`
   * @tparam F Unary invocable
   *
   * @param it Starting iterator
   * @param st Sentinel value
   * @param f Unary invocable to apply
   */
  template <typename I, typename S, typename F>
  constexpr auto operator()(
    I it,
    S st,
    F&& f,
    constraint_t<
      is_input_iterator_v<I> &&
      is_sentinel_for_v<S, I> &&
      std::is_invocable_v<F, iter_value_t<I>&> > = {}) const
  {
    // note: only operator== needs implementation
    while (!(it == st)) {
      f(*it);
      ++it;
    }
    // forwarded
    return std::forward<F>(f);
  }

  /**
   * Invoke the unary callable on each element of the range.
   *
   * @note It is required that the callable must operate on a reference.
   *
   * @tparam T Range type
   * @tparam F Unary invocable
   *
   * @param vs Range of values
   * @param f Unary invocable to apply
   */
  template <typename T, typename F>
  constexpr auto operator()(
    T&& vs,
    F&& f,
    constraint_t<
      is_input_range_v<T> &&
      std::is_invocable_v<F, range_value_t<T>&> > = {}) const
  {
    using std::begin;
    using std::end;
    return (*this)(begin(vs), end(vs), std::forward<F>(f));
  }
};

/**
 * Customization point object for invoking a callable on each range element.
 */
constexpr for_each_cpo for_each{};

/**
 * CPO type for transforming each element of a range and writing to another.
 *
 * This is a `constexpr` capable reimplementation of `std::transform()` with
 * reduced requirements on the iterator and invocable. Prefer using this over
 * `std::transform()` due to this increased flexibility.
 */
struct transform_cpo {
  /**
   * SFINAE helper for the `operator()` constraint.
   *
   * @tparam F Unary invocable
   * @tparam T Input range/iterator value type
   * @tparam U Output range/iterator value type
   */
  template <typename F, typename T, typename U>
  using invoke_constraint_t = constraint_t<
    std::is_convertible_v<std::invoke_result_t<F, T&>, U>
  >;

  /**
   * Invoke the unary callable on each element of the range.
   *
   * @note It is required that the callable must operate on a reference.
   *
   * @tparam T Range type
   * @tparam O Output iterator type
   * @tparam F Unary invocable
   *
   * @param vs Range of values
   * @param out Output iterator
   * @param f Unary invocable to apply
   */
  template <typename T, typename O, typename F>
  constexpr auto operator()(
    T&& vs,
    O out,
    F&& f,
    invoke_constraint_t<F, range_value_t<T>, iter_value_t<O>> = {}) const
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // note: only operator== needs implementation
    while (!(it == st)) {
      *out = f(*it);
      ++it;
      ++out;
    }
    // return sentinel/iterator
    return std::move(out);
  }

  // TODO: add operator() for two ranges
};

/**
 * Customization point object for transforming range elements to another range.
 */
inline constexpr transform_cpo transform{};

/**
 * CPO type for sequentially filling elements of a range.
 *
 * This is a `constexpr` capable reimplementation of `std::iota()` with
 * automatic type deduction and reduced requirements on the iterator.
 */
struct iota_cpo {
  /**
   * Fill elements of the range sequentially given a starting value.
   *
   * The starting value must be pre-incrementable.
   *
   * @tparam R Range type
   * @tparam T Value type
   */
  template <typename R, typename T>
  constexpr void operator()(
    R&& vs,
    T init,
    constraint_t<std::is_convertible_v<T, range_value_t<R>>> = {}) const
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // note: only operator== needs implementation
    while (!(it == st)) {
      *it = init;
      ++init;
      ++it;
    }
  }

  /**
   * Fill elements of the range sequentially using a deduced starting value.
   *
   * The starting value must be pre-incrementable and value-initializable and
   * is deduced from the value type of the target range itself. This may not be
   * appropriate in every case, e.g. when the target range's value type is
   * implicitly converted from the initializing value.
   *
   * @tparam R Range type
   */
  template <typename R>
  constexpr void operator()(
    R&& vs,
    constraint_t<std::is_default_constructible_v<range_value_t<R>>> = {}) const
  {
    (*this)(std::forward<R>(vs), range_value_t<R>{});
  }
};

/**
 * Customization point object for sequentially filling elements of a range.
 */
inline constexpr iota_cpo iota{};

}  // namespace pdmath

#endif  // PDMATH_FUNCTIONAL_H_
