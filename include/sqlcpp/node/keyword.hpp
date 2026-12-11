#pragma once

// 文件：node/keyword.hpp
//
// 内容：
//   - keyword_node：CURRENT_DATE / CURRENT_TIMESTAMP
//   - ordinal_node：ORDER BY 序号
//
// 作用：
//   表示 SQL 关键字和序号表达式。
//
// 示例：
//   auto now = current_timestamp();
//   order_by(asc(ordinal(1)));


#include <cstdint>

#include "../expression/traits.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

enum class keyword_kind { current_date, current_timestamp };

struct keyword_node {
  using value_type = unknown_type;
  using tables = type_list<>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = false;

  keyword_kind keyword;

  explicit keyword_node(keyword_kind k) : keyword(k) {}
};

struct ordinal_node {
  using value_type = std::int64_t;
  using tables = type_list<>;
  static constexpr bool nullable = false;
  static constexpr bool is_aggregate = false;

  std::int64_t value;
  explicit ordinal_node(std::int64_t v) : value(v) {}
};

}  // namespace sqlcpp
