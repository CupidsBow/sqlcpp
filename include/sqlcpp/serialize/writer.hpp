#pragma once

// AST -> SQL text + parameters.

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../ast/expression.hpp"
#include "../ast/statement.hpp"
#include "../ast/table_ref.hpp"
#include "../dialect/dialect.hpp"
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

inline void to_sql(write_context& ctx, const expression& e);
inline void to_sql(write_context& ctx, const statement_base& statement);

inline void write_expression_list(write_context& ctx,
                                  const std::vector<expression>& values) {
  bool first = true;
  for (const auto& value : values) {
    if (!first) {
      ctx.sql += ", ";
    }
    to_sql(ctx, value);
    first = false;
  }
}

inline void write_function(write_context& ctx,
                           const function_expression_node& function) {
  ctx.sql += function.name;
  ctx.sql += '(';
  if (function.distinct) {
    ctx.sql += "DISTINCT ";
  }
  if (function.star) {
    ctx.sql += '*';
  } else {
    write_expression_list(ctx, function.args);
  }
  ctx.sql += ')';
  if (function.filter_condition.has_value()) {
    ctx.sql += " FILTER (WHERE ";
    to_sql(ctx, *function.filter_condition);
    ctx.sql += ')';
  }
}

inline void to_sql(write_context& ctx, const expression& e) {
  const expression_node& node = e.node();
  switch (node.kind()) {
    case expression_kind::column: {
      const auto& column = static_cast<const column_expression_node&>(node);
      if (!column.qualifier.empty()) {
        write_qualified_identifier(ctx, column.qualifier);
        ctx.sql += '.';
      }
      ctx.sql += ctx.dialect_.quote_identifier(column.name);
      break;
    }
    case expression_kind::value: {
      const auto& value = static_cast<const value_expression_node&>(node);
      ctx.add_parameter(value.value);
      break;
    }
    case expression_kind::unary: {
      const auto& unary = static_cast<const unary_expression_node&>(node);
      ctx.sql += '(';
      ctx.sql += unary.op == unary_op::logical_not ? "NOT " : "-";
      to_sql(ctx, unary.operand);
      ctx.sql += ')';
      break;
    }
    case expression_kind::binary: {
      const auto& binary = static_cast<const binary_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, binary.lhs);
      ctx.sql += binary_symbol(binary.op);
      to_sql(ctx, binary.rhs);
      ctx.sql += ')';
      break;
    }
    case expression_kind::is_null: {
      const auto& is_null = static_cast<const is_null_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, is_null.operand);
      ctx.sql += is_null.negated ? " IS NOT NULL)" : " IS NULL)";
      break;
    }
    case expression_kind::boolean_test: {
      const auto& test =
          static_cast<const boolean_test_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, test.operand);
      switch (test.test) {
        case boolean_test_kind::is_true: ctx.sql += " IS TRUE)"; break;
        case boolean_test_kind::is_false: ctx.sql += " IS FALSE)"; break;
        case boolean_test_kind::is_unknown: ctx.sql += " IS UNKNOWN)"; break;
      }
      break;
    }
    case expression_kind::like: {
      const auto& like = static_cast<const like_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, like.operand);
      if (like.negated) {
        ctx.sql += like.like_type == like_kind::ilike ? " NOT ILIKE "
                                                       : " NOT LIKE ";
      } else {
        ctx.sql += like.like_type == like_kind::ilike ? " ILIKE " : " LIKE ";
      }
      to_sql(ctx, like.pattern);
      if (like.escape.has_value()) {
        ctx.sql += " ESCAPE ";
        to_sql(ctx, *like.escape);
      }
      ctx.sql += ')';
      break;
    }
    case expression_kind::between: {
      const auto& between = static_cast<const between_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, between.operand);
      ctx.sql += between.negated ? " NOT BETWEEN " : " BETWEEN ";
      to_sql(ctx, between.low);
      ctx.sql += " AND ";
      to_sql(ctx, between.high);
      ctx.sql += ')';
      break;
    }
    case expression_kind::function: {
      write_function(
          ctx, static_cast<const function_expression_node&>(node));
      break;
    }
    case expression_kind::cast: {
      const auto& cast = static_cast<const cast_expression_node&>(node);
      if (cast.use_operator) {
        to_sql(ctx, cast.operand);
        ctx.sql += "::";
        ctx.sql += cast.type_name;
      } else {
        ctx.sql += "CAST(";
        to_sql(ctx, cast.operand);
        ctx.sql += " AS ";
        ctx.sql += cast.type_name;
        ctx.sql += ')';
      }
      break;
    }
    case expression_kind::keyword: {
      const auto& keyword = static_cast<const keyword_expression_node&>(node);
      ctx.sql += keyword.keyword == keyword_kind::current_date
                     ? "CURRENT_DATE"
                     : "CURRENT_TIMESTAMP";
      break;
    }
    case expression_kind::scalar_subquery: {
      const auto& sub = static_cast<const scalar_subquery_expression_node&>(
          node);
      ctx.sql += '(';
      to_sql(ctx, *sub.subquery);
      ctx.sql += ')';
      break;
    }
    case expression_kind::exists: {
      const auto& exists = static_cast<const exists_expression_node&>(node);
      ctx.sql += exists.negated ? "NOT EXISTS (" : "EXISTS (";
      to_sql(ctx, *exists.subquery);
      ctx.sql += ')';
      break;
    }
    case expression_kind::in_subquery: {
      const auto& in = static_cast<const in_subquery_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, in.operand);
      ctx.sql += in.negated ? " NOT IN (" : " IN (";
      to_sql(ctx, *in.subquery);
      ctx.sql += "))";
      break;
    }
    case expression_kind::ordinal: {
      const auto& ordinal = static_cast<const ordinal_expression_node&>(node);
      ctx.sql += std::to_string(ordinal.value);
      break;
    }
    case expression_kind::in_list: {
      const auto& in = static_cast<const in_list_expression_node&>(node);
      ctx.sql += '(';
      to_sql(ctx, in.operand);
      ctx.sql += in.negated ? " NOT IN (" : " IN (";
      write_expression_list(ctx, in.values);
      ctx.sql += "))";
      break;
    }
  }
}

inline void write_select_item(write_context& ctx, const select_item& item) {
  if (item.star) {
    if (!item.star_qualifier.empty()) {
      write_qualified_identifier(ctx, item.star_qualifier);
      ctx.sql += '.';
    }
    ctx.sql += '*';
  } else {
    to_sql(ctx, *item.expr);
  }
  if (item.alias.has_value()) {
    ctx.sql += " AS ";
    ctx.sql += ctx.dialect_.quote_identifier(*item.alias);
  }
}

inline void write_table_ref(write_context& ctx, const table_ref& table) {
  if (table.derived) {
    if (table.lateral) {
      ctx.sql += "LATERAL ";
    }
    ctx.sql += '(';
    to_sql(ctx, *table.derived);
    ctx.sql += ')';
  } else {
    write_qualified_identifier(ctx, table.name);
  }
  if (!table.alias.empty()) {
    ctx.sql += " AS ";
    ctx.sql += ctx.dialect_.quote_identifier(table.alias);
  }
}

inline std::string_view join_keyword(join_kind kind) {
  switch (kind) {
    case join_kind::inner: return " JOIN ";
    case join_kind::left: return " LEFT JOIN ";
    case join_kind::right: return " RIGHT JOIN ";
    case join_kind::full: return " FULL JOIN ";
    case join_kind::cross: return " CROSS JOIN ";
  }
  return " JOIN ";
}

inline void write_join_item(write_context& ctx, const join_item& join) {
  if (join.condition.type == join_condition::kind::natural) {
    ctx.sql += " NATURAL";
    ctx.sql += join_keyword(join.kind == join_kind::inner ? join_kind::inner
                                                          : join.kind);
  } else {
    ctx.sql += join_keyword(join.kind);
  }
  write_table_ref(ctx, join.table);
  switch (join.condition.type) {
    case join_condition::kind::none:
    case join_condition::kind::natural:
      break;
    case join_condition::kind::on:
      ctx.sql += " ON ";
      to_sql(ctx, join.condition.on);
      break;
    case join_condition::kind::using_: {
      ctx.sql += " USING (";
      bool first = true;
      for (const auto& name : join.condition.using_columns) {
        if (!first) {
          ctx.sql += ", ";
        }
        ctx.sql += ctx.dialect_.quote_identifier(name);
        first = false;
      }
      ctx.sql += ')';
      break;
    }
  }
}

inline void write_from_item(write_context& ctx, const from_item& item) {
  write_table_ref(ctx, item.table);
  for (const auto& join : item.joins) {
    write_join_item(ctx, join);
  }
}

inline void write_order_by(write_context& ctx,
                           const std::vector<order_item>& items) {
  if (items.empty()) {
    return;
  }
  ctx.sql += " ORDER BY ";
  bool first = true;
  for (const auto& item : items) {
    if (!first) {
      ctx.sql += ", ";
    }
    to_sql(ctx, item.expr);
    ctx.sql += item.descending ? " DESC" : " ASC";
    if (item.nulls_first.has_value()) {
      ctx.sql += *item.nulls_first ? " NULLS FIRST" : " NULLS LAST";
    }
    first = false;
  }
}

inline void write_limit_offset(write_context& ctx,
                               const std::optional<expression>& limit,
                               const std::optional<expression>& offset) {
  ctx.dialect_.write_limit_offset(ctx, limit ? &*limit : nullptr,
                                  offset ? &*offset : nullptr);
}

inline void write_group_by(write_context& ctx, const group_by_spec& group) {
  if (group.type == group_by_spec::kind::none) {
    return;
  }
  ctx.sql += " GROUP BY ";
  switch (group.type) {
    case group_by_spec::kind::none:
      break;
    case group_by_spec::kind::columns:
      write_expression_list(ctx, group.columns);
      break;
    case group_by_spec::kind::rollup:
      ctx.sql += "ROLLUP (";
      write_expression_list(ctx, group.columns);
      ctx.sql += ')';
      break;
    case group_by_spec::kind::cube:
      ctx.sql += "CUBE (";
      write_expression_list(ctx, group.columns);
      ctx.sql += ')';
      break;
  }
}

inline void write_select_statement(write_context& ctx,
                                   const select_statement& statement) {
  ctx.sql += "SELECT ";
  if (statement.distinct) {
    ctx.sql += "DISTINCT ";
  }
  bool first = true;
  for (const auto& projection : statement.projections) {
    if (!first) {
      ctx.sql += ", ";
    }
    write_select_item(ctx, projection);
    first = false;
  }
  if (!statement.from.empty()) {
    ctx.sql += " FROM ";
    bool first_from = true;
    for (const auto& item : statement.from) {
      if (!first_from) {
        ctx.sql += ", ";
      }
      write_from_item(ctx, item);
      first_from = false;
    }
  }
  if (statement.where.has_value()) {
    ctx.sql += " WHERE ";
    to_sql(ctx, *statement.where);
  }
  write_group_by(ctx, statement.group_by);
  if (statement.having.has_value()) {
    ctx.sql += " HAVING ";
    to_sql(ctx, *statement.having);
  }
  write_order_by(ctx, statement.order_by);
  write_limit_offset(ctx, statement.limit, statement.offset);
}

inline std::string_view set_operator_keyword(set_operator op) {
  switch (op) {
    case set_operator::union_: return "UNION";
    case set_operator::intersect: return "INTERSECT";
    case set_operator::except: return "EXCEPT";
  }
  return "UNION";
}

inline void write_set_operation_statement(
    write_context& ctx, const set_operation_statement& statement) {
  ctx.sql += '(';
  to_sql(ctx, *statement.left);
  ctx.sql += ") ";
  ctx.sql += set_operator_keyword(statement.op);
  if (statement.all) {
    ctx.sql += " ALL";
  }
  ctx.sql += " (";
  to_sql(ctx, *statement.right);
  ctx.sql += ')';
  write_order_by(ctx, statement.order_by);
  write_limit_offset(ctx, statement.limit, statement.offset);
}

inline void to_sql(write_context& ctx, const statement_base& statement) {
  switch (statement.kind()) {
    case statement_kind::select:
      write_select_statement(
          ctx, static_cast<const select_statement&>(statement));
      break;
    case statement_kind::set_operation:
      write_set_operation_statement(
          ctx, static_cast<const set_operation_statement&>(statement));
      break;
  }
}

}  // namespace sqlcpp
