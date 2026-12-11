#pragma once

// 文件：node/literal.hpp
//
// 内容：
//   - literal_traits、literal_value_t
//   - literal_node<T, Nullable>
//
// 作用：
//   把 C++ 字面量转换为参数化表达式，并保留推导出的值类型。
//
// 示例：
//   auto e = to_expr(42);
//   auto s = to_expr("abc");
//   auto n = to_expr(std::optional<std::int64_t>{});


#include <cstddef>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>

#include "../type_list.hpp"
#include "../value.hpp"

namespace sqlcpp {

template <typename T>
struct literal_traits {
  using raw = std::remove_cvref_t<T>;
  using type = std::conditional_t<
      std::is_same_v<raw, const char*> || std::is_same_v<raw, char*> ||
          std::is_same_v<raw, std::string_view>,
      std::string, raw>;
  static constexpr bool nullable = std::is_same_v<raw, std::nullptr_t>;
};

template <std::size_t N>
struct literal_traits<char[N]> {
  using type = std::string;
  static constexpr bool nullable = false;
};

template <std::size_t N>
struct literal_traits<const char[N]> {
  using type = std::string;
  static constexpr bool nullable = false;
};

template <typename T>
struct literal_traits<std::optional<T>> {
  using type = T;
  static constexpr bool nullable = true;
};

template <>
struct literal_traits<std::nullopt_t> {
  using type = std::nullptr_t;
  static constexpr bool nullable = true;
};

template <typename T>
using literal_value_t = typename literal_traits<T>::type;

template <typename T, bool Nullable = false>
struct literal_node {
  using value_type = T;
  using tables = type_list<>;
  static constexpr bool nullable = Nullable;
  static constexpr bool is_aggregate = false;

  parameter value;

  literal_node() = default;
  explicit literal_node(parameter p) : value(std::move(p)) {}

  template <typename U>
    requires(!std::is_same_v<std::remove_cvref_t<U>, parameter>)
  literal_node(U&& u)
      : value(detail::make_parameter(std::forward<U>(u))) {}
};

}  // namespace sqlcpp
