// 文件：test_join.cpp
//
// 内容：
//   - 表别名、JOIN ON、JOIN USING、NATURAL JOIN、CROSS JOIN
//   - 派生表、LATERAL
//
// 作用：
//   compile_succeed 测试：验证表引用和 JOIN 的 SQL 生成。
//
// 示例：
//   auto q = db.select(data_sources::id).from(data_sources{}).join(files{});
//   check_query("...", db.to_sql(q), expected_sql, expected_params);


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "file_mappers.hpp"
#include "files.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: 表别名 ----
auto test_table_alias_1() -> void {
  auto ds = table(data_sources{}).as("ds");
  check_query(
      "table-alias",
      db.to_sql(db.select(ds[data_sources::id], ds[data_sources::name])
                    .from(ds)
                    .where(ds[data_sources::is_active] == true)),
      R"q(SELECT "ds"."id", "ds"."name" FROM "data_sources" AS "ds" WHERE ("ds"."is_active" = $1))q",
      R"q(TRUE)q");
}

// ---- 特征: JOIN ... ON ----
auto test_join_on_1() -> void {
  check_query(
      "inner-join-on",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(data_sources{})
                    .join(files{})
                    .on(data_sources::id == files::id)),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "data_sources" JOIN "files" ON ("data_sources"."id" = "files"."id"))q",
      "");
}

auto test_join_on_2() -> void {
  check_query(
      "right-join",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(files{})
                    .right_join(data_sources{})
                    .on(files::id == data_sources::id)),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "files" RIGHT JOIN "data_sources" ON ("files"."id" = "data_sources"."id"))q",
      "");
}

auto test_join_on_3() -> void {
  check_query(
      "full-join",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(data_sources{})
                    .full_join(files{})
                    .on(data_sources::id == files::id)),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "data_sources" FULL JOIN "files" ON ("data_sources"."id" = "files"."id"))q",
      "");
}

auto test_join_on_4() -> void {
  auto d2 = table(data_sources{}).as("d2");
  check_query(
      "three-tables",
      db.to_sql(db.select(d2[data_sources::name], files::name,
                          file_mappers::index_status)
                    .from(d2)
                    .join(file_mappers{})
                    .on(d2[data_sources::id] ==
                        file_mappers::data_source_id)
                    .join(files{})
                    .on(files::id == file_mappers::file_id)),
      R"q(SELECT "d2"."name", "files"."name", "file_mappers"."index_status" FROM "data_sources" AS "d2" JOIN "file_mappers" ON ("d2"."id" = "file_mappers"."data_source_id") JOIN "files" ON ("files"."id" = "file_mappers"."file_id"))q",
      "");
}

auto test_join_on_5() -> void {
  check_query(
      "join-parameter-order",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(data_sources{})
                    .join(files{})
                    .on(files::is_deleted == false &&
                        data_sources::id == files::id)
                    .where(data_sources::is_active == true)),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "data_sources" JOIN "files" ON (("files"."is_deleted" = $1) AND ("data_sources"."id" = "files"."id")) WHERE ("data_sources"."is_active" = $2))q",
      R"q(FALSE, TRUE)q");
}

// ---- 特征: JOIN ... USING ----
auto test_join_using_1() -> void {
  check_query(
      "left-join-using",
      db.to_sql(db.select(data_sources::name, file_mappers::physics_key)
                    .from(data_sources{})
                    .left_join(file_mappers{})
                    .using_("data_source_id")),
      R"q(SELECT "data_sources"."name", "file_mappers"."physics_key" FROM "data_sources" LEFT JOIN "file_mappers" USING ("data_source_id"))q",
      "");
}

// ---- 特征: NATURAL JOIN ----
auto test_natural_join_1() -> void {
  check_query(
      "natural-join",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(data_sources{})
                    .natural_join(files{})),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "data_sources" NATURAL JOIN "files")q",
      "");
}

// ---- 特征: CROSS JOIN ----
auto test_cross_join_1() -> void {
  check_query(
      "cross-join",
      db.to_sql(db.select(data_sources::name, files::name)
                    .from(data_sources{})
                    .cross_join(files{})),
      R"q(SELECT "data_sources"."name", "files"."name" FROM "data_sources" CROSS JOIN "files")q",
      "");
}

// ---- 特征: 派生表 ----
auto test_derived_table_1() -> void {
  auto derived = db.select(as(data_sources::name, "n"))
                     .from(data_sources{})
                     .as("d");
  check_query(
      "derived-table",
      db.to_sql(db.select(derived["n"]).from(derived)),
      R"q(SELECT "d"."n" FROM (SELECT "data_sources"."name" AS "n" FROM "data_sources") AS "d")q",
      "");
}

// ---- 特征: LATERAL ----
auto test_lateral_1() -> void {
  auto lateral_query = lateral(
      db.select(as(files::name, "fname")).from(files{}).as("l"));
  check_query(
      "lateral-derived",
      db.to_sql(db.select(data_sources::name, lateral_query["fname"])
                    .from(data_sources{})
                    .left_join(lateral_query)
                    .on(data_sources::is_active == true)),
      R"q(SELECT "data_sources"."name", "l"."fname" FROM "data_sources" LEFT JOIN LATERAL (SELECT "files"."name" AS "fname" FROM "files") AS "l" ON ("data_sources"."is_active" = $1))q",
      R"q(TRUE)q");
}

int main() {
  test_table_alias_1();
  test_join_on_1();
  test_join_on_2();
  test_join_on_3();
  test_join_on_4();
  test_join_on_5();
  test_join_using_1();
  test_natural_join_1();
  test_cross_join_1();
  test_derived_table_1();
  test_lateral_1();
  return sqlcpp_test::finish("test_join");
}
