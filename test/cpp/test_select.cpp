// 文件：test_select.cpp
//
// 内容：
//   - SELECT 投影、*、别名、DISTINCT
//   - WHERE、比较/逻辑、IN、BETWEEN、NULL 判断
//   - ORDER BY、NULLS FIRST/LAST
//
// 作用：
//   compile_succeed 测试：验证 SELECT 基础语法和条件表达式的 SQL 输出。
//
// 示例：
//   auto q = db.select(data_sources::id).from(data_sources{});
//   check_query("...", db.to_sql(q), expected_sql, expected_params);


#include "sqlcpp/db.hpp"
#include "sqlcpp/type_list.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

#include <cstdint>
#include <string>
#include <type_traits>

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

struct things {
  static constexpr fixed_string table_name = "public.things";
  static constexpr auto id =
      column<"public.things", "id", std::int64_t, 0, no_default>{};
  static constexpr auto name =
      column<"public.things", "name", std::string, 32, no_default>{};
  static constexpr auto all_columns = std::tuple{id, name};
  using column_types = column_list_of_t<decltype(all_columns)>;
};

static_assert(std::is_same_v<
              column_table_type_t<decltype(things::id)>,
              table_type_of_t<things>>);
static_assert(std::is_same_v<
              column_table_type_t<decltype(data_sources::id)>,
              table_type_of_t<data_sources>>);
static_assert(contains_type_v<type_list<int, double>, int>);
static_assert(!contains_type_v<type_list<int, double>, char>);
static_assert(is_type_subset_v<type_list<int>, type_list<int, double>>);
static_assert(std::is_same_v<
              type_union_t<type_list<int>, type_list<double, int>>,
              type_list<int, double>>);

// ---- 特征: SELECT 投影 ----
auto test_projection_1() -> void {
  check_query(
      "select-basic",
      db.to_sql(db.select(data_sources::id, data_sources::name)
                    .from(data_sources{})
                    .where(data_sources::is_active == true)
                    .order_by(desc(data_sources::created_at))
                    .limit(10)),
      R"q(SELECT "data_sources"."id", "data_sources"."name" FROM "data_sources" WHERE ("data_sources"."is_active" = $1) ORDER BY "data_sources"."created_at" DESC LIMIT $2)q",
      R"q(TRUE, 10)q");
}

auto test_projection_2() -> void {
  check_query(
      "select-star",
      db.to_sql(db.select().from(data_sources{})),
      R"q(SELECT * FROM "data_sources")q", "");
}

auto test_projection_3() -> void {
  check_query(
      "select-alias",
      db.to_sql(db.select(as(data_sources::name, "n"))
                    .from(data_sources{})),
      R"q(SELECT "data_sources"."name" AS "n" FROM "data_sources")q", "");
}

auto test_projection_4() -> void {
  check_query(
      "schema-qualified",
      db.to_sql(db.select(things::id, things::name)
                    .from(things{})
                    .where(things::id == 7)),
      R"q(SELECT "public"."things"."id", "public"."things"."name" FROM "public"."things" WHERE ("public"."things"."id" = $1))q",
      R"q(7)q");
}

auto test_projection_5() -> void {
  check_query(
      "select-literal-no-from",
      db.to_sql(db.select(ordinal(1), as(expression("x"), "s"))),
      R"q(SELECT 1, $1 AS "s")q", R"q('x')q");
}

// ---- 特征: DISTINCT ----
auto test_distinct_1() -> void {
  check_query(
      "select-distinct",
      db.to_sql(db.select(data_sources::type)
                    .distinct()
                    .from(data_sources{})),
      R"q(SELECT DISTINCT "data_sources"."type" FROM "data_sources")q", "");
}

// ---- 特征: WHERE / 逻辑与比较 ----
auto test_where_1() -> void {
  check_query(
      "select-logical",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(data_sources::created_at > 100 &&
                           like(data_sources::name, "x%") &&
                           is_not_null(data_sources::auth_type))
                    .offset(5)),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE ((("data_sources"."created_at" > $1) AND ("data_sources"."name" LIKE $2)) AND ("data_sources"."auth_type" IS NOT NULL)) OFFSET $3)q",
      R"q(100, 'x%', 5)q");
}

auto test_where_2() -> void {
  check_query(
      "comparison-operators",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(data_sources::created_at < 10 &&
                           data_sources::created_at <= 20 &&
                           data_sources::created_at >= 5 &&
                           data_sources::created_at != 7)),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE (((("data_sources"."created_at" < $1) AND ("data_sources"."created_at" <= $2)) AND ("data_sources"."created_at" >= $3)) AND ("data_sources"."created_at" <> $4)))q",
      R"q(10, 20, 5, 7)q");
}

auto test_where_3() -> void {
  check_query(
      "logical-or-not",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(!(data_sources::is_active == true) ||
                           is_null(data_sources::auth_type))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE ((NOT ("data_sources"."is_active" = $1)) OR ("data_sources"."auth_type" IS NULL)))q",
      R"q(TRUE)q");
}

auto test_where_4() -> void {
  check_query(
      "distinct-from",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(is_distinct_from(data_sources::name, "x") &&
                           is_not_distinct_from(data_sources::auth_type, "y"))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE (("data_sources"."name" IS DISTINCT FROM $1) AND ("data_sources"."auth_type" IS NOT DISTINCT FROM $2)))q",
      R"q('x', 'y')q");
}

// ---- 特征: IN / BETWEEN ----
auto test_in_1() -> void {
  check_query(
      "select-in-between",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(in(data_sources::created_at, 1, 2, 3) &&
                           between(data_sources::updated_at, 10, 20))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE (("data_sources"."created_at" IN ($1, $2, $3)) AND ("data_sources"."updated_at" BETWEEN $4 AND $5)))q",
      R"q(1, 2, 3, 10, 20)q");
}

auto test_in_2() -> void {
  check_query(
      "not-between",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(not_between(data_sources::updated_at, 10, 20))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE ("data_sources"."updated_at" NOT BETWEEN $1 AND $2))q",
      R"q(10, 20)q");
}

// ---- 特征: NULL / NOT IN / ILIKE ----
auto test_null_1() -> void {
  check_query(
      "is-null-not-in-ilike",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .where(is_null(data_sources::auth_type) &&
                           not_in(data_sources::created_at, 1, 2) &&
                           ilike(data_sources::name, "x%"))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" WHERE ((("data_sources"."auth_type" IS NULL) AND ("data_sources"."created_at" NOT IN ($1, $2))) AND ("data_sources"."name" ILIKE $3)))q",
      R"q(1, 2, 'x%')q");
}

// ---- 特征: ORDER BY ----
auto test_order_1() -> void {
  check_query(
      "order-multiple",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .order_by(asc(data_sources::created_at),
                              desc(data_sources::updated_at))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" ORDER BY "data_sources"."created_at" ASC, "data_sources"."updated_at" DESC)q",
      "");
}

auto test_order_2() -> void {
  check_query(
      "order-nulls-first",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .order_by(nulls_first(desc(data_sources::created_at)))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" ORDER BY "data_sources"."created_at" DESC NULLS FIRST)q",
      "");
}

auto test_order_3() -> void {
  check_query(
      "order-nulls-last",
      db.to_sql(db.select(data_sources::id)
                    .from(data_sources{})
                    .order_by(nulls_last(desc(data_sources::created_at)))),
      R"q(SELECT "data_sources"."id" FROM "data_sources" ORDER BY "data_sources"."created_at" DESC NULLS LAST)q",
      "");
}

int main() {
  test_projection_1();
  test_projection_2();
  test_projection_3();
  test_projection_4();
  test_projection_5();
  test_distinct_1();
  test_where_1();
  test_where_2();
  test_where_3();
  test_where_4();
  test_in_1();
  test_in_2();
  test_null_1();
  test_order_1();
  test_order_2();
  test_order_3();
  return sqlcpp_test::finish("test_select");
}
