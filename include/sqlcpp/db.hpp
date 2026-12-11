#pragma once

// 文件：db.hpp
//
// 内容：
//   - db_t 门面
//   - select()、insert_into()、update()、delete_from()
//   - to_sql()
//
// 作用：
//   提供统一的查询和 DML 入口，最终只返回 query{sql, params}。
//
// 示例：
//   auto q = db.select(t.id).from(t).where(t.id == 1);
//   auto result = db.to_sql(q);


// Public facade. SQL generation only; no database connection.

#include <utility>

#include "builders/delete.hpp"
#include "builders/insert.hpp"
#include "builders/select.hpp"
#include "builders/set.hpp"
#include "builders/update.hpp"
#include "dialect/postgresql.hpp"
#include "serialize/writer.hpp"

namespace sqlcpp {

class db_t {
 public:
  explicit db_t(const dialect& d) : dialect_(&d) {}

  auto select() const {
    select_data data;
    data.projections.push_back([](write_context& ctx) {
      ctx.sql += '*';
    });
    return select_builder<type_list<>, type_list<star_item>>(std::move(data));
  }

  template <typename... Args>
    requires(sizeof...(Args) > 0)
  auto select(Args... args) const {
    using projections =
        type_list<decltype(to_select_item(std::declval<Args>()))...>;
    select_data data;
    data.projections.reserve(sizeof...(Args));
    (data.projections.push_back(
         [item = to_select_item(std::forward<Args>(args))](
             write_context& ctx) mutable { sqlcpp::to_sql(ctx, item); }),
     ...);
    return select_builder<type_list<>, projections>(std::move(data));
  }

  template <table_spec T>
  auto insert_into(table_ref<T> table) const {
    return insert_builder<T>(std::move(table));
  }

  template <table_spec T>
  auto insert_into(const T& table) const {
    return insert_into(sqlcpp::table(table));
  }

  template <table_spec T>
  auto update(table_ref<T> table) const {
    return update_builder<T>(std::move(table));
  }

  template <table_spec T>
  auto update(const T& table) const {
    return update(sqlcpp::table(table));
  }

  template <table_spec T>
  auto delete_from(table_ref<T> table) const {
    return delete_builder<T>(std::move(table));
  }

  template <table_spec T>
  auto delete_from(const T& table) const {
    return delete_from(sqlcpp::table(table));
  }

  template <typename Builder>
  query to_sql(const Builder& builder) const {
    write_context ctx(*dialect_);
    builder.write(ctx);
    return {std::move(ctx.sql), std::move(ctx.params)};
  }

 private:
  const dialect* dialect_;
};

inline const db_t db{postgresql};

}  // namespace sqlcpp
