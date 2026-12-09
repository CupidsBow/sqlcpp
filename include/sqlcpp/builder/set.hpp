#pragma once

// Set operation builder: UNION / INTERSECT / EXCEPT [ALL].

#include <cstdint>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "../ast/statement.hpp"
#include "select.hpp"

namespace sqlcpp {

class set_builder {
 public:
  explicit set_builder(set_operation_statement statement)
      : statement_(std::move(statement)) {}

  const set_operation_statement& statement() const { return statement_; }

  std::shared_ptr<const statement_base> build_statement() const {
    return std::make_shared<set_operation_statement>(statement_);
  }

  set_builder& order_by(order_item item) & {
    statement_.order_by.push_back(std::move(item));
    return *this;
  }
  set_builder&& order_by(order_item item) && {
    statement_.order_by.push_back(std::move(item));
    return std::move(*this);
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  set_builder& limit(N n) & {
    statement_.limit = expression(static_cast<std::int64_t>(n));
    return *this;
  }
  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  set_builder&& limit(N n) && {
    statement_.limit = expression(static_cast<std::int64_t>(n));
    return std::move(*this);
  }

  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  set_builder& offset(N n) & {
    statement_.offset = expression(static_cast<std::int64_t>(n));
    return *this;
  }
  template <typename N>
    requires std::is_integral_v<std::remove_cvref_t<N>>
  set_builder&& offset(N n) && {
    statement_.offset = expression(static_cast<std::int64_t>(n));
    return std::move(*this);
  }

  table_ref as(std::string alias) const {
    table_ref table;
    table.alias = std::move(alias);
    table.derived = build_statement();
    return table;
  }

  template <typename Right>
  set_builder& union_all(Right&& right) & {
    return append(set_operator::union_, true, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& union_all(Right&& right) && {
    append(set_operator::union_, true, std::forward<Right>(right));
    return std::move(*this);
  }

  template <typename Right>
  set_builder& union_distinct(Right&& right) & {
    return append(set_operator::union_, false, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& union_distinct(Right&& right) && {
    append(set_operator::union_, false, std::forward<Right>(right));
    return std::move(*this);
  }

  template <typename Right>
  set_builder& intersect_all(Right&& right) & {
    return append(set_operator::intersect, true, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& intersect_all(Right&& right) && {
    append(set_operator::intersect, true, std::forward<Right>(right));
    return std::move(*this);
  }

  template <typename Right>
  set_builder& intersect_distinct(Right&& right) & {
    return append(set_operator::intersect, false, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& intersect_distinct(Right&& right) && {
    append(set_operator::intersect, false, std::forward<Right>(right));
    return std::move(*this);
  }

  template <typename Right>
  set_builder& except_all(Right&& right) & {
    return append(set_operator::except, true, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& except_all(Right&& right) && {
    append(set_operator::except, true, std::forward<Right>(right));
    return std::move(*this);
  }

  template <typename Right>
  set_builder& except_distinct(Right&& right) & {
    return append(set_operator::except, false, std::forward<Right>(right));
  }
  template <typename Right>
  set_builder&& except_distinct(Right&& right) && {
    append(set_operator::except, false, std::forward<Right>(right));
    return std::move(*this);
  }

 private:
  template <typename Right>
  set_builder& append(set_operator op, bool all, Right&& right) {
    set_operation_statement next;
    next.op = op;
    next.all = all;
    next.left = build_statement();
    next.right = std::forward<Right>(right).build_statement();
    statement_ = std::move(next);
    return *this;
  }

  set_operation_statement statement_;
};

template <typename Left, typename Right>
set_builder make_set(set_operator op, bool all, Left left, Right right) {
  set_operation_statement statement;
  statement.op = op;
  statement.all = all;
  statement.left = std::move(left).build_statement();
  statement.right = std::move(right).build_statement();
  return set_builder(std::move(statement));
}

template <typename Left, typename Right>
set_builder union_all(Left left, Right right) {
  return make_set(set_operator::union_, true, std::move(left),
                  std::move(right));
}
template <typename Left, typename Right>
set_builder union_distinct(Left left, Right right) {
  return make_set(set_operator::union_, false, std::move(left),
                  std::move(right));
}
template <typename Left, typename Right>
set_builder intersect_all(Left left, Right right) {
  return make_set(set_operator::intersect, true, std::move(left),
                  std::move(right));
}
template <typename Left, typename Right>
set_builder intersect_distinct(Left left, Right right) {
  return make_set(set_operator::intersect, false, std::move(left),
                  std::move(right));
}
template <typename Left, typename Right>
set_builder except_all(Left left, Right right) {
  return make_set(set_operator::except, true, std::move(left),
                  std::move(right));
}
template <typename Left, typename Right>
set_builder except_distinct(Left left, Right right) {
  return make_set(set_operator::except, false, std::move(left),
                  std::move(right));
}

}  // namespace sqlcpp
