// 文件：insert_duplicate_column.cpp
//
// 内容：
//   compile_fail 用例：INSERT, 重复列
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: INSERT, 重复列 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_insert_duplicate_column_1() -> void {
  auto q = db.insert_into(table(data_sources{}))
               .columns(data_sources::name, data_sources::name)
               .values("a", "b");
  (void)q;
}
