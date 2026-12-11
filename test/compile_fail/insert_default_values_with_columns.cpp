// 文件：insert_default_values_with_columns.cpp
//
// 内容：
//   compile_fail 用例：INSERT DEFAULT VALUES, 与显式列混用
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: INSERT DEFAULT VALUES, 与显式列混用 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_insert_default_values_with_columns_1() -> void {
  auto q = db.insert_into(table(data_sources{}))
               .columns(data_sources::name)
               .default_values();
  (void)q;
}
