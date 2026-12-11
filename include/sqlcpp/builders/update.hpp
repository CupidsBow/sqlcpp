#pragma once

// 文件：builders/update.hpp
//
// 内容：
//   - update_builder
//   - SET 多列赋值、DEFAULT、WHERE
//
// 作用：
//   构建最小 UPDATE 语句，并校验列归属、重复赋值和值类型。
//
// 示例：
//   db.update(t)
//       .set(assign(t.name, "x"))
//       .where(t.id == 1);


// Minimal UPDATE builder.

#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "../expression/expression.hpp"
#include "../serialize/writer.hpp"
#include "../table_ref.hpp"
#include "dml_common.hpp"

namespace sqlcpp {

template <typename Table, typename Assignments = type_list<>,
          bool HasWhere = false>
class update_builder {
 public:
  explicit update_builder(table_ref<Table> table)
      : table_(std::move(table)) {}

  update_builder(table_ref<Table> table,
                 std::vector<std::pair<std::string, dml_write_fn>> assignments,
                 std::optional<dml_write_fn> where)
      : table_(std::move(table)),
        assignments_(std::move(assignments)),
        where_(std::move(where)) {}

  template <typename... Assignment>
    requires(sizeof...(Assignment) > 0 &&
             (is_assignment_v<Assignment> && ...) &&
             std::is_same_v<Assignments, type_list<>> &&
             assignments_valid_v<Table, Assignment...>)
  auto set(Assignment... assignments) const {
    auto data = assignments_;
    (data.emplace_back(
         std::string(std::string_view(
             column_name_v<typename Assignment::column_type>)),
         make_dml_writer(assignments.value)),
     ...);
    return update_builder<Table, type_list<Assignment...>, HasWhere>(
        table_, std::move(data), where_);
  }

  template <typename E>
    requires(!HasWhere)
  auto where(E&& expr) const {
    auto e = to_expr(std::forward<E>(expr));
    static_assert(is_boolean_v<typename decltype(e)::value_type>);
    static_assert(is_type_subset_v<
                  typename decltype(e)::tables,
                  type_list<table_type_of_t<Table>>>);
    return update_builder<Table, Assignments, true>(
        table_, assignments_,
        [e = std::move(e)](write_context& ctx) { to_sql(ctx, e); });
  }

  void write(write_context& ctx) const {
    ctx.sql += "UPDATE ";
    to_sql(ctx, table_);
    ctx.sql += " SET ";
    bool first = true;
    for (const auto& assignment : assignments_) {
      if (!first) ctx.sql += ", ";
      ctx.sql += ctx.dialect_.quote_identifier(assignment.first);
      ctx.sql += " = ";
      assignment.second(ctx);
      first = false;
    }
    if (where_.has_value()) {
      ctx.sql += " WHERE ";
      (*where_)(ctx);
    }
  }

 private:
  table_ref<Table> table_;
  std::vector<std::pair<std::string, dml_write_fn>> assignments_;
  std::optional<dml_write_fn> where_;
};

}  // namespace sqlcpp
