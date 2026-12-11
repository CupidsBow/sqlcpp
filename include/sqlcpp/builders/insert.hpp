#pragma once

// 文件：builders/insert.hpp
//
// 内容：
//   - insert_builder
//   - INSERT VALUES、多行 VALUES、INSERT SELECT、DEFAULT VALUES
//
// 作用：
//   构建最小 INSERT 语句，并校验列、值、行数量和 source 互斥。
//
// 示例：
//   db.insert_into(t)
//       .columns(t.name, t.is_active)
//       .values("a", true);


// Minimal INSERT builder.

#include <cstddef>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

#include "../expression/expression.hpp"
#include "../serialize/writer.hpp"
#include "../table_ref.hpp"
#include "dml_common.hpp"

namespace sqlcpp {

enum class insert_source { values, select, default_values };

struct insert_data {
  std::vector<std::string> columns;
  std::vector<std::vector<dml_write_fn>> rows;
  dml_write_fn select;
  bool has_select = false;
};

template <typename Table, typename Columns = table_columns_t<Table>,
          typename Rows = type_list<>,
          insert_source Source = insert_source::values,
          bool ExplicitColumns = false>
class insert_builder {
 public:
  explicit insert_builder(table_ref<Table> table)
      : table_(std::move(table)) {
    data_.columns = column_names(column_types_of_t<Table>{});
  }

  insert_builder(table_ref<Table> table, insert_data data)
      : table_(std::move(table)), data_(std::move(data)) {}

  template <typename... Cols>
    requires(sizeof...(Cols) > 0 && (is_column_v<Cols> && ...) &&
             (column_belongs_to_table_v<Cols, Table> && ...) &&
             unique_types_v<Cols...> && Source == insert_source::values &&
             std::is_same_v<Rows, type_list<>>)
  auto columns(Cols... cols) const {
    (void)std::tuple<Cols...>{cols...};
    auto data = data_;
    data.columns = std::vector<std::string>{
        std::string(std::string_view(column_name_v<Cols>))...};
    return insert_builder<Table, type_list<Cols...>, Rows, Source, true>(
        table_, std::move(data));
  }

  template <typename... Values>
    requires(Source == insert_source::values &&
             sizeof...(Values) == type_list_size_v<Columns> &&
             row_compatible_v<Columns, type_list<Values...>>)
  auto values(Values&&... values) const {
    using row_types = type_list<dml_value_t<Values>...>;
    auto data = data_;
    data.rows.push_back({make_dml_writer(std::forward<Values>(values))...});
    return insert_builder<Table, Columns, append_type_t<Rows, row_types>,
                          Source, ExplicitColumns>(table_, std::move(data));
  }

  template <typename Select>
    requires(Source == insert_source::values &&
             std::is_same_v<Rows, type_list<>>)
  auto select(Select select) const {
    static_assert(select_projection_compatible_v<Select, Columns>);
    auto data = data_;
    data.has_select = true;
    data.select = [select = std::move(select)](write_context& ctx) {
      select.write(ctx);
    };
    return insert_builder<Table, Columns, type_list<>,
                          insert_source::select, ExplicitColumns>(
        table_, std::move(data));
  }

  auto default_values() const
    requires(Source == insert_source::values &&
             std::is_same_v<Rows, type_list<>> && !ExplicitColumns)
  {
    auto data = data_;
    return insert_builder<Table, Columns, type_list<>,
                          insert_source::default_values, false>(
        table_, std::move(data));
  }

  void write(write_context& ctx) const {
    ctx.sql += "INSERT INTO ";
    to_sql(ctx, table_);
    if constexpr (Source != insert_source::default_values) {
      ctx.sql += " (";
      bool first = true;
      for (const auto& column : data_.columns) {
        if (!first) ctx.sql += ", ";
        ctx.sql += ctx.dialect_.quote_identifier(column);
        first = false;
      }
      ctx.sql += ')';
    }
    if constexpr (Source == insert_source::default_values) {
      ctx.sql += " DEFAULT VALUES";
      return;
    }
    if constexpr (Source == insert_source::select) {
      ctx.sql += ' ';
      data_.select(ctx);
      return;
    }
    ctx.sql += " VALUES ";
    bool first_row = true;
    for (const auto& row : data_.rows) {
      if (!first_row) ctx.sql += ", ";
      ctx.sql += '(';
      bool first_value = true;
      for (const auto& value : row) {
        if (!first_value) ctx.sql += ", ";
        value(ctx);
        first_value = false;
      }
      ctx.sql += ')';
      first_row = false;
    }
  }

 private:
  table_ref<Table> table_;
  insert_data data_;
};

}  // namespace sqlcpp
