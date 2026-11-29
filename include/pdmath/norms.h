/**
 * @file norms.h
 * @author Derek Huang
 * @brief C++ header for norm functors
 * @copyright MIT License
 */

#ifndef PDMATH_NORMS_H_
#define PDMATH_NORMS_H_

// note: boost/math/tools/norms.hpp uses std::isfinite unqualified
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>              // for well-formed typeid() usage
#include <utility>
#include <variant>

#include "pdmath/demangle.h"
#include "pdmath/helpers.h"
#include "pdmath/type_traits.h"

namespace pdmath {

// legacy implementation
inline namespace v1 {

/**
 * Base template class for vector/matrix norms.
 *
 * @tparam C_t *Container* type, ex. vector or matrix type
 */
template <typename C_t>
class norm {
public:
  PDMATH_USING_CONTAINER_TYPES(C_t);
  virtual ~norm() = default;
  virtual element_type operator()(const C_t&) = 0;
};

}  // inline namespace v1

namespace v2 {

// TODO: rename lp_norm<P> to lp_norm_cpo<P> + add lp_norm_cpo<-1> that
// implements operator(R&&, std::size_t) for dynamic p-norm evaluation. this
// will replace the nasty variant-based implementation of v1 using v2

/**
 * Customization point object for the vector p-norm.
 *
 * This operates on ranges of arithmetic types and for the general p-norm will
 * return `double` unless the value type is already a floating type.
 *
 * @tparam P Order of the norm
 */
template <std::size_t P>
class lp_norm {
public:
  /**
   * Return the p-norm of the given range.
   *
   * @tparam R Input range
   */
  template <typename R>
  auto operator()(
    R&& vs,
    constraint_t<
      std::is_convertible_v<range_value_t<R>, double> > = {}) const noexcept
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // range value type + return type
    using T = range_value_t<R>;
    using U = std::conditional_t<std::is_floating_point_v<T>, T, double>;
    // starting value
    U res{};
    // note: only operator== needs implementation
    while (!(it == st)) {
      // note: use static_cast<U> to ensure correct overloading
      if constexpr (P == 1)
        res += std::abs(static_cast<U>(*it));
      else
        res += std::pow(std::abs(static_cast<U>(*it)), static_cast<U>(P));
      ++it;
    }
    // l1 norm
    if constexpr (P == 1)
      return res;
    // l2 norm
    else if constexpr (P == 2)
      return std::sqrt(res);
    // lp norm
    else
      return std::pow(res, 1 / static_cast<U>(P));
  }
};

/**
 * Specialization for the 0-[pseudo]norm.
 *
 * The return type is `std::size_t` for the count of non-zero elements.
 */
template <>
class lp_norm<0> {
public:
  /**
   * Return the l0 pseudo-norm of the given range.
   *
   * @tparam R Input range
   */
  template <typename R>
  constexpr auto operator()(
    R&& vs,
    constraint_t<std::is_arithmetic_v<range_value_t<R>> > = {}) const noexcept
  {
    using std::begin;
    using std::end;
    // note: it need only be a LegacyIterator and st can be a sentinel type
    auto it = begin(vs);
    auto st = end(vs);
    // count of nonzero elements
    std::size_t n = 0u;
    // note: only operator== needs implementation
    while (!(it == st)) {
      n += (*it != range_value_t<R>{});
      ++it;
    }
    return n;
  }
};

/**
 * Customization point object for the 0-[pseudo]norm.
 */
inline constexpr lp_norm<0> l0_norm;

/**
 * Customization point object for the 1-norm.
 */
inline constexpr lp_norm<1> l1_norm;

/**
 * Customization point object for the 2-norm.
 */
inline constexpr lp_norm<2> l2_norm;

}  // namespace v2

// legacy implementation
inline namespace v1 {

/**
 * Template class for the vector p-norm.
 *
 * When default constructed, defaults to the 2-norm, or Euclidean norm.
 *
 * @tparam V_t *Container* type representing a vector, e.g. `Eigen::VectorXd`
 */
template <typename V_t>
class p_norm : public norm<V_t> {
public:
  PDMATH_USING_CONTAINER_TYPES(V_t);

private:
  // supported p-norms
  // note: in practice we never go above 10 before reaching for max norm
  using v2_norm_variant = std::variant<
    std::monostate,
    v2::lp_norm<0>, v2::lp_norm<1>, v2::lp_norm<2>, v2::lp_norm<3>,
    v2::lp_norm<4>, v2::lp_norm<5>, v2::lp_norm<6>, v2::lp_norm<7>,
    v2::lp_norm<8>, v2::lp_norm<9>, v2::lp_norm<10>
  >;

  /**
   * Visitor type for invoking the p-norm.
   *
   * This takes a reference to the incoming container.
   */
  class v2_norm_visitor {
  public:
    /**
     * Ctor.
     *
     * @param vs Container reference
     */
    v2_norm_visitor(const V_t& vs) noexcept : vs_{vs} {}

    /**
     * Invoke the p-norm invocable.
     *
     * @tparam P Order of the norm
     *
     * @param norm v2 p-norm invocable
     */
    template <std::size_t P>
    auto operator()(v2::lp_norm<P> norm) const noexcept
    {
      // note: static_cast is for lp_norm<0>
      return static_cast<element_type>(norm(vs_));
    }

    /**
     * Catch-all for `std::monostate` or other types.
     */
    template <typename T>
    element_type operator()(const T&) const
    {
      // TODO: maybe don't require RTTI here
      throw std::runtime_error{
        std::string{demangle(typeid(T))} + " is not a valid p-norm invocable"
      };
    }

  private:
    const V_t& vs_;
  };

public:
  /**
   * Constructor.
   *
   * @param p `unsigned int` value of the `p` used for the p-norm.
   */
  p_norm(unsigned int p = 2)
  {
    init(p, std::make_index_sequence<std::variant_size_v<v2_norm_variant> - 1>{});
  }

  /**
   * Return the p-norm of the vector.
   *
   * @param vs Container object to compute norm for
   */
  element_type operator()(const V_t& vs) override
  {
    return std::visit(v2_norm_visitor{vs}, norm_);
  }

private:
  v2_norm_variant norm_;

  /**
   * Initialize the v2 norm object based on the run-time value.
   *
   * @tparam Is Indices 0 through `sizeof...(Is)` - 1
   *
   * @param p Order of the norm
   */
  template <std::size_t... Is>
  void init(unsigned p, std::index_sequence<Is...>)
  {
    // iterate each value of Is until a match is found
    (
      [this, p]
      {
        if (Is == p) {
          norm_ = v2::lp_norm<Is>{};
          return false;
        }
        else
          return true;
      }() && ...
    );
    // not correctly initialized
    if (std::holds_alternative<std::monostate>(norm_))
      throw std::runtime_error{std::to_string(p) + "-norm not supported"};
  }

};

// TODO: implement using v2::max_norm when possible

/**
 * Template class implementation for the max (infinity) norm.
 *
 * @tparam V_t *Container* type representing a vector, e.g. `Eigen::VectorXd`
 */
template <typename V_t>
class max_norm : public norm<V_t> {
public:
  PDMATH_USING_CONTAINER_TYPES(V_t);

  /**
   * Return max norm of `x`.
   */
  element_type operator()(const V_t& x) override
  {
    return std::abs(*std::max_element(x.cbegin(), x.cend(), max_comp));
  }

private:
  /**
   * Comparison function used by `std::max_element` in `operator()`.
   *
   * @param a `const T&` first value
   * @param b `const T&` second value
   * @returns `true` if `std::abs(a) < std::abs(b)` else `false`
   */
  static bool max_comp(const element_type& a, const element_type& b)
  {
    return std::abs(a) < std::abs(b);
  }
};

}  // inline namespace v1

}  // namespace pdmath

#endif  // PDMATH_NORMS_H_
