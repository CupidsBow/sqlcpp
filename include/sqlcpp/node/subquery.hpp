#pragma once

// 文件：node/subquery.hpp
//
// 内容：
//   - subquery_node、exists_node、in_subquery_node
//
// 作用：
//   表示标量子查询、EXISTS 和 IN 子查询。
//
// 示例：
//   auto s = subquery(db.select(max(t.id)).from(t));
//   auto e = exists(db.select(t.id).from(t).where(t.id == 1));


#include <utility>

#include "../expression/traits.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

template <typename Builder>
struct subquery_node {
  using value_type = unknown_type;
  using tables = type_list<>;
  static constexpr bool nullable = true;
  static constexpr bool is_aggregate = false;

  Builder builder;
  explicit subquery_node(Builder b) : builder(std::move(b)) {}
};

template <typename Builder>
struct exists_node {
  using value_type = bool;
  using tables = type_list<>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = false;

  Builder builder;
  bool negated;
  exists_node(Builder b, bool n) : builder(std::move(b)), negated(n) {}
};

template <typename E, typename Builder>
struct in_subquery_node {
  using value_type = bool;
  using tables = typename E::tables;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = E::is_aggregate;

  E operand;
  Builder builder;
  bool negated;

  in_subquery_node(E e, Builder b, bool n)
      : operand(std::move(e)), builder(std::move(b)), negated(n) {}
};

}  // namespace sqlcpp
