// 文件：select_invalid_projection.cpp
//
// 内容：
//   compile_fail 用例：SELECT 投影, 非法表达式类型
//
// 作用：
//   验证该错误在编译期被拦截。
//
// 示例：
//   见下方函数；该函数应导致编译失败。

// ---- 特征: SELECT 投影, 非法表达式类型 ----
#include "sqlcpp/db.hpp"
#include "data_sources.hpp"
#include <vector>
using namespace sqlcpp;
using namespace sqlcpp::schema;
auto test_select_invalid_projection_1() -> void {
  auto q = db.select(std::vector<int>{}).from(data_sources{});
  (void)q;
}
