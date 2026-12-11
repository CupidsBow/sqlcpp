// 文件：update_without_assignment.cpp
//
// 内容：
//   compile_fail 用例：UPDATE, 缺少赋值
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: UPDATE, 缺少赋值 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_update_without_assignment_1() -> void {
  auto q = db.update(table(data_sources{})).set();
  (void)q;
}
