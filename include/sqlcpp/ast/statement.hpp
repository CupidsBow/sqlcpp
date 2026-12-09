#pragma once

// Runtime statement AST.  Only SELECT and set operations are in scope.

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "expression.hpp"
#include "table_ref.hpp"

namespace sqlcpp {

enum class statement_kind { select, set_operation };

struct statement_base {
  virtual ~statement_base() = default;
  virtual statement_kind kind() const = 0;
};

using statement_ptr = std::shared_ptr<const statement_base>;

enum class join_kind { inner, left, right, full, cross };

struct join_condition {
  enum class kind { none, on, using_, natural };

  kind type = kind::none;
  expression on;
  std::vector<std::string> using_columns;

  join_condition() = default;
};

struct join_item {
  join_kind kind = join_kind::inner;
  table_ref table;
  join_condition condition;
};

struct from_item {
  table_ref table;
  std::vector<join_item> joins;
};

struct select_item {
  std::optional<expression> expr;
  bool star = false;
  std::string star_qualifier;
  std::optional<std::string> alias;

  select_item() = default;
  select_item(expression e) : expr(std::move(e)) {}

  static select_item star_item() {
    select_item item;
    item.star = true;
    return item;
  }

  static select_item table_star_item(table_ref table) {
    select_item item;
    item.star = true;
    item.star_qualifier = table.qualifier();
    return item;
  }
};

inline select_item as(expression e, std::string alias) {
  select_item item(std::move(e));
  item.alias = std::move(alias);
  return item;
}

inline select_item star() { return select_item::star_item(); }
inline select_item table_star(table_ref table) {
  return select_item::table_star_item(std::move(table));
}

struct order_item {
  expression expr;
  bool descending = false;
  std::optional<bool> nulls_first;

  explicit order_item(expression e) : expr(std::move(e)) {}
};

inline order_item asc(expression e) { return order_item(std::move(e)); }
inline order_item desc(expression e) {
  order_item item(std::move(e));
  item.descending = true;
  return item;
}
inline order_item nulls_first(order_item item) {
  item.nulls_first = true;
  return item;
}
inline order_item nulls_last(order_item item) {
  item.nulls_first = false;
  return item;
}

inline order_item expression::asc() const { return sqlcpp::asc(*this); }
inline order_item expression::desc() const { return sqlcpp::desc(*this); }
inline select_item expression::as(std::string alias) const {
  return sqlcpp::as(*this, std::move(alias));
}

struct group_by_spec {
  enum class kind { none, columns, rollup, cube };

  kind type = kind::none;
  std::vector<expression> columns;
};

struct select_statement final : statement_base {
  std::vector<select_item> projections;
  bool distinct = false;
  std::vector<from_item> from;
  std::optional<expression> where;
  group_by_spec group_by;
  std::optional<expression> having;
  std::vector<order_item> order_by;
  std::optional<expression> limit;
  std::optional<expression> offset;

  statement_kind kind() const override { return statement_kind::select; }
};

enum class set_operator { union_, intersect, except };

struct set_operation_statement final : statement_base {
  set_operator op = set_operator::union_;
  bool all = false;
  statement_ptr left;
  statement_ptr right;
  std::vector<order_item> order_by;
  std::optional<expression> limit;
  std::optional<expression> offset;

  statement_kind kind() const override {
    return statement_kind::set_operation;
  }
};

}  // namespace sqlcpp
