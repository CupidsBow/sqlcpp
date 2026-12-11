// 文件：where_non_boolean.cpp
//
// 内容：
//   compile_fail 用例：WHERE, 非布尔条件
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: WHERE, 非布尔条件 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_where_non_boolean_1() -> void {
  auto q = db.select(data_sources::id).from(data_sources{}).where(42);
  (void)q;
}
