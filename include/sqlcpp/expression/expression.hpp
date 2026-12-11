#pragma once

// 文件：expression/expression.hpp
//
// 内容：
//   - expression<Node>
//   - select_item、order_item、star_item
//   - 表达式推导指南和 is_expression_v
//
// 作用：
//   包装表达式节点，保留 value_type、tables、nullable、is_aggregate，
//   并提供 as()、asc()、desc() 等查询构建接口。
//
// 示例：
//   auto e = to_expr(t.id);
//   auto item = e.as("id");
//   auto order = e.desc();


#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include "../node/column.hpp"
#include "../node/literal.hpp"
#include "../schema_core.hpp"
#include "traits.hpp"

namespace sqlcpp {

template <typename Node>
struct expression;

template <typename Expr>
struct select_item;
template <typename Expr>
struct order_item;

template <typename Node>
struct expression {
  using node_type = Node;
  using value_type = typename Node::value_type;
  using tables = typename Node::tables;
  static constexpr bool nullable = Node::nullable;
  static constexpr bool is_aggregate = Node::is_aggregate;

  Node node;

  expression(Node n) : node(std::move(n)) {}

  select_item<expression> as(std::string alias) const;
  order_item<expression> asc() const;
  order_item<expression> desc() const;
};

template <typename T>
expression(T) -> expression<literal_node<literal_value_t<T>,
                                         literal_traits<T>::nullable>>;

template <typename C>
  requires is_column_v<C>
expression(const C&) -> expression<column_node<C>>;

template <typename Expr>
struct select_item {
  Expr expr;
  std::optional<std::string> alias;

  explicit select_item(Expr e) : expr(std::move(e)) {}
};

struct star_item {
  std::string qualifier;
};

template <typename Expr>
struct order_item {
  Expr expr;
  bool descending = false;
  std::optional<bool> nulls_first;

  explicit order_item(Expr e) : expr(std::move(e)) {}
};

template <typename T>
struct is_expression_type : std::false_type {};

template <typename N>
struct is_expression_type<expression<N>> : std::true_type {};

template <typename T>
inline constexpr bool is_expression_v =
    is_expression_type<std::remove_cvref_t<T>>::value;

template <typename T>
inline constexpr bool is_expr_operand_v =
    is_expression_v<T> || is_column_v<std::remove_cvref_t<T>>;

template <typename L, typename R>
inline constexpr bool has_expr_operand_v =
    is_expr_operand_v<L> || is_expr_operand_v<R>;

template <typename Node>
select_item<expression<Node>> expression<Node>::as(std::string alias) const {
  select_item<expression<Node>> item(*this);
  item.alias = std::move(alias);
  return item;
}

template <typename Node>
order_item<expression<Node>> expression<Node>::asc() const {
  return order_item<expression<Node>>(*this);
}

template <typename Node>
order_item<expression<Node>> expression<Node>::desc() const {
  order_item<expression<Node>> item(*this);
  item.descending = true;
  return item;
}

}  // namespace sqlcpp
