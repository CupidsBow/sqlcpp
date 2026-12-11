// 文件：test_update.cpp
//
// 内容：
//   - UPDATE SET 单列/多列
//   - SET col = DEFAULT
//   - UPDATE ... WHERE
//
// 作用：
//   compile_succeed 测试：验证最小 UPDATE 子集。
//
// 示例：
//   db.update(t).set(assign(t.name, "a")).where(t.id == 1);


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: UPDATE SET ----
auto test_update_set_1() -> void {
  check_query(
      "update-set",
      db.to_sql(db.update(table(data_sources{}))
                    .set(assign(data_sources::name, "x"))),
      R"q(UPDATE "data_sources" SET "name" = $1)q", R"q('x')q");
}

auto test_update_set_2() -> void {
  check_query(
      "update-set-multiple",
      db.to_sql(db.update(table(data_sources{}))
                    .set(assign(data_sources::name, "x"),
                         assign(data_sources::is_active, false))),
      R"q(UPDATE "data_sources" SET "name" = $1, "is_active" = $2)q",
      R"q('x', FALSE)q");
}

// ---- 特征: UPDATE DEFAULT ----
auto test_update_default_1() -> void {
  check_query(
      "update-default",
      db.to_sql(db.update(table(data_sources{}))
                    .set(assign(data_sources::name, default_value))),
      R"q(UPDATE "data_sources" SET "name" = DEFAULT)q", "");
}

// ---- 特征: UPDATE WHERE ----
auto test_update_where_1() -> void {
  check_query(
      "update-where",
      db.to_sql(db.update(table(data_sources{}))
                    .set(assign(data_sources::name, "x"))
                    .where(data_sources::is_active == true)),
      R"q(UPDATE "data_sources" SET "name" = $1 WHERE ("data_sources"."is_active" = $2))q",
      R"q('x', TRUE)q");
}

int main() {
  test_update_set_1();
  test_update_set_2();
  test_update_default_1();
  test_update_where_1();
  return sqlcpp_test::finish("test_update");
}
