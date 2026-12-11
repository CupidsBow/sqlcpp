#pragma once

// 文件：builders/dml_common.hpp
//
// 内容：
//   - default_value 标记
//   - DML 列归属、值类型、行数量校验
//   - assignment 和 assign()
//
// 作用：
//   为 INSERT / UPDATE / DELETE 提供共享类型和编译期约束。
//
// 示例：
//   auto a = assign(t.name, "x");
//   auto d = assign(t.name, default_value);


// Shared DML types and compile-time validation helpers.

#include <functional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include "../expression/expression.hpp"
#include "../expression/traits.hpp"
#include "../schema_core.hpp"
#include "../serialize/writer.hpp"
#include "../type_list.hpp"
#include "expression.hpp"

namespace sqlcpp {

struct default_value_t {};
inline constexpr default_value_t default_value{};

template <typename T>
inline constexpr bool is_default_value_v =
    std::is_same_v<std::remove_cvref_t<T>, default_value_t>;

using dml_write_fn = std::function<void(write_context&)>;

template <typename T>
struct dml_value_traits {
  using type = decltype(to_expr(std::declval<T>()));
};

template <>
struct dml_value_traits<default_value_t> {
  using type = default_value_t;
};

template <typename T>
using dml_value_t =
    typename dml_value_traits<std::remove_cvref_t<T>>::type;

template <typename T>
struct dml_value_type {
  using type = typename dml_value_t<T>::value_type;
};

template <>
struct dml_value_type<default_value_t> {
  using type = default_value_t;
};

template <typename T>
using dml_value_type_t = typename dml_value_type<std::remove_cvref_t<T>>::type;

template <typename Column, typename Value>
inline constexpr bool dml_value_compatible_v = [] {
  using value_type = dml_value_type_t<Value>;
  if constexpr (is_default_value_v<Value> ||
                std::is_same_v<value_type, std::nullptr_t>) {
    return true;
  } else {
    return types_compatible_v<unwrap_optional_t<typename Column::value_type>,
                              value_type>;
  }
}();

template <typename Column, typename Table>
inline constexpr bool column_belongs_to_table_v =
    is_column_v<Column> &&
    std::is_same_v<column_table_type_t<Column>, table_type_of_t<Table>>;

template <typename List>
struct column_list_to_type_list;

template <typename... Columns>
struct column_list_to_type_list<column_list<Columns...>> {
  using type = type_list<Columns...>;
};

template <typename Table>
using table_columns_t =
    typename column_list_to_type_list<column_types_of_t<Table>>::type;

template <typename... Columns>
inline std::vector<std::string> column_names(column_list<Columns...>) {
  return {std::string(std::string_view(column_name_v<Columns>))...};
}

template <typename V>
dml_value_t<V> make_dml_value(V&& value) {
  if constexpr (is_default_value_v<V>) {
    return default_value;
  } else {
    return to_expr(std::forward<V>(value));
  }
}

template <typename V>
dml_write_fn make_dml_writer(V&& value) {
  if constexpr (is_default_value_v<V>) {
    return [](write_context& ctx) { ctx.sql += "DEFAULT"; };
  } else {
    auto expr = to_expr(std::forward<V>(value));
    return [expr = std::move(expr)](write_context& ctx) {
      to_sql(ctx, expr);
    };
  }
}

template <typename Columns, typename Values>
struct row_compatible;

template <typename... Columns, typename... Values>
struct row_compatible<type_list<Columns...>, type_list<Values...>>
    : std::bool_constant<
          sizeof...(Columns) == sizeof...(Values) &&
          (dml_value_compatible_v<Columns, Values> && ...)> {};

template <typename Columns, typename Values>
inline constexpr bool row_compatible_v =
    row_compatible<Columns, Values>::value;

template <typename Item>
struct projection_value_type;

template <typename Expr>
struct projection_value_type<select_item<Expr>> {
  using type = typename Expr::value_type;
  static constexpr bool valid = true;
};

template <>
struct projection_value_type<star_item> {
  using type = unknown_type;
  static constexpr bool valid = false;
};

template <typename List>
struct projection_value_types;

template <typename... Items>
struct projection_value_types<type_list<Items...>> {
  using type = type_list<typename projection_value_type<Items>::type...>;
  static constexpr bool valid =
      (projection_value_type<Items>::valid && ...);
};

template <typename Select, typename Columns>
struct select_projection_compatible;

template <typename Select, typename... Columns>
struct select_projection_compatible<Select, type_list<Columns...>> {
  using values = typename projection_value_types<
      typename Select::projection_types>::type;
  static constexpr bool value =
      projection_value_types<typename Select::projection_types>::valid &&
      []<typename... Values>(type_list<Values...>) {
        if constexpr (sizeof...(Columns) != sizeof...(Values)) {
          return false;
        } else {
          return (types_compatible_v<
                      unwrap_optional_t<typename Columns::value_type>,
                      Values> &&
                  ...);
        }
      }(values{});
};

template <typename Select, typename Columns>
inline constexpr bool select_projection_compatible_v =
    select_projection_compatible<Select, Columns>::value;

template <typename Column, typename Value>
struct assignment {
  using column_type = Column;
  using value_type = Value;

  Column column;
  Value value;
};

template <typename Column, typename Value>
auto assign(Column column, Value&& value)
    -> assignment<Column, dml_value_t<Value>> {
  return {column, make_dml_value(std::forward<Value>(value))};
}

template <typename T>
struct is_assignment : std::false_type {};

template <typename Column, typename Value>
struct is_assignment<assignment<Column, Value>> : std::true_type {};

template <typename T>
inline constexpr bool is_assignment_v =
    is_assignment<std::remove_cvref_t<T>>::value;

template <typename... Assignments>
inline constexpr bool unique_assignment_columns_v =
    unique_types_v<typename Assignments::column_type...>;

template <typename Table, typename... Assignments>
inline constexpr bool assignments_valid_v =
    (is_assignment_v<Assignments> && ...) &&
    (column_belongs_to_table_v<typename Assignments::column_type, Table> &&
     ...) &&
    unique_assignment_columns_v<Assignments...> &&
    (dml_value_compatible_v<typename Assignments::column_type,
                            typename Assignments::value_type> &&
     ...);

}  // namespace sqlcpp
