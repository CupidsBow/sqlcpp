// 文件：test_grouping.cpp
//
// 内容：
//   - GROUP BY、HAVING、ROLLUP、CUBE
//   - 聚合函数、聚合 DISTINCT、FILTER
//   - UNION、INTERSECT、EXCEPT
//
// 作用：
//   compile_succeed 测试：验证分组、聚合和集合操作。
//
// 示例：
//   auto q = db.select(data_sources::type).from(data_sources{})
//                .group_by(data_sources::type);


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: GROUP BY / HAVING ----
auto test_group_by_1() -> void {
  check_query(
      "group-having",
      db.to_sql(db.select(data_sources::type)
                    .from(data_sources{})
                    .group_by(data_sources::type)
                    .having(data_sources::type != "x")),
      R"q(SELECT "data_sources"."type" FROM "data_sources" GROUP BY "data_sources"."type" HAVING ("data_sources"."type" <> $1))q",
      R"q('x')q");
}

auto test_group_by_2() -> void {
  check_query(
      "group-multiple-columns",
      db.to_sql(db.select(data_sources::type)
                    .from(data_sources{})
                    .group_by(data_sources::type, data_sources::is_active)),
      R"q(SELECT "data_sources"."type" FROM "data_sources" GROUP BY "data_sources"."type", "data_sources"."is_active")q",
      "");
}

auto test_having_1() -> void {
  check_query(
      "having-aggregate",
      db.to_sql(db.select(data_sources::type)
                    .from(data_sources{})
                    .group_by(data_sources::type)
                    .having(count() > 1)),
      R"q(SELECT "data_sources"."type" FROM "data_sources" GROUP BY "data_sources"."type" HAVING (COUNT(*) > $1))q",
      R"q(1)q");
}

// ---- 特征: ROLLUP ----
auto test_rollup_1() -> void {
  check_query(
      "rollup",
      db.to_sql(db.select(data_sources::type)
                    .from(data_sources{})
                    .rollup(data_sources::type, data_sources::is_active)),
      R"q(SELECT "data_sources"."type" FROM "data_sources" GROUP BY ROLLUP ("data_sources"."type", "data_sources"."is_active"))q",
      "");
}

// ---- 特征: CUBE ----
auto test_cube_1() -> void {
  check_query(
      "cube",
      db.to_sql(db.select(data_sources::type)
                    .from(data_sources{})
                    .cube(data_sources::type, data_sources::is_active)),
      R"q(SELECT "data_sources"."type" FROM "data_sources" GROUP BY CUBE ("data_sources"."type", "data_sources"."is_active"))q",
      "");
}

// ---- 特征: 聚合函数 ----
auto test_aggregate_1() -> void {
  check_query(
      "aggregates",
      db.to_sql(db.select(
          count(), count(data_sources::id),
          sum(data_sources::created_at), avg(data_sources::created_at),
          min(data_sources::created_at), max(data_sources::created_at))
                    .from(data_sources{})),
      R"q(SELECT COUNT(*), COUNT("data_sources"."id"), SUM("data_sources"."created_at"), AVG("data_sources"."created_at"), MIN("data_sources"."created_at"), MAX("data_sources"."created_at") FROM "data_sources")q",
      "");
}

// ---- 特征: 聚合内 DISTINCT ----
auto test_aggregate_distinct_1() -> void {
  check_query(
      "aggregate-distinct",
      db.to_sql(db.select(
          distinct(sum(data_sources::created_at)))
                    .from(data_sources{})),
      R"q(SELECT SUM(DISTINCT "data_sources"."created_at") FROM "data_sources")q",
      "");
}

// ---- 特征: FILTER ----
auto test_aggregate_filter_1() -> void {
  check_query(
      "aggregate-filter",
      db.to_sql(db.select(
          filter(count(), data_sources::is_active == true))
                    .from(data_sources{})),
      R"q(SELECT COUNT(*) FILTER (WHERE ("data_sources"."is_active" = $1)) FROM "data_sources")q",
      R"q(TRUE)q");
}

// ---- 特征: UNION ----
auto test_union_1() -> void {
  auto left = db.select(data_sources::id).from(data_sources{});
  auto right = db.select(files::id).from(files{});
  check_query(
      "union-order-limit",
      db.to_sql(union_all(left, right)
                    .order_by(asc(ordinal(1)))
                    .limit(5)
                    .offset(2)),
      R"q((SELECT "data_sources"."id" FROM "data_sources") UNION ALL (SELECT "files"."id" FROM "files") ORDER BY 1 ASC LIMIT $1 OFFSET $2)q",
      R"q(5, 2)q");
}

auto test_union_2() -> void {
  auto ca = db.select(data_sources::id).from(data_sources{});
  auto cb = db.select(files::id).from(files{});
  auto cc = db.select(data_sources::id).from(data_sources{});
  check_query(
      "union-chain",
      db.to_sql(union_all(ca, cb).union_distinct(cc)),
      R"q(((SELECT "data_sources"."id" FROM "data_sources") UNION ALL (SELECT "files"."id" FROM "files")) UNION (SELECT "data_sources"."id" FROM "data_sources"))q",
      "");
}

// ---- 特征: INTERSECT ----
auto test_intersect_1() -> void {
  auto left = db.select(data_sources::id).from(data_sources{});
  auto right = db.select(files::id).from(files{});
  check_query(
      "intersect-distinct",
      db.to_sql(intersect_distinct(left, right)),
      R"q((SELECT "data_sources"."id" FROM "data_sources") INTERSECT (SELECT "files"."id" FROM "files"))q",
      "");
}

auto test_intersect_2() -> void {
  auto left = db.select(data_sources::id).from(data_sources{});
  auto right = db.select(files::id).from(files{});
  check_query(
      "intersect-all",
      db.to_sql(intersect_all(left, right)),
      R"q((SELECT "data_sources"."id" FROM "data_sources") INTERSECT ALL (SELECT "files"."id" FROM "files"))q",
      "");
}

// ---- 特征: EXCEPT ----
auto test_except_1() -> void {
  auto left = db.select(data_sources::id).from(data_sources{});
  auto right = db.select(files::id).from(files{});
  check_query(
      "except-all",
      db.to_sql(except_all(left, right)),
      R"q((SELECT "data_sources"."id" FROM "data_sources") EXCEPT ALL (SELECT "files"."id" FROM "files"))q",
      "");
}

auto test_except_2() -> void {
  auto left = db.select(data_sources::id).from(data_sources{});
  auto right = db.select(files::id).from(files{});
  check_query(
      "except-distinct",
      db.to_sql(except_distinct(left, right)),
      R"q((SELECT "data_sources"."id" FROM "data_sources") EXCEPT (SELECT "files"."id" FROM "files"))q",
      "");
}

int main() {
  test_group_by_1();
  test_group_by_2();
  test_having_1();
  test_rollup_1();
  test_cube_1();
  test_aggregate_1();
  test_aggregate_distinct_1();
  test_aggregate_filter_1();
  test_union_1();
  test_union_2();
  test_intersect_1();
  test_intersect_2();
  test_except_1();
  test_except_2();
  return sqlcpp_test::finish("test_grouping");
}
