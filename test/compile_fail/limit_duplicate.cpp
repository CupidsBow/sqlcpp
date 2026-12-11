// 文件：limit_duplicate.cpp
//
// 内容：
//   compile_fail 用例：LIMIT, 重复设置
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: LIMIT, 重复设置 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_limit_duplicate_1() -> void {
  auto q = db.select(data_sources::id)
               .from(data_sources{})
               .limit(1)
               .limit(2);
  (void)q;
}
