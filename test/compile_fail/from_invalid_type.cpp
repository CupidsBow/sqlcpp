// 文件：from_invalid_type.cpp
//
// 内容：
//   compile_fail 用例：FROM, 非表参数
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: FROM, 非表参数 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_from_invalid_type_1() -> void {
  auto q = db.select(data_sources::id).from(42);
  (void)q;
}
