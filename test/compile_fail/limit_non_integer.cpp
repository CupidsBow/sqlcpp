// 文件：limit_non_integer.cpp
//
// 内容：
//   compile_fail 用例：LIMIT, 非整数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: LIMIT, 非整数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_limit_non_integer_1() -> void {
  auto q = db.select(data_sources::id).from(data_sources{}).limit("10");
  (void)q;
}
