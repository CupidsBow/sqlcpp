// 文件：test_integration.cpp
//
// 内容：
//   - table.*、相关子查询
//   - 集合派生表、多表 FROM
//
// 作用：
//   compile_succeed 集成测试：验证跨模块组合场景。
//
// 示例：
//   auto q = db.select(table_star(t)).from(t);


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: table.* ----
auto test_table_star_1() -> void {
  auto t = table(data_sources{}).as("t");
  check_query(
      "table-star",
      db.to_sql(db.select(table_star(t)).from(t)),
      R"q(SELECT "t".* FROM "data_sources" AS "t")q", "");
}

// ---- 特征: 相关子查询 ----
auto test_correlated_subquery_1() -> void {
  auto inner = db.select(files::name)
                   .from(files{})
                   .where(files::id == data_sources::id);
  check_query(
      "correlated-exists",
      db.to_sql(db.select(data_sources::name)
                    .from(data_sources{})
                    .where(exists(inner))),
      R"q(SELECT "data_sources"."name" FROM "data_sources" WHERE EXISTS (SELECT "files"."name" FROM "files" WHERE ("files"."id" = "data_sources"."id")))q",
      "");
}

// ---- 特征: 集合派生表 ----
auto test_derived_set_1() -> void {
  auto u = union_all(db.select(data_sources::id).from(data_sources{}),
                     db.select(files::id).from(files{}))
               .as("u");
  check_query(
      "union-derived",
      db.to_sql(db.select(u["id"]).from(u)),
      R"q(SELECT "u"."id" FROM ((SELECT "data_sources"."id" FROM "data_sources") UNION ALL (SELECT "files"."id" FROM "files")) AS "u")q",
      "");
}

// ---- 特征: 多表 FROM ----
auto test_multi_from_1() -> void {
  check_query(
      "multiple-from",
      db.to_sql(db.select(data_sources::id, files::id)
                    .from(data_sources{})
                    .from(files{})),
      R"q(SELECT "data_sources"."id", "files"."id" FROM "data_sources", "files")q",
      "");
}

int main() {
  test_table_star_1();
  test_correlated_subquery_1();
  test_derived_set_1();
  test_multi_from_1();
  return sqlcpp_test::finish("test_integration");
}
