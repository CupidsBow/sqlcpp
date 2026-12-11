// 文件：test_expression.cpp
//
// 内容：
//   - 算术、CAST、COALESCE、NULLIF
//   - 函数、子查询、布尔判断、LIKE 系列
//   - 字符串连接、CURRENT_DATE/CURRENT_TIMESTAMP
//
// 作用：
//   compile_succeed 测试：验证 typed expression 的构建和序列化。
//
// 示例：
//   auto e = data_sources::created_at + 1;
//   auto q = db.select(e.as("plus")).from(data_sources{});


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: 算术运算 ----
auto test_arithmetic_1() -> void {
  check_query(
      "arithmetic",
      db.to_sql(db.select(
          (data_sources::created_at + 1).as("plus"))
                    .from(data_sources{})
                    .where(data_sources::created_at * 2 > 100)),
      R"q(SELECT ("data_sources"."created_at" + $1) AS "plus" FROM "data_sources" WHERE (("data_sources"."created_at" * $2) > $3))q",
      R"q(1, 2, 100)q");
}

auto test_arithmetic_2() -> void {
  check_query(
      "arithmetic-subtract",
      db.to_sql(db.select(
          (data_sources::created_at - 1).as("minus"))
                    .from(data_sources{})),
      R"q(SELECT ("data_sources"."created_at" - $1) AS "minus" FROM "data_sources")q",
      R"q(1)q");
}

auto test_arithmetic_3() -> void {
  check_query(
      "arithmetic-div-mod-unary",
      db.to_sql(db.select(
          ((-data_sources::created_at / 2) % 3).as("x"))
                    .from(data_sources{})),
      R"q(SELECT (((-"data_sources"."created_at") / $1) % $2) AS "x" FROM "data_sources")q",
      R"q(2, 3)q");
}

// ---- 特征: CAST / :: ----
auto test_cast_1() -> void {
  check_query(
      "cast-coalesce-nullif",
      db.to_sql(db.select(
          cast<"BIGINT">(data_sources::created_at).as("t"),
          coalesce(data_sources::auth_type, "unknown").as("auth"),
          nullif(data_sources::name, "x").as("n"))
                    .from(data_sources{})),
      R"q(SELECT CAST("data_sources"."created_at" AS BIGINT) AS "t", COALESCE("data_sources"."auth_type", $1) AS "auth", NULLIF("data_sources"."name", $2) AS "n" FROM "data_sources")q",
      R"q('unknown', 'x')q");
}

auto test_cast_2() -> void {
  check_query(
      "cast-positional",
      db.to_sql(db.select(
          cast(data_sources::created_at, "TEXT").as("t"))
                    .from(data_sources{})),
      R"q(SELECT CAST("data_sources"."created_at" AS TEXT) AS "t" FROM "data_sources")q",
      "");
}

auto test_cast_operator_1() -> void {
  check_query(
      "cast-operator",
      db.to_sql(db.select(
          cast_operator(data_sources::created_at, "TEXT").as("t"))
                    .from(data_sources{})),
      R"q(SELECT "data_sources"."created_at"::TEXT AS "t" FROM "data_sources")q",
      "");
}

// ---- 特征: COALESCE / NULLIF ----
auto test_coalesce_1() -> void {
  check_query(
      "coalesce-multiple",
      db.to_sql(db.select(
          coalesce(data_sources::auth_type, "a", "b").as("c"))
                    .from(data_sources{})),
      R"q(SELECT COALESCE("data_sources"."auth_type", $1, $2) AS "c" FROM "data_sources")q",
      R"q('a', 'b')q");
}

// ---- 特征: 函数调用 ----
auto test_function_1() -> void {
  check_query(
      "generic-function",
      db.to_sql(db.select(
          fn("lower", data_sources::name).as("l"),
          fn("substr", data_sources::name, 1, 2).as("s"))
                    .from(data_sources{})),
      R"q(SELECT lower("data_sources"."name") AS "l", substr("data_sources"."name", $1, $2) AS "s" FROM "data_sources")q",
      R"q(1, 2)q");
}

// ---- 特征: 子查询 ----
auto test_subquery_1() -> void {
  auto max_created = db.select(max(data_sources::created_at))
                         .from(data_sources{});
  check_query(
      "subqueries",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(data_sources::created_at ==
                               subquery(max_created) &&
                           exists(db.select(files::id).from(files{})) &&
                           in_subquery(data_sources::id,
                                       db.select(files::id).from(files{})))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE ((("data_sources"."created_at" = (SELECT MAX("data_sources"."created_at") FROM "data_sources")) AND EXISTS (SELECT "files"."id" FROM "files")) AND ("data_sources"."id" IN (SELECT "files"."id" FROM "files"))))q",
      "");
}

auto test_subquery_2() -> void {
  check_query(
      "subquery-negations",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(not_exists(db.select(files::id).from(files{})) &&
                           not_in_subquery(data_sources::id,
                                           db.select(files::id).from(files{})))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE (NOT EXISTS (SELECT "files"."id" FROM "files") AND ("data_sources"."id" NOT IN (SELECT "files"."id" FROM "files"))))q",
      "");
}

// ---- 特征: IS TRUE / IS FALSE / IS UNKNOWN ----
auto test_boolean_1() -> void {
  check_query(
      "boolean-tests",
      db.to_sql(db.select(
          is_true(data_sources::is_active).as("t"),
          is_false(data_sources::is_active).as("f"),
          is_unknown(data_sources::is_active).as("u"))
                    .from(data_sources{})),
      R"q(SELECT ("data_sources"."is_active" IS TRUE) AS "t", ("data_sources"."is_active" IS FALSE) AS "f", ("data_sources"."is_active" IS UNKNOWN) AS "u" FROM "data_sources")q",
      "");
}

// ---- 特征: LIKE / ILIKE / NOT LIKE / NOT ILIKE / ESCAPE ----
auto test_like_1() -> void {
  check_query(
      "like-variants",
      db.to_sql(db.select(
          like(data_sources::name, "a%").as("l"),
          not_like(data_sources::name, "b%").as("nl"),
          ilike(data_sources::name, "c%").as("il"),
          not_ilike(data_sources::name, "d%").as("nil"),
          like(data_sources::name, "e!_%", "!").as("esc"))
                    .from(data_sources{})),
      R"q(SELECT ("data_sources"."name" LIKE $1) AS "l", ("data_sources"."name" NOT LIKE $2) AS "nl", ("data_sources"."name" ILIKE $3) AS "il", ("data_sources"."name" NOT ILIKE $4) AS "nil", ("data_sources"."name" LIKE $5 ESCAPE $6) AS "esc" FROM "data_sources")q",
      R"q('a%', 'b%', 'c%', 'd%', 'e!_%', '!')q");
}

// ---- 特征: 字符串连接 || ----
auto test_concat_1() -> void {
  check_query(
      "concat",
      db.to_sql(db.select(
          concat(data_sources::name, "-").as("c"),
          concat(data_sources::name, "-", data_sources::name).as("c3"))
                    .from(data_sources{})),
      R"q(SELECT ("data_sources"."name" || $1) AS "c", (("data_sources"."name" || $2) || "data_sources"."name") AS "c3" FROM "data_sources")q",
      R"q('-', '-')q");
}

// ---- 特征: CURRENT_DATE / CURRENT_TIMESTAMP ----
auto test_current_temporal_1() -> void {
  check_query(
      "current-temporal",
      db.to_sql(db.select(
          current_date().as("d"),
          current_timestamp().as("ts"))
                    .from(data_sources{})),
      R"q(SELECT CURRENT_DATE AS "d", CURRENT_TIMESTAMP AS "ts" FROM "data_sources")q",
      "");
}

int main() {
  test_arithmetic_1();
  test_arithmetic_2();
  test_arithmetic_3();
  test_cast_1();
  test_cast_2();
  test_cast_operator_1();
  test_coalesce_1();
  test_function_1();
  test_subquery_1();
  test_subquery_2();
  test_boolean_1();
  test_like_1();
  test_concat_1();
  test_current_temporal_1();
  return sqlcpp_test::finish("test_expression");
}
