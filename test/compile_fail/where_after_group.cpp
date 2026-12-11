// 文件：where_after_group.cpp
//
// 内容：
//   compile_fail 用例：WHERE, 子句顺序
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: WHERE, 子句顺序 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_where_after_group_1() -> void {
  auto q = db.select(data_sources::type)
               .from(data_sources{})
               .group_by(data_sources::type)
               .where(data_sources::type == "x");
  (void)q;
}
