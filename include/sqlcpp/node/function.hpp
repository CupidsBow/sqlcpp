#pragma once

// 文件：node/function.hpp
//
// 内容：
//   - function_node<Aggregate, Args...>
//   - filter_node<Agg, Cond>
//
// 作用：
//   表示普通函数、聚合函数和聚合 FILTER。
//
// 示例：
//   auto f = fn("lower", t.name);
//   auto c = count();
//   auto filtered = filter(count(), t.is_active == true);


#include <string>
#include <tuple>
#include <utility>

#include "../expression/traits.hpp"
#include "../type_list.hpp"

namespace sqlcpp {

template <bool Aggregate, typename... Args>
struct function_node {
  using value_type = unknown_type;
  using tables =
      type_union_all_t<type_list<>, typename Args::tables...>;
  static constexpr bool nullable = true;
  static constexpr bool is_aggregate = Aggregate;

  std::string name;
  std::tuple<Args...> args;
  bool distinct = false;
  bool star = false;

  function_node(std::string n, std::tuple<Args...> a)
      : name(std::move(n)), args(std::move(a)) {}
};

template <typename Agg, typename Cond>
struct filter_node {
  using value_type = typename Agg::value_type;
  using tables = type_union_t<typename Agg::tables, typename Cond::tables>;
  static constexpr bool nullable = true;
  static constexpr bool is_aggregate = Agg::is_aggregate;

  Agg aggregate;
  Cond condition;

  filter_node(Agg a, Cond c)
      : aggregate(std::move(a)), condition(std::move(c)) {}
};

}  // namespace sqlcpp
