#pragma once

// Runtime expression AST.

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../schema_core.hpp"
#include "../value.hpp"

namespace sqlcpp {

class statement_base;
class expression;
struct value_expression_node;
struct select_item;
struct order_item;

enum class expression_kind {
  column,
  value,
  unary,
  binary,
  is_null,
  boolean_test,
  like,
  between,
  in_list,
  ordinal,
  function,
  cast,
  keyword,
  scalar_subquery,
  exists,
  in_subquery,
};

enum class unary_op { logical_not, negate };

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

struct expression_node {
  virtual ~expression_node() = default;
  virtual expression_kind kind() const = 0;
};

class expression {
 public:
  expression() = default;
  explicit expression(std::shared_ptr<const expression_node> node)
      : node_(std::move(node)) {}

  template <fixed_string Table, fixed_string Name, typename T,
            std::size_t MaxLength, typename Default>
  expression(const column<Table, Name, T, MaxLength, Default>&);

  expression(std::nullptr_t);
  expression(std::nullopt_t);
  expression(bool value);
  expression(std::string value);
  expression(std::string_view value);
  expression(const char* value);
  expression(const types::uuid& value);
  expression(const types::jsonb& value);

  template <typename T>
    requires(std::is_integral_v<std::remove_cvref_t<T>> &&
             !std::is_same_v<std::remove_cvref_t<T>, bool>)
  expression(T value) : node_(make_value_node(value)) {}

  template <typename T>
    requires std::is_floating_point_v<std::remove_cvref_t<T>>
  expression(T value) : node_(make_value_node(value)) {}

  template <typename T>
  expression(const std::optional<T>& value)
      : node_(std::make_shared<value_expression_node>(
            detail::make_optional_parameter(value))) {}

  order_item asc() const;
  order_item desc() const;
  select_item as(std::string alias) const;

  const expression_node& node() const { return *node_; }
  const std::shared_ptr<const expression_node>& node_ptr() const {
    return node_;
  }
  explicit operator bool() const { return node_ != nullptr; }

 private:
  template <typename T>
  static std::shared_ptr<const expression_node> make_value_node(T value) {
    return std::make_shared<value_expression_node>(
        detail::make_parameter(value));
  }

  std::shared_ptr<const expression_node> node_;
};

struct column_expression_node : expression_node {
  std::string qualifier;
  std::string name;

  column_expression_node(std::string q, std::string n)
      : qualifier(std::move(q)), name(std::move(n)) {}

  expression_kind kind() const override { return expression_kind::column; }
};

struct value_expression_node : expression_node {
  parameter value;

  explicit value_expression_node(parameter v) : value(std::move(v)) {}

  expression_kind kind() const override { return expression_kind::value; }
};

struct unary_expression_node : expression_node {
  unary_op op;
  expression operand;

  unary_expression_node(unary_op o, expression e)
      : op(o), operand(std::move(e)) {}

  expression_kind kind() const override { return expression_kind::unary; }
};

struct binary_expression_node : expression_node {
  binary_op op;
  expression lhs;
  expression rhs;

  binary_expression_node(binary_op o, expression l, expression r)
      : op(o), lhs(std::move(l)), rhs(std::move(r)) {}

  expression_kind kind() const override { return expression_kind::binary; }
};

struct is_null_expression_node : expression_node {
  expression operand;
  bool negated;

  is_null_expression_node(expression e, bool n)
      : operand(std::move(e)), negated(n) {}

  expression_kind kind() const override { return expression_kind::is_null; }
};

enum class boolean_test_kind { is_true, is_false, is_unknown };

struct boolean_test_expression_node : expression_node {
  expression operand;
  boolean_test_kind test;

  boolean_test_expression_node(expression e, boolean_test_kind t)
      : operand(std::move(e)), test(t) {}

  expression_kind kind() const override {
    return expression_kind::boolean_test;
  }
};

enum class like_kind { like, ilike };

struct like_expression_node : expression_node {
  expression operand;
  expression pattern;
  like_kind like_type;
  bool negated;
  std::optional<expression> escape;

  like_expression_node(expression e, expression p, like_kind k, bool n,
                       std::optional<expression> esc = {})
      : operand(std::move(e)),
        pattern(std::move(p)),
        like_type(k),
        negated(n),
        escape(std::move(esc)) {}

  expression_kind kind() const override { return expression_kind::like; }
};

struct between_expression_node : expression_node {
  expression operand;
  expression low;
  expression high;
  bool negated;

  between_expression_node(expression e, expression l, expression h, bool n)
      : operand(std::move(e)), low(std::move(l)), high(std::move(h)),
        negated(n) {}

  expression_kind kind() const override { return expression_kind::between; }
};

struct function_expression_node : expression_node {
  std::string name;
  std::vector<expression> args;
  bool distinct = false;
  std::optional<expression> filter_condition;
  bool star = false;

  expression_kind kind() const override { return expression_kind::function; }
};

struct cast_expression_node : expression_node {
  expression operand;
  std::string type_name;
  bool use_operator;

  cast_expression_node(expression e, std::string t, bool op = false)
      : operand(std::move(e)), type_name(std::move(t)), use_operator(op) {}

  expression_kind kind() const override { return expression_kind::cast; }
};

enum class keyword_kind { current_date, current_timestamp };

struct keyword_expression_node : expression_node {
  keyword_kind keyword;

  explicit keyword_expression_node(keyword_kind k) : keyword(k) {}

  expression_kind kind() const override { return expression_kind::keyword; }
};

struct scalar_subquery_expression_node : expression_node {
  std::shared_ptr<const statement_base> subquery;

  explicit scalar_subquery_expression_node(
      std::shared_ptr<const statement_base> s)
      : subquery(std::move(s)) {}

  expression_kind kind() const override {
    return expression_kind::scalar_subquery;
  }
};

struct exists_expression_node : expression_node {
  std::shared_ptr<const statement_base> subquery;
  bool negated;

  exists_expression_node(std::shared_ptr<const statement_base> s, bool n)
      : subquery(std::move(s)), negated(n) {}

  expression_kind kind() const override { return expression_kind::exists; }
};

struct in_subquery_expression_node : expression_node {
  expression operand;
  std::shared_ptr<const statement_base> subquery;
  bool negated;

  in_subquery_expression_node(expression e,
                              std::shared_ptr<const statement_base> s,
                              bool n)
      : operand(std::move(e)), subquery(std::move(s)), negated(n) {}

  expression_kind kind() const override {
    return expression_kind::in_subquery;
  }
};

struct ordinal_expression_node : expression_node {
  std::int64_t value;

  explicit ordinal_expression_node(std::int64_t v) : value(v) {}

  expression_kind kind() const override { return expression_kind::ordinal; }
};

struct in_list_expression_node : expression_node {
  expression operand;
  std::vector<expression> values;
  bool negated;

  in_list_expression_node(expression e, std::vector<expression> v, bool n)
      : operand(std::move(e)), values(std::move(v)), negated(n) {}

  expression_kind kind() const override { return expression_kind::in_list; }
};

// ---------------------------------------------------------------------------
// Constructors / helpers
// ---------------------------------------------------------------------------
inline expression::expression(std::nullptr_t)
    : node_(std::make_shared<value_expression_node>(nullptr)) {}

inline expression::expression(std::nullopt_t)
    : node_(std::make_shared<value_expression_node>(nullptr)) {}

inline expression::expression(bool value)
    : node_(std::make_shared<value_expression_node>(value)) {}

inline expression::expression(std::string value)
    : node_(std::make_shared<value_expression_node>(std::move(value))) {}

inline expression::expression(std::string_view value)
    : node_(std::make_shared<value_expression_node>(std::string(value))) {}

inline expression::expression(const char* value)
    : node_(std::make_shared<value_expression_node>(std::string(value))) {}

inline expression::expression(const types::uuid& value)
    : node_(std::make_shared<value_expression_node>(value)) {}

inline expression::expression(const types::jsonb& value)
    : node_(std::make_shared<value_expression_node>(value)) {}

template <fixed_string Table, fixed_string Name, typename T,
          std::size_t MaxLength, typename Default>
expression::expression(
    const column<Table, Name, T, MaxLength, Default>&)
    : node_(std::make_shared<column_expression_node>(
          std::string(std::string_view(Table)), std::string(std::string_view(Name)))) {}

inline expression make_unary(unary_op op, expression e) {
  return expression(
      std::make_shared<unary_expression_node>(op, std::move(e)));
}

inline expression make_binary(binary_op op, expression l, expression r) {
  return expression(
      std::make_shared<binary_expression_node>(op, std::move(l), std::move(r)));
}

inline expression operator==(expression l, expression r) {
  return make_binary(binary_op::equal, std::move(l), std::move(r));
}
inline expression operator!=(expression l, expression r) {
  return make_binary(binary_op::not_equal, std::move(l), std::move(r));
}
inline expression operator<(expression l, expression r) {
  return make_binary(binary_op::less, std::move(l), std::move(r));
}
inline expression operator<=(expression l, expression r) {
  return make_binary(binary_op::less_equal, std::move(l), std::move(r));
}
inline expression operator>(expression l, expression r) {
  return make_binary(binary_op::greater, std::move(l), std::move(r));
}
inline expression operator>=(expression l, expression r) {
  return make_binary(binary_op::greater_equal, std::move(l), std::move(r));
}
inline expression operator&&(expression l, expression r) {
  return make_binary(binary_op::logical_and, std::move(l), std::move(r));
}
inline expression operator||(expression l, expression r) {
  return make_binary(binary_op::logical_or, std::move(l), std::move(r));
}
inline expression operator!(expression e) {
  return make_unary(unary_op::logical_not, std::move(e));
}
inline expression operator-(expression e) {
  return make_unary(unary_op::negate, std::move(e));
}

inline expression is_null(expression e) {
  return expression(std::make_shared<is_null_expression_node>(
      std::move(e), false));
}
inline expression is_not_null(expression e) {
  return expression(std::make_shared<is_null_expression_node>(
      std::move(e), true));
}
inline expression is_true(expression e) {
  return expression(std::make_shared<boolean_test_expression_node>(
      std::move(e), boolean_test_kind::is_true));
}
inline expression is_false(expression e) {
  return expression(std::make_shared<boolean_test_expression_node>(
      std::move(e), boolean_test_kind::is_false));
}
inline expression is_unknown(expression e) {
  return expression(std::make_shared<boolean_test_expression_node>(
      std::move(e), boolean_test_kind::is_unknown));
}
inline expression between(expression e, expression low, expression high) {
  return expression(std::make_shared<between_expression_node>(
      std::move(e), std::move(low), std::move(high), false));
}
inline expression not_between(expression e, expression low, expression high) {
  return expression(std::make_shared<between_expression_node>(
      std::move(e), std::move(low), std::move(high), true));
}

template <typename... Values>
expression in(expression e, Values&&... values) {
  std::vector<expression> list;
  list.reserve(sizeof...(Values));
  (list.emplace_back(std::forward<Values>(values)), ...);
  return expression(std::make_shared<in_list_expression_node>(
      std::move(e), std::move(list), false));
}

template <typename... Values>
expression not_in(expression e, Values&&... values) {
  std::vector<expression> list;
  list.reserve(sizeof...(Values));
  (list.emplace_back(std::forward<Values>(values)), ...);
  return expression(std::make_shared<in_list_expression_node>(
      std::move(e), std::move(list), true));
}

inline expression like(expression e, expression pattern,
                       std::optional<expression> escape = {}) {
  return expression(std::make_shared<like_expression_node>(
      std::move(e), std::move(pattern), like_kind::like, false,
      std::move(escape)));
}
inline expression not_like(expression e, expression pattern,
                           std::optional<expression> escape = {}) {
  return expression(std::make_shared<like_expression_node>(
      std::move(e), std::move(pattern), like_kind::like, true,
      std::move(escape)));
}
inline expression ilike(expression e, expression pattern,
                        std::optional<expression> escape = {}) {
  return expression(std::make_shared<like_expression_node>(
      std::move(e), std::move(pattern), like_kind::ilike, false,
      std::move(escape)));
}
inline expression not_ilike(expression e, expression pattern,
                            std::optional<expression> escape = {}) {
  return expression(std::make_shared<like_expression_node>(
      std::move(e), std::move(pattern), like_kind::ilike, true,
      std::move(escape)));
}
inline expression concat(expression lhs, expression rhs) {
  return make_binary(binary_op::concat, std::move(lhs), std::move(rhs));
}
template <typename... Args>
expression concat(expression first, expression second, Args&&... rest) {
  expression result = concat(std::move(first), std::move(second));
  ((result = concat(std::move(result), expression(std::forward<Args>(rest)))),
   ...);
  return result;
}
inline expression ordinal(std::int64_t position) {
  return expression(
      std::make_shared<ordinal_expression_node>(position));
}

inline expression is_distinct_from(expression l, expression r) {
  return make_binary(binary_op::is_distinct_from, std::move(l), std::move(r));
}
inline expression is_not_distinct_from(expression l, expression r) {
  return make_binary(binary_op::is_not_distinct_from, std::move(l), std::move(r));
}


// ---------------------------------------------------------------------------
// Function / aggregate helpers
// ---------------------------------------------------------------------------
inline expression make_function(std::string name,
                                std::vector<expression> args,
                                bool distinct = false,
                                std::optional<expression> filter_condition = {},
                                bool star = false) {
  auto node = std::make_shared<function_expression_node>();
  node->name = std::move(name);
  node->args = std::move(args);
  node->distinct = distinct;
  node->filter_condition = std::move(filter_condition);
  node->star = star;
  return expression(std::move(node));
}

template <typename... Args>
expression fn(std::string name, Args&&... args) {
  std::vector<expression> list;
  list.reserve(sizeof...(Args));
  (list.emplace_back(std::forward<Args>(args)), ...);
  return make_function(std::move(name), std::move(list));
}

inline expression count() {
  return make_function("COUNT", {}, false, {}, true);
}
template <typename Arg>
expression count(Arg&& arg) {
  return make_function("COUNT", {expression(std::forward<Arg>(arg))});
}
template <typename Arg>
expression sum(Arg&& arg) {
  return make_function("SUM", {expression(std::forward<Arg>(arg))});
}
template <typename Arg>
expression avg(Arg&& arg) {
  return make_function("AVG", {expression(std::forward<Arg>(arg))});
}
template <typename Arg>
expression min(Arg&& arg) {
  return make_function("MIN", {expression(std::forward<Arg>(arg))});
}
template <typename Arg>
expression max(Arg&& arg) {
  return make_function("MAX", {expression(std::forward<Arg>(arg))});
}

inline expression coalesce(std::vector<expression> args) {
  return make_function("COALESCE", std::move(args));
}
template <typename... Args>
expression coalesce(Args&&... args) {
  std::vector<expression> list;
  list.reserve(sizeof...(Args));
  (list.emplace_back(std::forward<Args>(args)), ...);
  return make_function("COALESCE", std::move(list));
}
inline expression nullif(expression lhs, expression rhs) {
  return make_function("NULLIF",
                       {std::move(lhs), std::move(rhs)});
}

inline expression distinct(expression e) {
  if (e.node().kind() != expression_kind::function) {
    return e;
  }
  const auto& fn_node = static_cast<const function_expression_node&>(
      e.node());
  auto copy = std::make_shared<function_expression_node>(fn_node);
  copy->distinct = true;
  return expression(std::move(copy));
}

inline expression filter(expression e, expression condition) {
  if (e.node().kind() != expression_kind::function) {
    return e;
  }
  const auto& fn_node = static_cast<const function_expression_node&>(
      e.node());
  auto copy = std::make_shared<function_expression_node>(fn_node);
  copy->filter_condition = std::move(condition);
  return expression(std::move(copy));
}

// ---------------------------------------------------------------------------
// CAST / subqueries
// ---------------------------------------------------------------------------
inline expression cast(expression operand, std::string type_name) {
  return expression(std::make_shared<cast_expression_node>(
      std::move(operand), std::move(type_name)));
}

template <fixed_string TypeName>
expression cast(expression operand) {
  return cast(std::move(operand), std::string(std::string_view(TypeName)));
}

inline expression cast_operator(expression operand, std::string type_name) {
  return expression(std::make_shared<cast_expression_node>(
      std::move(operand), std::move(type_name), true));
}

inline expression current_date() {
  return expression(std::make_shared<keyword_expression_node>(
      keyword_kind::current_date));
}

inline expression current_timestamp() {
  return expression(std::make_shared<keyword_expression_node>(
      keyword_kind::current_timestamp));
}

template <typename Builder>
  requires requires(const Builder& b) { b.build_statement(); }
expression subquery(Builder builder) {
  return expression(std::make_shared<scalar_subquery_expression_node>(
      std::move(builder).build_statement()));
}

template <typename Builder>
  requires requires(const Builder& b) { b.build_statement(); }
expression exists(Builder builder) {
  return expression(std::make_shared<exists_expression_node>(
      std::move(builder).build_statement(), false));
}

template <typename Builder>
  requires requires(const Builder& b) { b.build_statement(); }
expression not_exists(Builder builder) {
  return expression(std::make_shared<exists_expression_node>(
      std::move(builder).build_statement(), true));
}

template <typename Builder>
  requires requires(const Builder& b) { b.build_statement(); }
expression in_subquery(expression operand, Builder builder) {
  return expression(std::make_shared<in_subquery_expression_node>(
      std::move(operand), std::move(builder).build_statement(), false));
}

template <typename Builder>
  requires requires(const Builder& b) { b.build_statement(); }
expression not_in_subquery(expression operand, Builder builder) {
  return expression(std::make_shared<in_subquery_expression_node>(
      std::move(operand), std::move(builder).build_statement(), true));
}

// ---------------------------------------------------------------------------
// Arithmetic
// ---------------------------------------------------------------------------
inline expression operator+(expression l, expression r) {
  return make_binary(binary_op::add, std::move(l), std::move(r));
}
inline expression operator-(expression l, expression r) {
  return make_binary(binary_op::sub, std::move(l), std::move(r));
}
inline expression operator*(expression l, expression r) {
  return make_binary(binary_op::mul, std::move(l), std::move(r));
}
inline expression operator/(expression l, expression r) {
  return make_binary(binary_op::div, std::move(l), std::move(r));
}
inline expression operator%(expression l, expression r) {
  return make_binary(binary_op::mod, std::move(l), std::move(r));
}

}
  // namespace sqlcpp
