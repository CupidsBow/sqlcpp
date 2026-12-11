// 文件：test_insert.cpp
//
// 内容：
//   - INSERT 单行/多行 VALUES
//   - DEFAULT VALUES、DEFAULT 标记
//   - INSERT ... SELECT
//
// 作用：
//   compile_succeed 测试：验证最小 INSERT 子集的 SQL 和参数。
//
// 示例：
//   db.insert_into(t).columns(t.name).values("a");


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: INSERT VALUES ----
auto test_insert_values_1() -> void {
  check_query(
      "insert-values",
      db.to_sql(db.insert_into(table(data_sources{}))
                    .columns(data_sources::name, data_sources::is_active)
                    .values("a", true)),
      R"q(INSERT INTO "data_sources" ("name", "is_active") VALUES ($1, $2))q",
      R"q('a', TRUE)q");
}

auto test_insert_values_2() -> void {
  check_query(
      "insert-multi-values",
      db.to_sql(db.insert_into(table(data_sources{}))
                    .columns(data_sources::name, data_sources::is_active)
                    .values("a", true)
                    .values("b", false)),
      R"q(INSERT INTO "data_sources" ("name", "is_active") VALUES ($1, $2), ($3, $4))q",
      R"q('a', TRUE, 'b', FALSE)q");
}

// ---- 特征: INSERT DEFAULT VALUES ----
auto test_insert_default_values_1() -> void {
  check_query(
      "insert-default-values",
      db.to_sql(db.insert_into(table(data_sources{})).default_values()),
      R"q(INSERT INTO "data_sources" DEFAULT VALUES)q", "");
}

// ---- 特征: INSERT DEFAULT 标记 ----
auto test_insert_default_value_1() -> void {
  check_query(
      "insert-default-value",
      db.to_sql(db.insert_into(table(data_sources{}))
                    .columns(data_sources::name, data_sources::is_active)
                    .values(default_value, true)),
      R"q(INSERT INTO "data_sources" ("name", "is_active") VALUES (DEFAULT, $1))q",
      R"q(TRUE)q");
}

// ---- 特征: INSERT SELECT ----
auto test_insert_select_1() -> void {
  auto select = db.select(data_sources::name, data_sources::is_active)
                    .from(data_sources{});
  check_query(
      "insert-select",
      db.to_sql(db.insert_into(table(data_sources{}))
                    .columns(data_sources::name, data_sources::is_active)
                    .select(select)),
      R"q(INSERT INTO "data_sources" ("name", "is_active") SELECT "data_sources"."name", "data_sources"."is_active" FROM "data_sources")q",
      "");
}

int main() {
  test_insert_values_1();
  test_insert_values_2();
  test_insert_default_values_1();
  test_insert_default_value_1();
  test_insert_select_1();
  return sqlcpp_test::finish("test_insert");
}
