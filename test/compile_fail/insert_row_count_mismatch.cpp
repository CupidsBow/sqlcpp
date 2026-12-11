// 文件：insert_row_count_mismatch.cpp
//
// 内容：
//   compile_fail 用例：INSERT, 行值数量不匹配
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: INSERT, 行值数量不匹配 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_insert_row_count_mismatch_1() -> void {
  auto q = db.insert_into(table(data_sources{}))
               .columns(data_sources::name, data_sources::is_active)
               .values("a");
  (void)q;
}
