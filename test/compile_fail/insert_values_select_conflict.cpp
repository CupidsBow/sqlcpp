// 文件：insert_values_select_conflict.cpp
//
// 内容：
//   compile_fail 用例：INSERT, VALUES 与 SELECT 混用
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: INSERT, VALUES 与 SELECT 混用 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_insert_values_select_conflict_1() -> void {
  auto select = db.select(data_sources::name, data_sources::is_active)
                    .from(data_sources{});
  auto q = db.insert_into(table(data_sources{}))
               .columns(data_sources::name, data_sources::is_active)
               .values("a", true)
               .select(select);
  (void)q;
}
