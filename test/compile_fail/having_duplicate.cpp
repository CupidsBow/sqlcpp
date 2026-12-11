// 文件：having_duplicate.cpp
//
// 内容：
//   compile_fail 用例：HAVING, 重复设置
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: HAVING, 重复设置 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_having_duplicate_1() -> void {
  auto q = db.select(data_sources::type)
               .from(data_sources{})
               .group_by(data_sources::type)
               .having(count() > 1)
               .having(count() > 2);
  (void)q;
}
