#pragma once

// Fluent SELECT builder over the runtime AST.

#include <cstdint>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "../ast/statement.hpp"
#include "../ast/table_ref.hpp"

namespace sqlcpp {

class select_builder {
 public:
  select_builder() = default;
  explicit select_builder(select_statement statement)
      : statement_(std::move(statement)) {}

  select_builder& distinct() & {
    statement_.distinct = true;
    return *this;
  }
  select_builder&& distinct() && {
    statement_.distinct = true;
    return std::move(*this);
  }

  select_builder& from(table_ref table) & {
    statement_.from.push_back(from_item{std::move(table), {}});
    return *this;
  }
  select_builder&& from(table_ref table) && {
    statement_.from.push_back(from_item{std::move(table), {}});
    return std::move(*this);
  }

  select_builder& where(expression expr) & {
    statement_.where = std::move(expr);
    return *this;
  }
  select_builder&& where(expression expr) && {
    statement_.where = std::move(expr);
    return std::move(*this);
  }

  template <typename... Args>
  select_builder& group_by(Args&&... args) & {
    statement_.group_by.type = group_by_spec::kind::columns;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return *this;
  }
  template <typename... Args>
  select_builder&& group_by(Args&&... args) && {
    statement_.group_by.type = group_by_spec::kind::columns;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return std::move(*this);
  }

  template <typename... Args>
  select_builder& rollup(Args&&... args) & {
    statement_.group_by.type = group_by_spec::kind::rollup;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return *this;
  }
  template <typename... Args>
  select_builder&& rollup(Args&&... args) && {
    statement_.group_by.type = group_by_spec::kind::rollup;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return std::move(*this);
  }

  template <typename... Args>
  select_builder& cube(Args&&... args) & {
    statement_.group_by.type = group_by_spec::kind::cube;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return *this;
  }
  template <typename... Args>
  select_builder&& cube(Args&&... args) && {
    statement_.group_by.type = group_by_spec::kind::cube;
    (statement_.group_by.columns.emplace_back(
         std::forward<Args>(args)), ...);
    return std::move(*this);
  }

  select_builder& having(expression expr) & {
    statement_.having = std::move(expr);
    return *this;
  }
  select_builder&& having(expression expr) && {
    statement_.having = std::move(expr);
    return std::move(*this);
  }

  select_builder& order_by(order_item item) & {
    statement_.order_by.push_back(std::move(item));
    return *this;
  }
  select_builder&& order_by(order_item item) && {
    statement_.order_by.push_back(std::move(item));
    return std::move(*this);
  }

  template <typename... Items>
  select_builder& order_by(order_item first, Items... rest) & {
    statement_.order_by.push_back(std::move(first));
    (statement_.order_by.push_back(std::move(rest)), ...);
    return *this;
  }
  template <typename... Items>
  select_builder&& order_by(order_item first, Items... rest) && {
    statement_.order_by.push_back(std::move(first));
    (statement_.order_by.push_back(std::move(rest)), ...);
    return std::move(*this);
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  select_builder& limit(N n) & {
    statement_.limit = expression(static_cast<std::int64_t>(n));
    return *this;
  }
  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  select_builder&& limit(N n) && {
    statement_.limit = expression(static_cast<std::int64_t>(n));
    return std::move(*this);
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  select_builder& offset(N n) & {
    statement_.offset = expression(static_cast<std::int64_t>(n));
    return *this;
  }
  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  select_builder&& offset(N n) && {
    statement_.offset = expression(static_cast<std::int64_t>(n));
    return std::move(*this);
  }

  std::shared_ptr<const statement_base> build_statement() const {
    return std::make_shared<select_statement>(statement_);
  }

  table_ref as(std::string alias) const {
    table_ref table;
    table.alias = std::move(alias);
    table.derived = std::make_shared<select_statement>(statement_);
    return table;
  }

  template <join_kind Kind = join_kind::inner>
  select_builder& join(table_ref table) & {
    add_join(Kind, std::move(table));
    return *this;
  }
  template <join_kind Kind = join_kind::inner>
  select_builder&& join(table_ref table) && {
    add_join(Kind, std::move(table));
    return std::move(*this);
  }

  select_builder& left_join(table_ref table) & {
    add_join(join_kind::left, std::move(table));
    return *this;
  }
  select_builder&& left_join(table_ref table) && {
    add_join(join_kind::left, std::move(table));
    return std::move(*this);
  }

  select_builder& right_join(table_ref table) & {
    add_join(join_kind::right, std::move(table));
    return *this;
  }
  select_builder&& right_join(table_ref table) && {
    add_join(join_kind::right, std::move(table));
    return std::move(*this);
  }

  select_builder& full_join(table_ref table) & {
    add_join(join_kind::full, std::move(table));
    return *this;
  }
  select_builder&& full_join(table_ref table) && {
    add_join(join_kind::full, std::move(table));
    return std::move(*this);
  }

  select_builder& cross_join(table_ref table) & {
    add_join(join_kind::cross, std::move(table));
    return *this;
  }
  select_builder&& cross_join(table_ref table) && {
    add_join(join_kind::cross, std::move(table));
    return std::move(*this);
  }

  select_builder& natural_join(table_ref table) & {
    add_join(join_kind::inner, std::move(table));
    if (!statement_.from.empty()) {
      statement_.from.back().joins.back().condition.type =
          join_condition::kind::natural;
    }
    return *this;
  }
  select_builder&& natural_join(table_ref table) && {
    add_join(join_kind::inner, std::move(table));
    if (!statement_.from.empty()) {
      statement_.from.back().joins.back().condition.type =
          join_condition::kind::natural;
    }
    return std::move(*this);
  }

  select_builder& on(expression expr) & {
    if (!statement_.from.empty() && !statement_.from.back().joins.empty()) {
      auto& condition = statement_.from.back().joins.back().condition;
      condition.type = join_condition::kind::on;
      condition.on = std::move(expr);
    }
    return *this;
  }
  select_builder&& on(expression expr) && {
    if (!statement_.from.empty() && !statement_.from.back().joins.empty()) {
      auto& condition = statement_.from.back().joins.back().condition;
      condition.type = join_condition::kind::on;
      condition.on = std::move(expr);
    }
    return std::move(*this);
  }

  template <typename... Names>
  select_builder& using_(Names... names) & {
    if (!statement_.from.empty() && !statement_.from.back().joins.empty()) {
      auto& condition = statement_.from.back().joins.back().condition;
      condition.type = join_condition::kind::using_;
      (condition.using_columns.emplace_back(std::forward<Names>(names)), ...);
    }
    return *this;
  }
  template <typename... Names>
  select_builder&& using_(Names... names) && {
    if (!statement_.from.empty() && !statement_.from.back().joins.empty()) {
      auto& condition = statement_.from.back().joins.back().condition;
      condition.type = join_condition::kind::using_;
      (condition.using_columns.emplace_back(std::forward<Names>(names)), ...);
    }
    return std::move(*this);
  }

  const select_statement& statement() const { return statement_; }
  select_statement& statement() { return statement_; }

 private:
  void add_join(join_kind kind, table_ref table) {
    if (statement_.from.empty()) {
      statement_.from.push_back(from_item{});
    }
    join_item join;
    join.kind = kind;
    join.table = std::move(table);
    statement_.from.back().joins.push_back(std::move(join));
  }

  select_statement statement_;
};

inline select_item to_select_item(select_item item) { return item; }

template <typename T>
select_item to_select_item(T&& value) {
  return select_item(expression(std::forward<T>(value)));
}

}  // namespace sqlcpp
