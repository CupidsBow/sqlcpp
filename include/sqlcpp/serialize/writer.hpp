#pragma once

// 文件：serialize/writer.hpp
//
// 内容：
//   - write_context
//   - 表达式节点、表引用、投影项和排序项的 to_sql 重载
//
// 作用：
//   把 typed expression/builder 序列化为 SQL 和参数。
//
// 示例：
//   write_context ctx{postgresql};
//   sqlcpp::to_sql(ctx, data_sources::id == 1);
//   query q{ctx.sql, ctx.params};


// Typed AST -> SQL text + parameters.

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "../dialect/dialect.hpp"
#include "../expression/expression.hpp"
#include "../node/nodes.hpp"
#include "../table_ref.hpp"
#include "../value.hpp"

namespace sqlcpp {

struct write_context {
  const dialect& dialect_;
  std::string sql;
  std::vector<parameter> params;

  explicit write_context(const dialect& d) : dialect_(d) {}

  void add_parameter(parameter p) {
    sql += dialect_.placeholder(params.size() + 1);
    params.push_back(std::move(p));
  }
};

inline void write_qualified_identifier(write_context& ctx,
                                       std::string_view name) {
  std::size_t start = 0;
  bool first = true;
  while (true) {
    const std::size_t dot = name.find('.', start);
    const std::string_view part =
        name.substr(start, dot == std::string_view::npos
                               ? std::string_view::npos
                               : dot - start);
    if (!first) {
      ctx.sql += '.';
    }
    ctx.sql += ctx.dialect_.quote_identifier(part);
    first = false;
    if (dot == std::string_view::npos) {
      break;
    }
    start = dot + 1;
  }
}

template <typename Node>
void to_sql(write_context& ctx, const expression<Node>& expr);

template <typename Node>
void to_sql(write_context& ctx, const Node& node);

inline void write_expression_list(write_context& ctx) { (void)ctx; }

template <typename First, typename... Rest>
void write_expression_list(write_context& ctx, const First& first,
                           const Rest&... rest) {
  to_sql(ctx, first);
  if constexpr (sizeof...(Rest) > 0) {
    ctx.sql += ", ";
    write_expression_list(ctx, rest...);
  }
}

template <typename Tuple, std::size_t... I>
void write_expression_tuple(write_context& ctx, const Tuple& tuple,
                            std::index_sequence<I...>) {
  bool first = true;
  ((ctx.sql += first ? "" : ", ",
    to_sql(ctx, std::get<I>(tuple)),
    first = false), ...);
  (void)first;
}

template <typename Tuple, std::size_t... I>
void write_in_values(write_context& ctx, const Tuple& tuple,
                     std::index_sequence<I...>) {
  write_expression_tuple(ctx, tuple, std::index_sequence<I...>{});
}

inline std::string_view binary_symbol(binary_op op) {
  switch (op) {
    case binary_op::equal: return " = ";
    case binary_op::not_equal: return " <> ";
    case binary_op::less: return " < ";
    case binary_op::less_equal: return " <= ";
    case binary_op::greater: return " > ";
    case binary_op::greater_equal: return " >= ";
    case binary_op::logical_and: return " AND ";
    case binary_op::logical_or: return " OR ";
    case binary_op::add: return " + ";
    case binary_op::sub: return " - ";
    case binary_op::mul: return " * ";
    case binary_op::div: return " / ";
    case binary_op::mod: return " % ";
    case binary_op::concat: return " || ";
    case binary_op::is_distinct_from: return " IS DISTINCT FROM ";
    case binary_op::is_not_distinct_from: return " IS NOT DISTINCT FROM ";
  }
  return " = ";
}

template <typename Tuple, std::size_t... I>
void write_function_args(write_context& ctx, const Tuple& args,
                         std::index_sequence<I...>) {
  write_expression_tuple(ctx, args, std::index_sequence<I...>{});
}

template <bool Aggregate, typename... Args>
void to_sql(write_context& ctx,
            const function_node<Aggregate, Args...>& node) {
  ctx.sql += node.name;
  ctx.sql += '(';
  if (node.distinct) {
    ctx.sql += "DISTINCT ";
  }
  if (node.star) {
    ctx.sql += '*';
  } else {
    write_function_args(ctx, node.args,
                        std::index_sequence_for<Args...>{});
  }
  ctx.sql += ')';
}

template <typename E, bool OperatorForm>
void to_sql(write_context& ctx, const cast_node<E, OperatorForm>& node) {
  if constexpr (OperatorForm) {
    to_sql(ctx, node.operand);
    ctx.sql += "::";
    ctx.sql += node.type_name;
  } else {
    ctx.sql += "CAST(";
    to_sql(ctx, node.operand);
    ctx.sql += " AS ";
    ctx.sql += node.type_name;
    ctx.sql += ')';
  }
}

template <typename E>
void to_sql(write_context& ctx, const column_node<E>& node) {
  if (!node.qualifier.empty()) {
    write_qualified_identifier(ctx, node.qualifier);
    ctx.sql += '.';
  }
  ctx.sql += ctx.dialect_.quote_identifier(node.name);
}

template <typename Ref, typename Column>
void to_sql(write_context& ctx, const column_ref_node<Ref, Column>& node) {
  if (!node.qualifier.empty()) {
    write_qualified_identifier(ctx, node.qualifier);
    ctx.sql += '.';
  }
  ctx.sql += ctx.dialect_.quote_identifier(node.name);
}

template <typename Ref>
void to_sql(write_context& ctx, const unknown_column_node<Ref>& node) {
  if (!node.qualifier.empty()) {
    write_qualified_identifier(ctx, node.qualifier);
    ctx.sql += '.';
  }
  ctx.sql += ctx.dialect_.quote_identifier(node.name);
}

template <typename T, bool Nullable>
void to_sql(write_context& ctx, const literal_node<T, Nullable>& node) {
  ctx.add_parameter(node.value);
}

template <typename E>
void to_sql(write_context& ctx, const unary_node<E>& node) {
  ctx.sql += '(';
  ctx.sql += node.op == unary_op::logical_not ? "NOT " : "-";
  to_sql(ctx, node.operand);
  ctx.sql += ')';
}

template <binary_op Op, typename L, typename R>
void to_sql(write_context& ctx, const binary_node<Op, L, R>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.lhs);
  ctx.sql += binary_symbol(Op);
  to_sql(ctx, node.rhs);
  ctx.sql += ')';
}

template <typename E>
void to_sql(write_context& ctx, const is_null_node<E>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  ctx.sql += node.negated ? " IS NOT NULL)" : " IS NULL)";
}

template <typename E>
void to_sql(write_context& ctx, const boolean_test_node<E>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  switch (node.test) {
    case boolean_test_kind::is_true: ctx.sql += " IS TRUE)"; break;
    case boolean_test_kind::is_false: ctx.sql += " IS FALSE)"; break;
    case boolean_test_kind::is_unknown: ctx.sql += " IS UNKNOWN)"; break;
  }
}

template <typename E, typename P, typename Escape>
void to_sql(write_context& ctx, const like_node<E, P, Escape>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  if (node.negated) {
    ctx.sql += node.kind == like_kind::ilike ? " NOT ILIKE " : " NOT LIKE ";
  } else {
    ctx.sql += node.kind == like_kind::ilike ? " ILIKE " : " LIKE ";
  }
  to_sql(ctx, node.pattern);
  if constexpr (!std::is_same_v<Escape, no_escape>) {
    ctx.sql += " ESCAPE ";
    to_sql(ctx, *node.escape);
  }
  ctx.sql += ')';
}

template <typename E, typename L, typename H>
void to_sql(write_context& ctx, const between_node<E, L, H>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  ctx.sql += node.negated ? " NOT BETWEEN " : " BETWEEN ";
  to_sql(ctx, node.low);
  ctx.sql += " AND ";
  to_sql(ctx, node.high);
  ctx.sql += ')';
}

template <typename E, typename... Values>
void to_sql(write_context& ctx, const in_list_node<E, Values...>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  ctx.sql += node.negated ? " NOT IN (" : " IN (";
  write_in_values(ctx, node.values, std::index_sequence_for<Values...>{});
  ctx.sql += "))";
}

template <typename Agg, typename Cond>
void to_sql(write_context& ctx, const filter_node<Agg, Cond>& node) {
  to_sql(ctx, node.aggregate);
  ctx.sql += " FILTER (WHERE ";
  to_sql(ctx, node.condition);
  ctx.sql += ')';
}

inline void to_sql(write_context& ctx, const keyword_node& node) {
  ctx.sql += node.keyword == keyword_kind::current_date
                 ? "CURRENT_DATE"
                 : "CURRENT_TIMESTAMP";
}

inline void to_sql(write_context& ctx, const ordinal_node& node) {
  ctx.sql += std::to_string(node.value);
}

template <typename Builder>
void to_sql(write_context& ctx, const subquery_node<Builder>& node) {
  ctx.sql += '(';
  node.builder.write(ctx);
  ctx.sql += ')';
}

template <typename Builder>
void to_sql(write_context& ctx, const exists_node<Builder>& node) {
  ctx.sql += node.negated ? "NOT EXISTS (" : "EXISTS (";
  node.builder.write(ctx);
  ctx.sql += ')';
}

template <typename E, typename Builder>
void to_sql(write_context& ctx,
            const in_subquery_node<E, Builder>& node) {
  ctx.sql += '(';
  to_sql(ctx, node.operand);
  ctx.sql += node.negated ? " NOT IN (" : " IN (";
  node.builder.write(ctx);
  ctx.sql += "))";
}

template <typename Node>
void to_sql(write_context& ctx, const expression<Node>& expr) {
  to_sql(ctx, expr.node);
}

template <typename Expr>
void to_sql(write_context& ctx, const select_item<Expr>& item) {
  to_sql(ctx, item.expr);
  if (item.alias.has_value()) {
    ctx.sql += " AS ";
    ctx.sql += ctx.dialect_.quote_identifier(*item.alias);
  }
}

inline void to_sql(write_context& ctx, const star_item& item) {
  if (!item.qualifier.empty()) {
    write_qualified_identifier(ctx, item.qualifier);
    ctx.sql += '.';
  }
  ctx.sql += '*';
}

template <typename Expr>
void to_sql(write_context& ctx, const order_item<Expr>& item) {
  to_sql(ctx, item.expr);
  ctx.sql += item.descending ? " DESC" : " ASC";
  if (item.nulls_first.has_value()) {
    ctx.sql += *item.nulls_first ? " NULLS FIRST" : " NULLS LAST";
  }
}

template <typename Table>
void to_sql(write_context& ctx, const table_ref<Table>& ref) {
  if constexpr (std::is_same_v<Table, named_table>) {
    write_qualified_identifier(ctx, ref.name);
  } else if constexpr (requires { ref.table.builder; }) {
    if (ref.lateral) {
      ctx.sql += "LATERAL ";
    }
    ctx.sql += '(';
    ref.table.builder.write(ctx);
    ctx.sql += ')';
  } else {
    write_qualified_identifier(ctx, ref.name);
  }
  if (!ref.alias.empty()) {
    ctx.sql += " AS ";
    ctx.sql += ctx.dialect_.quote_identifier(ref.alias);
  }
}

}  // namespace sqlcpp
