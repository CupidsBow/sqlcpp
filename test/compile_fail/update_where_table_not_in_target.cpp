// 文件：update_where_table_not_in_target.cpp
//
// 内容：
//   compile_fail 用例：UPDATE WHERE, 表不属于目标表
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: UPDATE WHERE, 表不属于目标表 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_update_where_table_not_in_target_1() -> void {
  auto q = db.update(table(data_sources{}))
               .set(assign(data_sources::name, "a"))
               .where(files::is_deleted == true);
  (void)q;
}
