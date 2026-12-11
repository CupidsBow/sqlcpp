#pragma once

// 文件：node/binary.hpp
//
// 内容：
//   - binary_node<Op, L, R>
//
// 作用：
//   表示比较、逻辑、算术和字符串连接等二元表达式，并计算结果类型。
//
// 示例：
//   auto e = data_sources::id == 1;
//   auto sum = data_sources::created_at + 10;


#include <utility>

#include "../expression/traits.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

template <binary_op Op, typename L, typename R>
struct binary_node {
  using value_type = binary_result_t<Op, typename L::value_type,
                                     typename R::value_type>;
  using tables = type_union_t<typename L::tables, typename R::tables>;
  static constexpr bool nullable = L::nullable || R::nullable;
  static constexpr bool is_aggregate = L::is_aggregate || R::is_aggregate;

  L lhs;
  R rhs;

  binary_node(L l, R r) : lhs(std::move(l)), rhs(std::move(r)) {}
};

}  // namespace sqlcpp
