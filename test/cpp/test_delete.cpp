// 文件：test_delete.cpp
//
// 内容：
//   - DELETE ... WHERE
//   - DELETE 全部行
//
// 作用：
//   compile_succeed 测试：验证最小 DELETE 子集。
//
// 示例：
//   db.delete_from(t).where(t.id == 1);


#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "test_support.hpp"

using namespace sqlcpp;
using namespace sqlcpp::schema;
using sqlcpp_test::check_query;

// ---- 特征: DELETE WHERE ----
auto test_delete_where_1() -> void {
  check_query(
      "delete-where",
      db.to_sql(db.delete_from(table(data_sources{}))
                    .where(data_sources::is_active == true)),
      R"q(DELETE FROM "data_sources" WHERE ("data_sources"."is_active" = $1))q",
      R"q(TRUE)q");
}

// ---- 特征: DELETE 全部 ----
auto test_delete_all_1() -> void {
  check_query(
      "delete-all",
      db.to_sql(db.delete_from(table(data_sources{}))),
      R"q(DELETE FROM "data_sources")q", "");
}

int main() {
  test_delete_where_1();
  test_delete_all_1();
  return sqlcpp_test::finish("test_delete");
}
