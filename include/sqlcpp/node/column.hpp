#pragma once

// 文件：node/column.hpp
//
// 内容：
//   - column_node：直接列引用
//   - column_ref_node：通过 table_ref 引用的列
//   - unknown_column_node：按字符串取列
//
// 作用：
//   表示表达式树中的列节点，并携带值类型、表集合和可空性。
//
// 示例：
//   auto e = to_expr(data_sources::id);
//   auto t = table(data_sources{}).as("t");
//   auto ref = t[data_sources::id];


#include <string>
#include <string_view>
#include <utility>

#include "../expression/traits.hpp"
#include "../schema_core.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

template <typename Column, typename QualifierTable = typename Column::table_type>
struct column_node {
  using value_type = unwrap_optional_t<typename Column::value_type>;
  using tables = type_list<QualifierTable>;
  static constexpr bool nullable = is_optional_v<typename Column::value_type>;
  static constexpr bool is_aggregate = false;

  std::string qualifier;
  std::string name;

  column_node() = default;
  explicit column_node(const Column&)
      : qualifier(std::string(std::string_view(Column::table))),
        name(std::string(std::string_view(column_name_v<Column>))) {}
  column_node(std::string q, std::string n)
      : qualifier(std::move(q)), name(std::move(n)) {}
};

template <typename TableRef, typename Column>
struct column_ref_node {
  using value_type = unwrap_optional_t<typename Column::value_type>;
  using tables = type_list<typename TableRef::identity>;
  static constexpr bool nullable = is_optional_v<typename Column::value_type>;
  static constexpr bool is_aggregate = false;

  TableRef table;
  std::string qualifier;
  std::string name;

  column_ref_node(TableRef t, std::string q, std::string n)
      : table(std::move(t)), qualifier(std::move(q)), name(std::move(n)) {}
};

template <typename TableRef>
struct unknown_column_node {
  using value_type = unknown_type;
  using tables = type_list<typename TableRef::identity>;
  static constexpr bool nullable = true;
  static constexpr bool is_aggregate = false;

  TableRef table;
  std::string qualifier;
  std::string name;

  unknown_column_node(TableRef t, std::string q, std::string n)
      : table(std::move(t)), qualifier(std::move(q)), name(std::move(n)) {}
};

}  // namespace sqlcpp
