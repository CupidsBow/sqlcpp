// 文件：group_by_table_not_in_from.cpp
//
// 内容：
//   compile_fail 用例：GROUP BY, 表不在 FROM
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: GROUP BY, 表不在 FROM ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include "files.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_group_by_table_not_in_from_1() -> void {
  auto q = db.select(data_sources::type)
               .from(data_sources{})
               .group_by(files::id);
  (void)q;
}
