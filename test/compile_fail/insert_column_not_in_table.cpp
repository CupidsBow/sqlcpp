// 文件：insert_column_not_in_table.cpp
//
// 内容：
//   compile_fail 用例：INSERT, 列不属于目标表
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: INSERT, 列不属于目标表 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_insert_column_not_in_table_1() -> void {
  auto q = db.insert_into(table(data_sources{}))
               .columns(files::name)
               .values("a");
  (void)q;
}
