#pragma once

// 文件：node/cast.hpp
//
// 内容：
//   - cast_node<E, OperatorForm>
//
// 作用：
//   表示 CAST(expr AS type) 或 PostgreSQL 的 expr::type。
//
// 示例：
//   auto a = cast<"BIGINT">(t.id);
//   auto b = cast_operator(t.id, "TEXT");


#include <string>
#include <utility>

#include "../expression/traits.hpp"

namespace sqlcpp {

template <typename E, bool OperatorForm = false>
struct cast_node {
  using value_type = unknown_type;
  using tables = typename E::tables;
  static constexpr bool nullable = E::nullable;
  static constexpr bool is_aggregate = E::is_aggregate;

  E operand;
  std::string type_name;

  cast_node(E e, std::string t) : operand(std::move(e)),
                                  type_name(std::move(t)) {}
};

}  // namespace sqlcpp
