#pragma once

// 文件：expression/traits.hpp
//
// 内容：
//   - unknown_type、binary_op、unary_op
//   - 类型兼容性、布尔/数值/文本判断
//   - binary_result_t 等结果类型 traits
//
// 作用：
//   为表达式节点提供编译期类型约束和结果类型推导。
//
// 示例：
//   static_assert(is_numeric_v<std::int64_t>);
//   static_assert(is_boolean_v<bool>);


#include <string>
#include <type_traits>

#include "../type_list.hpp"

namespace sqlcpp {

struct unknown_type {};

template <typename T>
inline constexpr bool is_unknown_v = std::is_same_v<std::remove_cvref_t<T>,
                                                     unknown_type>;

template <typename... Lists>
struct type_union_all;

template <>
struct type_union_all<> {
  using type = type_list<>;
};

template <typename L>
struct type_union_all<L> {
  using type = L;
};

template <typename L, typename R, typename... Rest>
struct type_union_all<L, R, Rest...> {
  using type = typename type_union_all<type_union_t<L, R>, Rest...>::type;
};

template <typename... Lists>
using type_union_all_t = typename type_union_all<Lists...>::type;

enum class binary_op {
  equal,
  not_equal,
  less,
  less_equal,
  greater,
  greater_equal,
  logical_and,
  logical_or,
  add,
  sub,
  mul,
  div,
  mod,
  concat,
  is_distinct_from,
  is_not_distinct_from,
};

enum class unary_op { logical_not, negate };

template <typename A, typename B>
inline constexpr bool types_compatible_v =
    is_unknown_v<A> || is_unknown_v<B> ||
    std::is_convertible_v<A, B> || std::is_convertible_v<B, A> ||
    (std::is_arithmetic_v<A> && std::is_arithmetic_v<B>);

template <typename T>
inline constexpr bool is_boolean_v =
    std::is_same_v<std::remove_cvref_t<T>, bool> || is_unknown_v<T>;

template <typename T>
inline constexpr bool is_numeric_v =
    std::is_arithmetic_v<std::remove_cvref_t<T>> || is_unknown_v<T>;

template <typename T>
inline constexpr bool is_text_v =
    std::is_same_v<std::remove_cvref_t<T>, std::string> || is_unknown_v<T>;

template <binary_op Op, typename L, typename R>
struct binary_result {
  using type = bool;
};

template <typename L, typename R,
          bool Unknown = is_unknown_v<L> || is_unknown_v<R>>
struct arithmetic_result {
  using type = std::common_type_t<L, R>;
};

template <typename L, typename R>
struct arithmetic_result<L, R, true> {
  using type = unknown_type;
};

template <typename L, typename R>
struct binary_result<binary_op::add, L, R> {
  using type = typename arithmetic_result<L, R>::type;
};

template <typename L, typename R>
struct binary_result<binary_op::sub, L, R>
    : binary_result<binary_op::add, L, R> {};
template <typename L, typename R>
struct binary_result<binary_op::mul, L, R>
    : binary_result<binary_op::add, L, R> {};
template <typename L, typename R>
struct binary_result<binary_op::div, L, R>
    : binary_result<binary_op::add, L, R> {};
template <typename L, typename R>
struct binary_result<binary_op::mod, L, R>
    : binary_result<binary_op::add, L, R> {};

template <typename L, typename R>
struct binary_result<binary_op::concat, L, R> {
  using type = std::string;
};

template <binary_op Op, typename L, typename R>
using binary_result_t = typename binary_result<Op, L, R>::type;

}  // namespace sqlcpp
