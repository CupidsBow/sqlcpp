#pragma once

// 文件：builders/expression.hpp
//
// 内容：
//   - to_expr、make_expression
//   - 比较、逻辑、算术、字符串连接运算符
//   - LIKE、IN、BETWEEN、IS NULL、函数、聚合、CAST、子查询等构建函数
//
// 作用：
//   把列、字面量和 C++ 运算符转换成 typed expression。
//
// 示例：
//   auto e = data_sources::id == 1;
//   auto f = filter(count(), data_sources::is_active == true);
//   auto c = coalesce(data_sources::auth_type, "unknown");


#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

#include "../expression/expression.hpp"
#include "../node/nodes.hpp"

namespace sqlcpp {

template <typename Node>
inline expression<Node> make_expression(Node node) {
  return expression<Node>(std::move(node));
}

template <typename N>
inline expression<N> to_expr(expression<N> e) {
  return e;
}

template <typename C>
  requires is_column_v<C>
inline auto to_expr(const C& column) {
  return expression<column_node<C>>(column_node<C>(column));
}

template <typename T>
  requires(!is_column_v<std::remove_cvref_t<T>>)
inline auto to_expr(T&& value) {
  using raw = std::remove_cvref_t<T>;
  using node = literal_node<literal_value_t<raw>,
                            literal_traits<raw>::nullable>;
  return expression<node>(node(detail::make_parameter(
      std::forward<T>(value))));
}

template <binary_op Op, typename L, typename R>
inline auto make_binary(L l, R r) {
  using E = expression<binary_node<Op, L, R>>;
  return E(binary_node<Op, L, R>(std::move(l), std::move(r)));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator==(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::equal>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator!=(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::not_equal>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator<(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::less>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator<=(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::less_equal>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator>(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::greater>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator>=(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::greater_equal>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator&&(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_boolean_v<typename decltype(le)::value_type>);
  static_assert(is_boolean_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::logical_and>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator||(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_boolean_v<typename decltype(le)::value_type>);
  static_assert(is_boolean_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::logical_or>( std::move(le), std::move(re));
}

template <typename E>
  requires(is_expr_operand_v<E>)
inline auto operator!(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  static_assert(is_boolean_v<typename decltype(expr)::value_type>);
  using result = expression<unary_node<decltype(expr)>>;
  return result(unary_node<decltype(expr)>(unary_op::logical_not,
                                           std::move(expr)));
}

template <typename E>
  requires(is_expr_operand_v<E>)
inline auto operator-(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  static_assert(is_numeric_v<typename decltype(expr)::value_type>);
  using result = expression<unary_node<decltype(expr)>>;
  return result(unary_node<decltype(expr)>(unary_op::negate,
                                           std::move(expr)));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator+(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_numeric_v<typename decltype(le)::value_type>);
  static_assert(is_numeric_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::add>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator-(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_numeric_v<typename decltype(le)::value_type>);
  static_assert(is_numeric_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::sub>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator*(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_numeric_v<typename decltype(le)::value_type>);
  static_assert(is_numeric_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::mul>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator/(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_numeric_v<typename decltype(le)::value_type>);
  static_assert(is_numeric_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::div>( std::move(le), std::move(re));
}

template <typename L, typename R>
  requires(has_expr_operand_v<L, R>)
inline auto operator%(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_numeric_v<typename decltype(le)::value_type>);
  static_assert(is_numeric_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::mod>( std::move(le), std::move(re));
}

template <typename L, typename R>
inline auto concat(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(is_text_v<typename decltype(le)::value_type>);
  static_assert(is_text_v<typename decltype(re)::value_type>);
  return make_binary<binary_op::concat>( std::move(le), std::move(re));
}

template <typename First, typename Second, typename... Rest>
inline auto concat(First&& first, Second&& second, Rest&&... rest) {
  if constexpr (sizeof...(Rest) == 0) {
    return concat(std::forward<First>(first), std::forward<Second>(second));
  } else {
    return concat(concat(std::forward<First>(first),
                         std::forward<Second>(second)),
                  std::forward<Rest>(rest)...);
  }
}

template <typename E>
inline auto is_null(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<is_null_node<decltype(expr)>>;
  return result(is_null_node<decltype(expr)>(std::move(expr), false));
}

template <typename E>
inline auto is_not_null(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<is_null_node<decltype(expr)>>;
  return result(is_null_node<decltype(expr)>(std::move(expr), true));
}

template <typename E>
inline auto is_true(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  static_assert(is_boolean_v<typename decltype(expr)::value_type>);
  using result = expression<boolean_test_node<decltype(expr)>>;
  return result(boolean_test_node<decltype(expr)>(
      std::move(expr), boolean_test_kind::is_true));
}

template <typename E>
inline auto is_false(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  static_assert(is_boolean_v<typename decltype(expr)::value_type>);
  using result = expression<boolean_test_node<decltype(expr)>>;
  return result(boolean_test_node<decltype(expr)>(
      std::move(expr), boolean_test_kind::is_false));
}

template <typename E>
inline auto is_unknown(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  static_assert(is_boolean_v<typename decltype(expr)::value_type>);
  using result = expression<boolean_test_node<decltype(expr)>>;
  return result(boolean_test_node<decltype(expr)>(
      std::move(expr), boolean_test_kind::is_unknown));
}

template <typename E, typename L, typename H>
inline auto between(E&& e, L&& l, H&& h) {
  auto oe = to_expr(std::forward<E>(e));
  auto ol = to_expr(std::forward<L>(l));
  auto oh = to_expr(std::forward<H>(h));
  static_assert(types_compatible_v<typename decltype(oe)::value_type,
                                   typename decltype(ol)::value_type>);
  static_assert(types_compatible_v<typename decltype(oe)::value_type,
                                   typename decltype(oh)::value_type>);
  using result = expression<between_node<decltype(oe), decltype(ol),
                                         decltype(oh)>>;
  return result(between_node<decltype(oe), decltype(ol), decltype(oh)>(
      std::move(oe), std::move(ol), std::move(oh), false));
}

template <typename E, typename L, typename H>
inline auto not_between(E&& e, L&& l, H&& h) {
  auto oe = to_expr(std::forward<E>(e));
  auto ol = to_expr(std::forward<L>(l));
  auto oh = to_expr(std::forward<H>(h));
  static_assert(types_compatible_v<typename decltype(oe)::value_type,
                                   typename decltype(ol)::value_type>);
  static_assert(types_compatible_v<typename decltype(oe)::value_type,
                                   typename decltype(oh)::value_type>);
  using result = expression<between_node<decltype(oe), decltype(ol),
                                         decltype(oh)>>;
  return result(between_node<decltype(oe), decltype(ol), decltype(oh)>(
      std::move(oe), std::move(ol), std::move(oh), true));
}

template <typename E, typename... Values>
inline auto in(E&& e, Values&&... values) {
  auto oe = to_expr(std::forward<E>(e));
  auto tuple = std::make_tuple(to_expr(std::forward<Values>(values))...);
  static_assert((types_compatible_v<
                     typename decltype(oe)::value_type,
                     typename decltype(to_expr(std::declval<Values>()))::value_type> && ...));
  using result = expression<in_list_node<decltype(oe), decltype(to_expr(
      std::declval<Values>()))...>>;
  return result(in_list_node<decltype(oe), decltype(to_expr(
      std::declval<Values>()))...>(std::move(oe), std::move(tuple), false));
}

template <typename E, typename... Values>
inline auto not_in(E&& e, Values&&... values) {
  auto oe = to_expr(std::forward<E>(e));
  auto tuple = std::make_tuple(to_expr(std::forward<Values>(values))...);
  static_assert((types_compatible_v<
                     typename decltype(oe)::value_type,
                     typename decltype(to_expr(std::declval<Values>()))::value_type> && ...));
  using result = expression<in_list_node<decltype(oe), decltype(to_expr(
      std::declval<Values>()))...>>;
  return result(in_list_node<decltype(oe), decltype(to_expr(
      std::declval<Values>()))...>(std::move(oe), std::move(tuple), true));
}

template <typename E, typename P>
inline auto like(E&& e, P&& p) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  static_assert(is_text_v<typename decltype(oe)::value_type>);
  static_assert(is_text_v<typename decltype(op)::value_type>);
  using result = expression<like_node<decltype(oe), decltype(op), no_escape>>;
  return result(like_node<decltype(oe), decltype(op), no_escape>(
      std::move(oe), std::move(op), like_kind::like, false));
}

template <typename E, typename P, typename X>
inline auto like(E&& e, P&& p, X&& escape) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  auto ox = to_expr(std::forward<X>(escape));
  using result = expression<like_node<decltype(oe), decltype(op),
                                      decltype(ox)>>;
  return result(like_node<decltype(oe), decltype(op), decltype(ox)>(
      std::move(oe), std::move(op), like_kind::like, false, std::move(ox)));
}

template <typename E, typename P>
inline auto not_like(E&& e, P&& p) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  static_assert(is_text_v<typename decltype(oe)::value_type>);
  static_assert(is_text_v<typename decltype(op)::value_type>);
  using result = expression<like_node<decltype(oe), decltype(op), no_escape>>;
  return result(like_node<decltype(oe), decltype(op), no_escape>(
      std::move(oe), std::move(op), like_kind::like, true));
}

template <typename E, typename P, typename X>
inline auto not_like(E&& e, P&& p, X&& escape) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  auto ox = to_expr(std::forward<X>(escape));
  using result = expression<like_node<decltype(oe), decltype(op),
                                      decltype(ox)>>;
  return result(like_node<decltype(oe), decltype(op), decltype(ox)>(
      std::move(oe), std::move(op), like_kind::like, true, std::move(ox)));
}

template <typename E, typename P>
inline auto ilike(E&& e, P&& p) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  static_assert(is_text_v<typename decltype(oe)::value_type>);
  static_assert(is_text_v<typename decltype(op)::value_type>);
  using result = expression<like_node<decltype(oe), decltype(op), no_escape>>;
  return result(like_node<decltype(oe), decltype(op), no_escape>(
      std::move(oe), std::move(op), like_kind::ilike, false));
}

template <typename E, typename P, typename X>
inline auto ilike(E&& e, P&& p, X&& escape) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  auto ox = to_expr(std::forward<X>(escape));
  using result = expression<like_node<decltype(oe), decltype(op),
                                      decltype(ox)>>;
  return result(like_node<decltype(oe), decltype(op), decltype(ox)>(
      std::move(oe), std::move(op), like_kind::ilike, false, std::move(ox)));
}

template <typename E, typename P>
inline auto not_ilike(E&& e, P&& p) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  static_assert(is_text_v<typename decltype(oe)::value_type>);
  static_assert(is_text_v<typename decltype(op)::value_type>);
  using result = expression<like_node<decltype(oe), decltype(op), no_escape>>;
  return result(like_node<decltype(oe), decltype(op), no_escape>(
      std::move(oe), std::move(op), like_kind::ilike, true));
}

template <typename E, typename P, typename X>
inline auto not_ilike(E&& e, P&& p, X&& escape) {
  auto oe = to_expr(std::forward<E>(e));
  auto op = to_expr(std::forward<P>(p));
  auto ox = to_expr(std::forward<X>(escape));
  using result = expression<like_node<decltype(oe), decltype(op),
                                      decltype(ox)>>;
  return result(like_node<decltype(oe), decltype(op), decltype(ox)>(
      std::move(oe), std::move(op), like_kind::ilike, true, std::move(ox)));
}

template <typename L, typename R>
inline auto is_distinct_from(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::is_distinct_from>( std::move(le), std::move(re));
}

template <typename L, typename R>
inline auto is_not_distinct_from(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  static_assert(types_compatible_v<typename decltype(le)::value_type,
                                   typename decltype(re)::value_type>);
  return make_binary<binary_op::is_not_distinct_from>( std::move(le),
                     std::move(re));
}

inline auto ordinal(std::int64_t position) {
  return expression<ordinal_node>(ordinal_node(position));
}

template <typename... Args>
inline auto fn(std::string name, Args&&... args) {
  using result = expression<function_node<false, decltype(to_expr(
      std::declval<Args>()))...>>;
  auto tuple = std::make_tuple(to_expr(std::forward<Args>(args))...);
  return result(function_node<false, decltype(to_expr(
      std::declval<Args>()))...>(std::move(name), std::move(tuple)));
}

inline auto count() {
  expression<function_node<true>> result(function_node<true>("COUNT", {}));
  result.node.star = true;
  return result;
}

template <typename Arg>
inline auto count(Arg&& arg) {
  auto a = to_expr(std::forward<Arg>(arg));
  using result = expression<function_node<true, decltype(a)>>;
  return result(function_node<true, decltype(a)>("COUNT", std::make_tuple(
      std::move(a))));
}

template <typename Arg>
inline auto sum(Arg&& arg) {
  auto a = to_expr(std::forward<Arg>(arg));
  using result = expression<function_node<true, decltype(a)>>;
  return result(function_node<true, decltype(a)>("SUM", std::make_tuple(
      std::move(a))));
}

template <typename Arg>
inline auto avg(Arg&& arg) {
  auto a = to_expr(std::forward<Arg>(arg));
  using result = expression<function_node<true, decltype(a)>>;
  return result(function_node<true, decltype(a)>("AVG", std::make_tuple(
      std::move(a))));
}

template <typename Arg>
inline auto min(Arg&& arg) {
  auto a = to_expr(std::forward<Arg>(arg));
  using result = expression<function_node<true, decltype(a)>>;
  return result(function_node<true, decltype(a)>("MIN", std::make_tuple(
      std::move(a))));
}

template <typename Arg>
inline auto max(Arg&& arg) {
  auto a = to_expr(std::forward<Arg>(arg));
  using result = expression<function_node<true, decltype(a)>>;
  return result(function_node<true, decltype(a)>("MAX", std::make_tuple(
      std::move(a))));
}

template <typename... Args>
inline auto coalesce(Args&&... args) {
  using result = expression<function_node<false, decltype(to_expr(
      std::declval<Args>()))...>>;
  auto tuple = std::make_tuple(to_expr(std::forward<Args>(args))...);
  return result(function_node<false, decltype(to_expr(
      std::declval<Args>()))...>("COALESCE", std::move(tuple)));
}

template <typename L, typename R>
inline auto nullif(L&& l, R&& r) {
  auto le = to_expr(std::forward<L>(l));
  auto re = to_expr(std::forward<R>(r));
  using result = expression<function_node<false, decltype(le), decltype(re)>>;
  return result(function_node<false, decltype(le), decltype(re)>(
      "NULLIF", std::make_tuple(std::move(le), std::move(re))));
}

template <typename E>
inline auto distinct(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  if constexpr (requires { expr.node.distinct; }) {
    expr.node.distinct = true;
  }
  return expr;
}

template <typename Agg, typename Cond>
inline auto filter(Agg&& agg, Cond&& cond) {
  auto a = to_expr(std::forward<Agg>(agg));
  auto c = to_expr(std::forward<Cond>(cond));
  static_assert(decltype(a)::is_aggregate);
  using result = expression<filter_node<decltype(a), decltype(c)>>;
  return result(filter_node<decltype(a), decltype(c)>(
      std::move(a), std::move(c)));
}

template <typename E>
inline auto cast(E&& e, std::string type_name) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<cast_node<decltype(expr), false>>;
  return result(cast_node<decltype(expr), false>(std::move(expr),
                                                 std::move(type_name)));
}

template <fixed_string TypeName, typename E>
inline auto cast(E&& e) {
  return cast(std::forward<E>(e),
              std::string(std::string_view(TypeName)));
}

template <typename E>
inline auto cast_operator(E&& e, std::string type_name) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<cast_node<decltype(expr), true>>;
  return result(cast_node<decltype(expr), true>(std::move(expr),
                                                std::move(type_name)));
}

inline auto current_date() {
  return expression<keyword_node>(keyword_node(keyword_kind::current_date));
}

inline auto current_timestamp() {
  return expression<keyword_node>(
      keyword_node(keyword_kind::current_timestamp));
}

template <typename Builder>
inline auto subquery(Builder builder) {
  using result = expression<subquery_node<Builder>>;
  return result(subquery_node<Builder>(std::move(builder)));
}

template <typename Builder>
inline auto exists(Builder builder) {
  using result = expression<exists_node<Builder>>;
  return result(exists_node<Builder>(std::move(builder), false));
}

template <typename Builder>
inline auto not_exists(Builder builder) {
  using result = expression<exists_node<Builder>>;
  return result(exists_node<Builder>(std::move(builder), true));
}

template <typename E, typename Builder>
inline auto in_subquery(E&& e, Builder builder) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<in_subquery_node<decltype(expr), Builder>>;
  return result(in_subquery_node<decltype(expr), Builder>(
      std::move(expr), std::move(builder), false));
}

template <typename E, typename Builder>
inline auto not_in_subquery(E&& e, Builder builder) {
  auto expr = to_expr(std::forward<E>(e));
  using result = expression<in_subquery_node<decltype(expr), Builder>>;
  return result(in_subquery_node<decltype(expr), Builder>(
      std::move(expr), std::move(builder), true));
}

template <typename E>
inline auto as(E&& e, std::string alias) {
  auto expr = to_expr(std::forward<E>(e));
  select_item<decltype(expr)> item(std::move(expr));
  item.alias = std::move(alias);
  return item;
}

inline star_item star() { return star_item{}; }

template <typename E>
inline auto asc(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  return order_item<decltype(expr)>(std::move(expr));
}

template <typename E>
inline auto desc(E&& e) {
  auto expr = to_expr(std::forward<E>(e));
  order_item<decltype(expr)> item(std::move(expr));
  item.descending = true;
  return item;
}

template <typename Expr>
inline order_item<Expr> nulls_first(order_item<Expr> item) {
  item.nulls_first = true;
  return item;
}

template <typename Expr>
inline order_item<Expr> nulls_last(order_item<Expr> item) {
  item.nulls_first = false;
  return item;
}

}  // namespace sqlcpp
