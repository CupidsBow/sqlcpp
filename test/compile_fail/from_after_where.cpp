// 文件：from_after_where.cpp
//
// 内容：
//   compile_fail 用例：FROM, 子句顺序
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: FROM, 子句顺序 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_from_after_where_1() -> void {
  auto q = db.select(data_sources::id)
               .where(data_sources::id == 1)
               .from(data_sources{});
  (void)q;
}
