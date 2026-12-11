#pragma once

// 文件：node/unary.hpp
//
// 内容：
//   - unary_node<E>，支持逻辑 NOT 和数值取负
//
// 作用：
//   表示一元表达式，并传播操作数类型、表集合和聚合标记。
//
// 示例：
//   auto a = -data_sources::created_at;
//   auto b = !(data_sources::is_active == true);


#include <type_traits>
#include <utility>

#include "../expression/traits.hpp"

namespace sqlcpp {

template <typename E>
struct unary_node {
  using value_type = std::conditional_t<
      std::is_same_v<typename E::value_type, bool> ||
          is_unknown_v<typename E::value_type>,
      bool, unknown_type>;
  using tables = typename E::tables;
  static constexpr bool nullable = E::nullable;
  static constexpr bool is_aggregate = E::is_aggregate;

  unary_op op;
  E operand;

  unary_node(unary_op o, E e) : op(o), operand(std::move(e)) {}
};

}  // namespace sqlcpp
