#pragma once

// 文件：builders/delete.hpp
//
// 内容：
//   - delete_builder
//   - 可选 WHERE
//
// 作用：
//   构建最小 DELETE 语句，并校验 WHERE 的布尔类型和目标表归属。
//
// 示例：
//   db.delete_from(t).where(t.id == 1);
//   db.delete_from(t);


// Minimal DELETE builder.

#include <optional>
#include <utility>

#include "../serialize/writer.hpp"
#include "../table_ref.hpp"
#include "dml_common.hpp"

namespace sqlcpp {

template <typename Table, bool HasWhere = false>
class delete_builder {
 public:
  explicit delete_builder(table_ref<Table> table) : table_(std::move(table)) {}

  delete_builder(table_ref<Table> table, std::optional<dml_write_fn> where)
      : table_(std::move(table)), where_(std::move(where)) {}

  template <typename E>
    requires(!HasWhere)
  auto where(E&& expr) const {
    auto e = to_expr(std::forward<E>(expr));
    static_assert(is_boolean_v<typename decltype(e)::value_type>);
    static_assert(is_type_subset_v<
                  typename decltype(e)::tables,
                  type_list<table_type_of_t<Table>>>);
    return delete_builder<Table, true>(
        table_, [e = std::move(e)](write_context& ctx) { to_sql(ctx, e); });
  }

  void write(write_context& ctx) const {
    ctx.sql += "DELETE FROM ";
    to_sql(ctx, table_);
    if (where_.has_value()) {
      ctx.sql += " WHERE ";
      (*where_)(ctx);
    }
  }

 private:
  table_ref<Table> table_;
  std::optional<dml_write_fn> where_;
};

}  // namespace sqlcpp
